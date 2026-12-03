/* Play Stats: wall-clock play time per area (AreaEntered), at the title before the world is up, sessions and saves (SaveWritten), kept in
   data_dir/stats.tsv ("key<TAB>value" lines) and shown in data_dir/stats.html, both written every minute and at each save. MIT. */
#include <modtopia/modtopia.h>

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

#define MAXK 128
static struct { char key[64]; double value; } g_kv[MAXK];
static int g_n;
static char g_area[64] = "At the title";
static double g_mark, g_last_write;

static double *kv(const char *key) {
    for (int i = 0; i < g_n; i++)
        if (!strcmp(g_kv[i].key, key)) return &g_kv[i].value;
    if (g_n == MAXK) return &g_kv[MAXK - 1].value;
    snprintf(g_kv[g_n].key, sizeof g_kv[0].key, "%s", key);
    g_kv[g_n].value = 0;
    return &g_kv[g_n++].value;
}
static void path_of(const char *name, char *out, size_t n) { snprintf(out, n, "%s" SEP "%s", H->data_dir(M), name); }
static void load(void) {
    char p[2048], line[256];
    path_of("stats.tsv", p, sizeof p);
    FILE *f = fopen(p, "r");
    if (!f) return;
    while (fgets(line, sizeof line, f)) {
        char *tab = strchr(line, '\t');
        if (!tab) continue;
        *tab = 0;
        *kv(line) = atof(tab + 1);
    }
    fclose(f);
}
static void hm(double s, char *out, size_t n) {
    long m = (long)(s / 60);
    if (m >= 60) snprintf(out, n, "%ld h %02ld min", m / 60, m % 60);
    else snprintf(out, n, "%ld min", m);
}
/* the time since the last mark goes to the current area and the total */
static void account(void) {
    double t = now_s(), d = t - g_mark;
    g_mark = t;
    if (d <= 0 || d > 3600) return;   /* a suspended PC is not play time */
    char k[96];
    snprintf(k, sizeof k, "area:%s", g_area);
    *kv(k) += d;
    *kv("total") += d;
}
typedef struct { int i; double v; } Row;
static int by_value(const void *a, const void *b) {
    double x = ((const Row *)a)->v, y = ((const Row *)b)->v;
    return x < y ? 1 : x > y ? -1 : 0;
}
static void write_all(void) {
    char p[2048], tmp[2100], t[32];
    account();
    path_of("stats.tsv", p, sizeof p);
    snprintf(tmp, sizeof tmp, "%s.new", p);
    FILE *f = fopen(tmp, "w");
    if (f) {
        for (int i = 0; i < g_n; i++) fprintf(f, "%s\t%.1f\n", g_kv[i].key, g_kv[i].value);
        if (!fclose(f)) remove(p), rename(tmp, p);
    }
    /* the page: the areas by time, most first */
    Row order[MAXK];
    int na = 0;
    for (int i = 0; i < g_n; i++)
        if (!strncmp(g_kv[i].key, "area:", 5)) order[na].i = i, order[na].v = g_kv[i].value, na++;
    qsort(order, (size_t)na, sizeof order[0], by_value);
    path_of("stats.html", p, sizeof p);
    snprintf(tmp, sizeof tmp, "%s.new", p);
    if (!(f = fopen(tmp, "w"))) return;
    hm(*kv("total"), t, sizeof t);
    fprintf(f, "<!doctype html><meta charset=\"utf-8\"><title>Pokopia: play stats</title>\n"
               "<style>body{font:16px system-ui,sans-serif;max-width:640px;margin:40px auto;padding:0 16px}td{padding:4px 12px 4px 0}"
               "td:last-child{text-align:right}</style>\n<h1>Play stats</h1>\n<p>%s played in %.0f sessions, %.0f saves.</p>\n<table>\n",
            t, *kv("sessions"), *kv("saves"));
    for (int k = 0; k < na; k++) {
        hm(order[k].v, t, sizeof t);
        fprintf(f, "<tr><td>%s</td><td>%s</td></tr>\n", g_kv[order[k].i].key + 5, t);
    }
    fprintf(f, "</table>\n<p><small>Written by the Play Stats mod for Modtopia.</small></p>\n");
    if (!fclose(f)) remove(p), rename(tmp, p);
    g_last_write = now_s();
}

static int on_area(MtMod *mod, const MtEvent *ev, void *user) {
    const MtAreaData *a = ev->data;
    account();
    if (a->name) snprintf(g_area, sizeof g_area, "%s", a->name);
    else snprintf(g_area, sizeof g_area, "Area %d", a->area);
    return MT_EVENT_CONTINUE;
}
static int on_loaded(MtMod *mod, const MtEvent *ev, void *user) {
    account();
    snprintf(g_area, sizeof g_area, "In the world");
    if (H->config_bool(mod, "summary")) {
        char t[32], msg[96];
        hm(*kv("total"), t, sizeof t);
        snprintf(msg, sizeof msg, "Play time so far: %s", t);
        H->notify(mod, msg, 4);
    }
    return MT_EVENT_CONTINUE;
}
static int on_saved(MtMod *mod, const MtEvent *ev, void *user) {
    *kv("saves") += 1;
    write_all();
    return MT_EVENT_CONTINUE;
}
static int on_frame(MtMod *mod, const MtEvent *ev, void *user) {
    if (now_s() - g_last_write >= 60) write_all();
    return MT_EVENT_CONTINUE;
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host, M = mod;
    if (!MT_HOST_HAS(host, data_dir)) { mt_logf(host, mod, MT_LOG_WARN, "this game build has no folder for mods' own files (Modtopia API 0.2)"); return MT_ERR; }
    load();
    *kv("sessions") += 1;
    g_mark = g_last_write = now_s();
    host->subscribe(mod, "AreaEntered", MT_PRIORITY_LOW, on_area, NULL);
    host->subscribe(mod, "SaveLoaded", MT_PRIORITY_LOW, on_loaded, NULL);
    host->subscribe(mod, "SaveWritten", MT_PRIORITY_LOW, on_saved, NULL);
    host->subscribe(mod, "FrameStart", MT_PRIORITY_LOWEST, on_frame, NULL);
    mt_logf(host, mod, MT_LOG_INFO, "the stats are in %s" SEP "stats.html", host->data_dir(mod));
    return MT_OK;
}
