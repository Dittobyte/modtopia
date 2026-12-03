/* Day Length: the game's clock follows the real one (Clock::SetNow reads it; TimeMgr::Sync moves the game's clock by the difference every
   10 s). This mod gives the game a clock of its own: the real time plus an offset that grows or shrinks with the speed setting, plus a
   shift in hours. set_now (replace) runs the game's function, then rewrites the date and time it stored; time_update (take over) scales
   the frame time the game adds in between, so the clock moves smoothly. The offset is kept in the mod's folder. MIT. */
#include <modtopia/modtopia.h>

#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <windows.h>
static double now_s(void) { return GetTickCount64() / 1000.0; }
#define SEP "\\"
#else
#include <time.h>
static double now_s(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
#define SEP "/"
#endif

MT_DECLARE_MOD()

static const MtHost *H;
static MtMod *M;
static _Atomic int64_t g_offset_ms;   /* the game's clock minus the real one, without the shift */
static double g_last, g_last_write;

/* days since 1970-01-01 from a date, and back (the proleptic Gregorian calendar) */
static int64_t days_from_civil(int64_t y, int m, int d) {
    y -= m <= 2;
    int64_t era = (y >= 0 ? y : y - 399) / 400;
    int64_t yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}
static void civil_from_days(int64_t z, int32_t *y, int32_t *m, int32_t *d) {
    z += 719468;
    int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    int64_t doe = z - era * 146097, yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    *d = (int32_t)(doy - (153 * mp + 2) / 5 + 1);
    *m = (int32_t)(mp < 10 ? mp + 3 : mp - 9);
    *y = (int32_t)(yoe + era * 400 + (*m <= 2));
}

static void clock_path(char *out, size_t n) { snprintf(out, n, "%s" SEP "clock.txt", H->data_dir(M)); }
static void save_offset(void) {
    char p[2048];
    if (!H->config_bool(M, "carry")) return;
    clock_path(p, sizeof p);
    FILE *f = fopen(p, "w");
    if (f) fprintf(f, "%lld\n", (long long)atomic_load(&g_offset_ms)), fclose(f);
    g_last_write = now_s();
}
/* the offset moves by (speed - 1) for every real second */
static void account(void) {
    double t = now_s(), d = t - g_last;
    g_last = t;
    if (d <= 0 || d > 60) return;
    atomic_fetch_add(&g_offset_ms, (int64_t)llround((H->config_number(M, "speed") - 1) * d * 1000));
}

static int set_now(MtHookCtx *ctx, void *user) {
    uint64_t self = H->reg_get(ctx, MT_REG_X0);
    int32_t f[6];
    if (H->call_original(ctx) != MT_OK) return MT_CONTINUE;
    int64_t add = (int64_t)floor(atomic_load(&g_offset_ms) / 1000.0 + H->config_number(M, "shift") * 3600);
    if (!add || H->mem_read(self, f, sizeof f) != MT_OK || f[1] < 1 || f[1] > 12) return MT_HANDLED;
    int64_t t = days_from_civil(f[0], f[1], f[2]) * 86400 + f[3] * 3600 + f[4] * 60 + f[5] + add;
    int64_t days = (t >= 0 ? t : t - 86399) / 86400, s = t - days * 86400;
    civil_from_days(days, &f[0], &f[1], &f[2]);
    f[3] = (int32_t)(s / 3600), f[4] = (int32_t)(s / 60 % 60), f[5] = (int32_t)(s % 60);
    H->mem_write(self, f, sizeof f);
    return MT_HANDLED;
}
static int time_update(MtHookCtx *ctx, void *user) {
    float speed = (float)H->config_number(M, "speed");
    if (speed != 1.0f) mt_vreg_set_f32(H, ctx, 0, mt_vreg_f32(H, ctx, 0) * speed);
    return MT_CONTINUE;
}
static int on_frame(MtMod *mod, const MtEvent *ev, void *user) {
    account();
    if (now_s() - g_last_write >= 60) save_offset();
    return MT_EVENT_CONTINUE;
}
static int on_saved(MtMod *mod, const MtEvent *ev, void *user) { save_offset(); return MT_EVENT_CONTINUE; }
static void on_config(MtMod *mod, const char *key, void *user) {
    account();
    mt_logf(H, mod, MT_LOG_INFO, "the day passes at x%.2f, shifted by %+.0f h; the game's clock is %+.0f s from the real one", H->config_number(mod, "speed"),
            H->config_number(mod, "shift"), atomic_load(&g_offset_ms) / 1000.0);
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host, M = mod;
    if (!MT_HOST_HAS(host, data_dir)) return MT_ERR;
    if (host->hook(mod, "set_now", set_now, NULL) != MT_OK || host->hook(mod, "time_update", time_update, NULL) != MT_OK) return MT_ERR;
    if (host->config_bool(mod, "carry")) {
        char p[2048], line[64];
        clock_path(p, sizeof p);
        FILE *f = fopen(p, "r");
        if (f) { if (fgets(line, sizeof line, f)) atomic_store(&g_offset_ms, strtoll(line, NULL, 10)); fclose(f); }
    }
    g_last = g_last_write = now_s();
    host->subscribe(mod, "FrameStart", MT_PRIORITY_NORMAL, on_frame, NULL);
    host->subscribe(mod, "SaveWritten", MT_PRIORITY_LOW, on_saved, NULL);
    host->on_config_changed(mod, on_config, NULL);
    on_config(mod, "speed", NULL);
    return MT_OK;
}
