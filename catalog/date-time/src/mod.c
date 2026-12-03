/* Date and Time: the game's clock follows the real one (Clock::SetNow reads it; TimeMgr::Sync moves the game's clock by the difference
   every 10 s). This mod gives the game a clock of the player's own: the real time, plus days, hours and minutes from the settings, plus
   the jumps made with the keys while playing, moving at the chosen speed, or held at one time of day. set_now (replace) runs the game's
   function, then rewrites the date and time it stored; time_update (take over) scales the frame time the game adds in between. The
   game counts its 10 seconds to the next look at the clock in that same scaled time, so a stopped or held clock is not scaled to
   nothing (the game would never look again): it runs on and is put back at each look, never more than 10 seconds off. The game takes
   all of it as it takes the console's clock being set: a day skipped is a day gone by. The jumps and the speed's drift are kept in the
   mod's folder. Use it instead of Day Length, not with it. MIT. */
#include <modtopia/modtopia.h>

#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
static double now_s(void) { return GetTickCount64() / 1000.0; }
#define SEP "\\"
#else
static double now_s(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
#define SEP "/"
#endif

MT_DECLARE_MOD()

static const MtHost *H;
static MtMod *M;
static _Atomic int64_t g_offset_ms;   /* the keys' jumps and the speed's drift: the game's clock minus the real one, without the settings */
static double g_last, g_last_write;
static uint64_t g_save, g_say_at;     /* the frame to log the game's own clock at, 0: not waiting */
static int g_keys[4];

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

/* the time of day the clock is held at, in seconds, from the choice's text ("Noon (12:00)"); -1: not held */
static int held(void) {
    const char *s = H->config_string(M, "hold"), *p = strrchr(s, '(');
    int h = 0, m = 0;
    return p && sscanf(p + 1, "%d:%d", &h, &m) == 2 ? h * 3600 + m * 60 : -1;
}
/* what the settings and the keys add to the real clock, in seconds */
static int64_t shift_s(void) {
    return (int64_t)floor(atomic_load(&g_offset_ms) / 1000.0) + (int64_t)llround(H->config_number(M, "days")) * 86400 +
           (int64_t)llround(H->config_number(M, "hours")) * 3600 + (int64_t)llround(H->config_number(M, "minutes")) * 60;
}
/* f (year, month, day, hour, minute, second) moved by the shift, and to the held time of day */
static void apply(int32_t f[6]) {
    int64_t t = days_from_civil(f[0], f[1], f[2]) * 86400 + f[3] * 3600 + f[4] * 60 + f[5] + shift_s();
    int64_t days = (t >= 0 ? t : t - 86399) / 86400, s = t - days * 86400;
    int hold = held();
    if (hold >= 0) s = hold;
    civil_from_days(days, &f[0], &f[1], &f[2]);
    f[3] = (int32_t)(s / 3600), f[4] = (int32_t)(s / 60 % 60), f[5] = (int32_t)(s % 60);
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
/* the offset moves by (speed - 1) for every real second; a held clock does not drift */
static void account(void) {
    double t = now_s(), d = t - g_last;
    g_last = t;
    if (d <= 0 || d > 60 || held() >= 0) return;
    atomic_fetch_add(&g_offset_ms, (int64_t)llround((H->config_number(M, "speed") - 1) * d * 1000));
}

static int set_now(MtHookCtx *ctx, void *user) {
    uint64_t self = H->reg_get(ctx, MT_REG_X0);
    int32_t f[6];
    if (H->call_original(ctx) != MT_OK) return MT_CONTINUE;
    if ((!shift_s() && held() < 0) || H->mem_read(self, f, sizeof f) != MT_OK || f[1] < 1 || f[1] > 12) return MT_HANDLED;
    apply(f);
    H->mem_write(self, f, sizeof f);
    return MT_HANDLED;
}
static int time_update(MtHookCtx *ctx, void *user) {
    float k = held() >= 0 ? 0 : (float)H->config_number(M, "speed");
    if (k != 1.0f && k > 0) mt_vreg_set_f32(H, ctx, 0, mt_vreg_f32(H, ctx, 0) * k);   /* stopped or held: see the top of the file */
    return MT_CONTINUE;
}

/* the date and time the mod's clock shows now, from this PC's own clock */
static void clock_text(char *out, size_t n) {
    time_t t = time(NULL);
    struct tm *lt = localtime(&t);
    int32_t f[6] = {2026, 1, 1, 0, 0, 0};
    if (lt) f[0] = lt->tm_year + 1900, f[1] = lt->tm_mon + 1, f[2] = lt->tm_mday, f[3] = lt->tm_hour, f[4] = lt->tm_min, f[5] = lt->tm_sec;
    apply(f);
    snprintf(out, n, "%04d-%02d-%02d %02d:%02d", f[0], f[1], f[2], f[3], f[4]);
}
static void jump(int64_t seconds, const char *what) {
    char t[40], msg[160];
    atomic_fetch_add(&g_offset_ms, seconds * 1000);
    save_offset();
    clock_text(t, sizeof t);
    snprintf(msg, sizeof msg, "%s: %s (the game follows within 10 seconds)", what, t);
    mt_logf(H, M, MT_LOG_INFO, "%s", msg);
    if (MT_HOST_HAS(H, notify)) H->notify(M, msg, 4);
    g_say_at = H->frame() + 780;
}
static int on_frame(MtMod *mod, const MtEvent *ev, void *user) {
    static const char *const k_key[4] = {"day_forward", "day_back", "hour_forward", "hour_back"};
    static const int64_t k_jump[4] = {86400, -86400, 3600, -3600};
    static const char *const k_what[4] = {"A day forward", "A day back", "An hour forward", "An hour back"};
    account();
    if (now_s() - g_last_write >= 60) save_offset();
    for (int i = 0; i < 4 && MT_HOST_HAS(H, key_down); i++) {
        int down = H->key_down(mod, H->config_string(mod, k_key[i]));
        if (down && !g_keys[i]) jump(k_jump[i], k_what[i]);
        g_keys[i] = down;
    }
    if (g_say_at && ev->frame >= g_say_at) {   /* what the game's own clock says, once it has followed */
        uint64_t root = 0;
        uint8_t d[4];
        float secs = 0;
        g_say_at = 0;
        if (g_save && H->mem_read(g_save, &root, 8) == MT_OK && root && H->mem_read(root + 0x13d3640, d, 4) == MT_OK && H->mem_read(root + 0x13d363c, &secs, 4) == MT_OK && d[2])
            mt_logf(H, mod, MT_LOG_INFO, "the game's own clock: %04d-%02d-%02d %02d:%02d", d[0] | d[1] << 8, d[2], d[3], (int)(secs / 3600), (int)(secs / 60) % 60);
    }
    return MT_EVENT_CONTINUE;
}
static int on_saved(MtMod *mod, const MtEvent *ev, void *user) { save_offset(); return MT_EVENT_CONTINUE; }
static int on_loaded(MtMod *mod, const MtEvent *ev, void *user) { g_say_at = ev->frame + 900; return MT_EVENT_CONTINUE; }
static void on_config(MtMod *mod, const char *key, void *user) {
    char t[40];
    account();
    clock_text(t, sizeof t);
    mt_logf(H, mod, MT_LOG_INFO, "the clock: %+.0f days, %+.0f h, %+.0f min, keys and drift %+.0f s, speed x%.2f, %s; that makes it %s", H->config_number(mod, "days"),
            H->config_number(mod, "hours"), H->config_number(mod, "minutes"), atomic_load(&g_offset_ms) / 1000.0, H->config_number(mod, "speed"),
            held() >= 0 ? H->config_string(mod, "hold") : "not held", t);
    g_say_at = H->frame() + 780;
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host, M = mod;
    if (!MT_HOST_HAS(host, data_dir)) return MT_ERR;
    if (host->hook(mod, "set_now", set_now, NULL) != MT_OK || host->hook(mod, "time_update", time_update, NULL) != MT_OK) return MT_ERR;
    g_save = host->resolve(mod, "SaveRoot");
    if (host->config_bool(mod, "carry")) {
        char p[2048], line[64];
        clock_path(p, sizeof p);
        FILE *f = fopen(p, "r");
        if (f) { if (fgets(line, sizeof line, f)) atomic_store(&g_offset_ms, strtoll(line, NULL, 10)); fclose(f); }
    }
    g_last = g_last_write = now_s();
    host->subscribe(mod, "FrameStart", MT_PRIORITY_NORMAL, on_frame, NULL);
    host->subscribe(mod, "SaveWritten", MT_PRIORITY_LOW, on_saved, NULL);
    host->subscribe(mod, "SaveLoaded", MT_PRIORITY_LOW, on_loaded, NULL);
    host->on_config_changed(mod, on_config, NULL);
    on_config(mod, "days", NULL);
    return MT_OK;
}
