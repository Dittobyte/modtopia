/* Recompia Events: fetches index.json and each event (one GET at a time) from GitHub, keeps the last good set in data_dir for offline
   starts, or polls RECOMPIA_EVENTS_DIR every 5 seconds for local authoring without touching the kept set.
   Game thread only. Active set swaps atomically as a whole.
   MIT. */
#include "events.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define EV_SEP "\\"
#else
#define EV_SEP "/"
#endif

#define FEED_BASE_URL "https://raw.githubusercontent.com/Dittobyte/modtopia/main/events/"
#define FEED_RETRY_S  300u   /* 5 minutes after a failed request or hung round */
#define FEED_OK_S     1800u  /* 30 minutes after a successful refresh */
#define FEED_LOCAL_S  5u     /* 5 seconds when polling RECOMPIA_EVENTS_DIR */

#define CACHE_FILE    "events.cache"
#define CACHE_MAGIC   "RKEV"
#define CACHE_VERSION 2u     /* 1 (mod 0.1.0) had no gift numbers: it is never read */
#define CACHE_HDR_LEN 16u
/* Worst-case serialized cache size: 16B header + 32 * (1+47 + 1+95 + 2+255 + 4+4 + 1 + 8*3) = 13904 bytes. */
#define CACHE_MAX_BYTES 16384u

static const MtHost *H;
static MtMod *g_mod;

#define CAN(field) (H && MT_HOST_HAS(H, field) && H->field != NULL)

/* Active set returned by feed_events() */
static Event g_events[EV_MAX_EVENTS];
static int g_nevents;
static int g_known;         /* a set was read: kept, local or from GitHub */

/* In-progress round state (network) */
static EvIndex g_idx;
static Event g_stage[EV_MAX_EVENTS];
static int g_stage_n;
static int g_step;          /* -1: fetching index.json, >= 0: fetching g_idx.file[g_step] */
static int g_inflight;
static uintptr_t g_seq;     /* monotonic across feed_start() calls so late answers never match */
static uintptr_t g_expect;

/* Timers anchored on feed_tick(now_s) */
static int g_have_now;
static uint64_t g_now;
static int g_due_known;
static uint64_t g_next_due;
static uint64_t g_wait_s;
static int g_req_known;
static uint64_t g_req_started;

/* Local authoring mode (RECOMPIA_EVENTS_DIR) */
static int g_local_mode;
static char g_local_dir[2048];
static char g_last_local_err[256];

static void logf_line(int level, const char *fmt, ...) {
    if (!H || !H->log) return;
    char line[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    H->log(g_mod, level, line);
}

static uintptr_t next_seq(void) {
    g_seq++;
    if (g_seq == 0) g_seq++;
    return g_seq;
}

/* ---------------------------------------------------------------- UTF-8 file helpers */
#ifdef _WIN32
static wchar_t *to_wide(const char *s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    if (n <= 0) return NULL;
    wchar_t *w = (wchar_t *)malloc((size_t)n * sizeof *w);
    if (!w) return NULL;
    if (!MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n)) { free(w); return NULL; }
    return w;
}
static FILE *ev_fopen(const char *path, const char *mode) {
    wchar_t *wp = to_wide(path), *wm = to_wide(mode);
    FILE *f = (wp && wm) ? _wfopen(wp, wm) : NULL;
    free(wp);
    free(wm);
    return f;
}
static int ev_replace(const char *from, const char *to) {
    wchar_t *wa = to_wide(from), *wb = to_wide(to);
    int ok = (wa && wb) ? (MoveFileExW(wa, wb, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0) : 0;
    free(wa);
    free(wb);
    return ok ? 0 : -1;
}
static void ev_remove(const char *path) {
    wchar_t *w = to_wide(path);
    if (w) { DeleteFileW(w); free(w); }
}
#else
static FILE *ev_fopen(const char *path, const char *mode) { return fopen(path, mode); }
static int ev_replace(const char *from, const char *to) { return rename(from, to); }
static void ev_remove(const char *path) { (void)remove(path); }
#endif

static int join_path(const char *dir, const char *name, char *out, size_t out_n) {
    if (!dir || !dir[0] || !name || !name[0]) return 0;
    size_t dlen = strlen(dir);
    int has_sep = dir[dlen - 1] == '/' || dir[dlen - 1] == '\\';
    int n = snprintf(out, out_n, "%s%s%s", dir, has_sep ? "" : EV_SEP, name);
    return n > 0 && (size_t)n < out_n;
}

/* Reads a file up to max_bytes. Returns 0 on success (*out_len set), -1 if open/read failed, -2 if file exceeds max_bytes. */
static int read_file_bounded(const char *path, char *buf, size_t max_bytes, size_t *out_len) {
    FILE *f = ev_fopen(path, "rb");
    if (!f) return -1;
    size_t got = 0;
    for (;;) {
        size_t want = (max_bytes + 1) - got;
        size_t r = fread(buf + got, 1, want, f);
        got += r;
        if (got > max_bytes) { fclose(f); return -2; }
        if (r == 0) {
            int err = ferror(f);
            fclose(f);
            if (err) return -1;
            *out_len = got;
            return 0;
        }
    }
}

/* ---------------------------------------------------------------- kept-set cache (CRC32 + deterministic encoding) */
static uint32_t ev_crc32(const uint8_t *p, size_t n) {
    uint32_t c = 0xffffffffu;
    for (size_t i = 0; i < n; i++) {
        c ^= p[i];
        for (int b = 0; b < 8; b++) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1u)));
    }
    return ~c;
}

static void put_u16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)(v & 0xffu); p[1] = (uint8_t)(v >> 8); }
static void put_u32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xffu); p[1] = (uint8_t)((v >> 8) & 0xffu);
    p[2] = (uint8_t)((v >> 16) & 0xffu); p[3] = (uint8_t)(v >> 24);
}
static uint16_t get_u16(const uint8_t *p) { return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8)); }
static uint32_t get_u32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int valid_cached_id(const char *s, size_t len) {
    if (len < 1 || len > 47) return 0;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)s[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return 0;
    }
    return 1;
}

static int valid_cached_text(const char *s, size_t len) {
    if (len == 0) return 0;
    int non_space = 0;
    size_t i = 0;
    while (i < len) {
        unsigned char c = (unsigned char)s[i];
        if (c < 0x20 || c == 0x7f) return 0;
        if (c < 0x80) { if (c != ' ') non_space = 1; i += 1; continue; }
        non_space = 1;
        if (c >= 0xc2 && c <= 0xdf) {
            if (i + 1 >= len || (s[i + 1] & 0xc0) != 0x80) return 0;
            if (c == 0xc2 && (unsigned char)s[i + 1] <= 0x9f) return 0;
            i += 2;
        } else if (c == 0xe0) {
            if (i + 2 >= len || (unsigned char)s[i + 1] < 0xa0 || (unsigned char)s[i + 1] > 0xbf || (s[i + 2] & 0xc0) != 0x80) return 0;
            i += 3;
        } else if ((c >= 0xe1 && c <= 0xec) || (c >= 0xee && c <= 0xef)) {
            if (i + 2 >= len || (s[i + 1] & 0xc0) != 0x80 || (s[i + 2] & 0xc0) != 0x80) return 0;
            i += 3;
        } else if (c == 0xed) {
            if (i + 2 >= len || (unsigned char)s[i + 1] < 0x80 || (unsigned char)s[i + 1] > 0x9f || (s[i + 2] & 0xc0) != 0x80) return 0;
            i += 3;
        } else if (c == 0xf0) {
            if (i + 3 >= len || (unsigned char)s[i + 1] < 0x90 || (unsigned char)s[i + 1] > 0xbf ||
                (s[i + 2] & 0xc0) != 0x80 || (s[i + 3] & 0xc0) != 0x80) return 0;
            i += 4;
        } else if (c >= 0xf1 && c <= 0xf3) {
            if (i + 3 >= len || (s[i + 1] & 0xc0) != 0x80 || (s[i + 2] & 0xc0) != 0x80 || (s[i + 3] & 0xc0) != 0x80) return 0;
            i += 4;
        } else if (c == 0xf4) {
            if (i + 3 >= len || (unsigned char)s[i + 1] < 0x80 || (unsigned char)s[i + 1] > 0x8f ||
                (s[i + 2] & 0xc0) != 0x80 || (s[i + 3] & 0xc0) != 0x80) return 0;
            i += 4;
        } else {
            return 0;
        }
    }
    return non_space;
}

static int valid_cached_date(int32_t d) {
    static const int dim[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (d < 10101 || d > 99991231) return 0;
    int y = d / 10000, m = (d / 100) % 100, day = d % 100;
    if (y < 1 || y > 9999 || m < 1 || m > 12) return 0;
    int leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
    return day >= 1 && day <= dim[m - 1] + (m == 2 && leap ? 1 : 0);
}

static void cache_save(void) {
    if (g_local_mode || !CAN(data_dir)) return;
    const char *dir = H->data_dir(g_mod);
    char path[2048], tmp[2100];
    if (!join_path(dir, CACHE_FILE, path, sizeof path)) return;
    if ((size_t)snprintf(tmp, sizeof tmp, "%s.tmp", path) >= sizeof tmp) return;

    uint8_t buf[CACHE_MAX_BYTES];
    size_t pos = CACHE_HDR_LEN;
    memcpy(buf, CACHE_MAGIC, 4);
    put_u32(buf + 4, CACHE_VERSION);
    put_u32(buf + 8, (uint32_t)g_nevents);
    put_u32(buf + 12, 0);

    for (int i = 0; i < g_nevents; i++) {
        const Event *e = &g_events[i];
        size_t id_len = strlen(e->id), title_len = strlen(e->title), text_len = strlen(e->text), code_len = strlen(e->code);
        size_t need = 2 + 1 + 1 + code_len + 1 + id_len + 1 + title_len + 2 + text_len + 4 + 4 + 1 + (size_t)e->ngifts * 3;
        if (pos + need > sizeof buf) return;
        put_u16(buf + pos, e->number); pos += 2;
        buf[pos++] = e->quiet;
        buf[pos++] = (uint8_t)code_len;
        memcpy(buf + pos, e->code, code_len); pos += code_len;
        buf[pos++] = (uint8_t)id_len;
        memcpy(buf + pos, e->id, id_len); pos += id_len;
        buf[pos++] = (uint8_t)title_len;
        memcpy(buf + pos, e->title, title_len); pos += title_len;
        put_u16(buf + pos, (uint16_t)text_len); pos += 2;
        memcpy(buf + pos, e->text, text_len); pos += text_len;
        put_u32(buf + pos, (uint32_t)e->starts); pos += 4;
        put_u32(buf + pos, (uint32_t)e->ends); pos += 4;
        buf[pos++] = (uint8_t)e->ngifts;
        for (int g = 0; g < e->ngifts; g++) {
            put_u16(buf + pos, e->gifts[g].item); pos += 2;
            buf[pos++] = e->gifts[g].count;
        }
    }
    put_u32(buf + 12, ev_crc32(buf, pos));

    FILE *f = ev_fopen(tmp, "wb");
    if (!f) { logf_line(MT_LOG_WARN, "feed: could not write kept events temp file"); return; }
    int ok = fwrite(buf, 1, pos, f) == pos && fflush(f) == 0;
    if (fclose(f) != 0) ok = 0;
    if (!ok || ev_replace(tmp, path) != 0) {
        ev_remove(tmp);
        logf_line(MT_LOG_WARN, "feed: could not replace kept events file");
    }
}

static void cache_load(void) {
    if (g_local_mode || !CAN(data_dir)) return;
    const char *dir = H->data_dir(g_mod);
    char path[2048];
    if (!join_path(dir, CACHE_FILE, path, sizeof path)) return;

    uint8_t buf[CACHE_MAX_BYTES + 1];
    size_t n = 0;
    int rr = read_file_bounded(path, (char *)buf, CACHE_MAX_BYTES, &n);
    if (rr == -1) return; /* no kept file yet */
    if (rr == -2 || n < CACHE_HDR_LEN) { logf_line(MT_LOG_WARN, "feed: ignoring damaged kept events file"); return; }
    if (memcmp(buf, CACHE_MAGIC, 4) != 0 || get_u32(buf + 4) != CACHE_VERSION) {
        logf_line(MT_LOG_WARN, "feed: ignoring incompatible kept events file");
        return;
    }
    uint32_t saved_crc = get_u32(buf + 12);
    put_u32(buf + 12, 0);
    if (ev_crc32(buf, n) != saved_crc) { logf_line(MT_LOG_WARN, "feed: ignoring damaged kept events file (checksum)"); return; }

    uint32_t count = get_u32(buf + 8);
    if (count > EV_MAX_EVENTS) { logf_line(MT_LOG_WARN, "feed: ignoring damaged kept events file (count)"); return; }

    Event tmp[EV_MAX_EVENTS];
    memset(tmp, 0, sizeof tmp);
    size_t pos = CACHE_HDR_LEN;
    for (uint32_t i = 0; i < count; i++) {
        Event *e = &tmp[i];
        if (pos + 4 > n) goto bad;
        e->number = get_u16(buf + pos); pos += 2;
        e->quiet = buf[pos++];
        size_t code_len = buf[pos++];
        if (e->number < EV_MIN_NUMBER || e->number > EV_MAX_NUMBER || e->quiet > 1 || code_len >= sizeof e->code || pos + code_len > n) goto bad;
        memcpy(e->code, buf + pos, code_len); pos += code_len;   /* tmp is zeroed: the text ends there */

        if (pos >= n) goto bad;
        size_t id_len = buf[pos++];
        if (id_len == 0 || id_len >= sizeof e->id || pos + id_len > n) goto bad;
        memcpy(e->id, buf + pos, id_len); e->id[id_len] = '\0'; pos += id_len;
        if (!valid_cached_id(e->id, id_len)) goto bad;
        for (uint32_t j = 0; j < i; j++)
            if (strcmp(tmp[j].id, e->id) == 0) goto bad;

        if (pos >= n) goto bad;
        size_t title_len = buf[pos++];
        if (title_len == 0 || title_len >= sizeof e->title || pos + title_len > n) goto bad;
        memcpy(e->title, buf + pos, title_len); e->title[title_len] = '\0'; pos += title_len;
        if (!valid_cached_text(e->title, title_len)) goto bad;

        if (pos + 2 > n) goto bad;
        size_t text_len = get_u16(buf + pos); pos += 2;
        if (text_len == 0 || text_len >= sizeof e->text || pos + text_len > n) goto bad;
        memcpy(e->text, buf + pos, text_len); e->text[text_len] = '\0'; pos += text_len;
        if (!valid_cached_text(e->text, text_len)) goto bad;

        if (pos + 9 > n) goto bad;
        e->starts = (int32_t)get_u32(buf + pos); pos += 4;
        e->ends = (int32_t)get_u32(buf + pos); pos += 4;
        if (!valid_cached_date(e->starts) || !valid_cached_date(e->ends) || e->ends < e->starts) goto bad;

        int ng = buf[pos++];
        if (ng < 1 || ng > EV_MAX_GIFTS || pos + (size_t)ng * 3 > n) goto bad;
        e->ngifts = ng;
        for (int g = 0; g < ng; g++) {
            uint16_t item = get_u16(buf + pos); pos += 2;
            uint8_t cnt = buf[pos++];
            if (item < 1 || item > EV_MAX_ITEM || cnt < 1 || cnt > EV_MAX_COUNT) goto bad;
            e->gifts[g].item = item;
            e->gifts[g].count = cnt;
        }
    }
    if (pos != n) goto bad;

    if (count) memcpy(g_events, tmp, count * sizeof g_events[0]);
    g_nevents = (int)count;
    g_known = 1;
    return;

bad:
    logf_line(MT_LOG_WARN, "feed: ignoring damaged kept events file");
}

/* ---------------------------------------------------------------- timers & round control */
static void schedule_next(uint64_t wait_s) {
    g_wait_s = wait_s;
    if (g_have_now) { g_next_due = g_now + wait_s; g_due_known = 1; }
    else g_due_known = 0;
}

static void finish_round_fail(const char *msg) {
    g_inflight = 0;
    g_expect = next_seq(); /* invalidate any late callback */
    if (msg) logf_line(MT_LOG_WARN, "feed: %s (keeping %d event(s); retrying in 5m)", msg, g_nevents);
    schedule_next(FEED_RETRY_S);
}

static void finish_round_ok(void) {
    g_inflight = 0;
    g_expect = next_seq();
    if (g_stage_n > 0) memcpy(g_events, g_stage, (size_t)g_stage_n * sizeof g_events[0]);
    g_nevents = g_stage_n;
    g_known = 1;
    cache_save();
    schedule_next(FEED_OK_S);
}

static void on_net(MtMod *mod, int status, const char *body, size_t n, void *user);

static void send_get(const char *file) {
    char url[256];
    int len = snprintf(url, sizeof url, "%s%s", FEED_BASE_URL, file);
    if (len <= 0 || (size_t)len >= sizeof url) { finish_round_fail("URL too long"); return; }

    g_expect = next_seq();
    g_inflight = 1;
    if (g_have_now) { g_req_started = g_now; g_req_known = 1; }
    else g_req_known = 0;

    int rc = H->net_request(g_mod, "GET", url, NULL, on_net, (void *)g_expect);
    if (rc != MT_OK) {
        char msg[128];
        snprintf(msg, sizeof msg, "net_request failed (%d) for %s", rc, file);
        finish_round_fail(msg);
    }
}

static void start_round(void) {
    if (!CAN(net_request)) return;
    memset(&g_idx, 0, sizeof g_idx);
    memset(g_stage, 0, sizeof g_stage);
    g_stage_n = 0;
    g_step = -1;
    send_get("index.json");
}

static void on_net(MtMod *mod, int status, const char *body, size_t n, void *user) {
    if (!g_inflight || mod != g_mod || (uintptr_t)user != g_expect) return; /* late or stale answer */
    g_inflight = 0;

    const char *what = g_step < 0 ? "index.json" : g_idx.file[g_step];
    if (status != 200) {
        char msg[128];
        snprintf(msg, sizeof msg, "%s returned HTTP %d", what, status);
        finish_round_fail(msg);
        return;
    }
    /* An event too big for this version is skipped like one of a newer format: failing the round would leave this version without
       any new event for as long as that file is listed */
    if (g_step >= 0 && n > EV_MAX_FILE) {
        logf_line(MT_LOG_INFO, "feed: skipping %s: %zu bytes", what, n);
        if (++g_step < g_idx.n) send_get(g_idx.file[g_step]);
        else finish_round_ok();
        return;
    }
    if (n > EV_MAX_FILE || (n > 0 && !body)) {
        char msg[128];
        snprintf(msg, sizeof msg, "%s exceeds max file size (%zu bytes)", what, n);
        finish_round_fail(msg);
        return;
    }

    char why[192] = "";
    if (g_step < 0) {
        int r = ev_parse_index(body ? body : "", n, &g_idx, why, sizeof why);
        if (r != EV_OK) {
            char msg[256];
            snprintf(msg, sizeof msg, "index.json invalid: %s", why[0] ? why : "parse error");
            finish_round_fail(msg);
            return;
        }
        if (g_idx.n == 0) { finish_round_ok(); return; }
        g_step = 0;
        send_get(g_idx.file[0]);
        return;
    }

    Event ev;
    int r = ev_parse_event(body ? body : "", n, what, &ev, why, sizeof why);
    if (r == EV_OK) {
        if (g_stage_n < EV_MAX_EVENTS) g_stage[g_stage_n++] = ev;
    } else if (r == EV_NEWER) {
        logf_line(MT_LOG_INFO, "feed: skipping %s: %s", what, why[0] ? why : "newer format");
    } else {
        logf_line(MT_LOG_WARN, "feed: skipping %s: %s", what, why[0] ? why : "invalid event");
    }

    g_step++;
    if (g_step < g_idx.n) send_get(g_idx.file[g_step]);
    else finish_round_ok();
}

/* ---------------------------------------------------------------- local folder mode (RECOMPIA_EVENTS_DIR) */
static void log_local_err(const char *msg) {
    if (strcmp(g_last_local_err, msg) != 0) {
        snprintf(g_last_local_err, sizeof g_last_local_err, "%s", msg);
        logf_line(MT_LOG_WARN, "feed: %s", msg);
    }
}

/* The folder is read every 5 seconds: a skipped file is logged once for each reason, not at every read */
static uint32_t g_skipped[EV_MAX_EVENTS];   /* for each place in the index, the checksum of the line logged last; 0: not skipped */
static void say_skip(int i, const char *file, const char *why) {
    char line[320];
    snprintf(line, sizeof line, "feed: skipping local %s: %s", file, why);
    uint32_t sum = ev_crc32((const uint8_t *)line, strlen(line));
    if (g_skipped[i] == sum) return;
    g_skipped[i] = sum;
    logf_line(MT_LOG_WARN, "%s", line);
}
static void load_local(void) {
    char path[2304], buf[EV_MAX_FILE + 1], why[192], msg[256];
    size_t n = 0;
    if (!join_path(g_local_dir, "index.json", path, sizeof path)) { log_local_err("RECOMPIA_EVENTS_DIR path too long"); return; }
    int rr = read_file_bounded(path, buf, EV_MAX_FILE, &n);
    if (rr == -1) { log_local_err("could not read local index.json"); return; }
    if (rr == -2) { log_local_err("local index.json exceeds EV_MAX_FILE"); return; }

    EvIndex idx;
    if (ev_parse_index(buf, n, &idx, why, sizeof why) != EV_OK) {
        snprintf(msg, sizeof msg, "local index.json invalid: %s", why);
        log_local_err(msg);
        return;
    }

    Event stage[EV_MAX_EVENTS];
    int sn = 0;
    for (int i = 0; i < idx.n; i++) {
        if (!join_path(g_local_dir, idx.file[i], path, sizeof path)) { log_local_err("local event path too long"); return; }
        rr = read_file_bounded(path, buf, EV_MAX_FILE, &n);
        if (rr == -1) {
            snprintf(msg, sizeof msg, "could not read local %s", idx.file[i]);
            log_local_err(msg);
            return;
        }
        if (rr == -2) { say_skip(i, idx.file[i], "too big"); continue; }
        Event ev;
        int r = ev_parse_event(buf, n, idx.file[i], &ev, why, sizeof why);
        if (r == EV_OK) {
            g_skipped[i] = 0;
            if (sn < EV_MAX_EVENTS) stage[sn++] = ev;
        } else say_skip(i, idx.file[i], why);
    }

    g_last_local_err[0] = '\0';
    if (sn > 0) memcpy(g_events, stage, (size_t)sn * sizeof g_events[0]);
    g_nevents = sn;
    g_known = 1;
}

/* ---------------------------------------------------------------- public interface */
void feed_start(const MtHost *h, MtMod *mod) {
    /* Reset everything except g_seq so late callbacks from an earlier run are dropped. */
    H = h;
    g_mod = mod;
    memset(g_events, 0, sizeof g_events);
    g_nevents = 0;
    g_known = 0;
    memset(&g_idx, 0, sizeof g_idx);
    memset(g_stage, 0, sizeof g_stage);
    g_stage_n = 0;
    g_step = -1;
    g_inflight = 0;
    g_expect = next_seq();
    g_have_now = 0;
    g_now = 0;
    g_due_known = 0;
    g_next_due = 0;
    g_wait_s = 0;
    g_req_known = 0;
    g_req_started = 0;
    g_local_mode = 0;
    g_local_dir[0] = '\0';
    g_last_local_err[0] = '\0';
    memset(g_skipped, 0, sizeof g_skipped);

    if (!H) return;

    const char *env = getenv("RECOMPIA_EVENTS_DIR");
    if (env && env[0]) {
        if (strlen(env) >= sizeof g_local_dir) {
            logf_line(MT_LOG_WARN, "feed: RECOMPIA_EVENTS_DIR path too long");
            return;
        }
        snprintf(g_local_dir, sizeof g_local_dir, "%s", env);
        g_local_mode = 1;
        logf_line(MT_LOG_INFO, "feed: reading local events from %s", g_local_dir);
        load_local();
        schedule_next(FEED_LOCAL_S);
        return;
    }

    cache_load();
    if (CAN(net_request)) {
        start_round();
    } else {
        logf_line(MT_LOG_INFO, "feed: host has no net_request; using %d kept event(s)", g_nevents);
    }
}

void feed_tick(uint64_t now_s) {
    if (!H) return;
    if (g_have_now && now_s < g_now) return; /* clock must not move backwards */
    g_now = now_s;
    g_have_now = 1;

    if (g_local_mode) {
        if (!g_due_known) { g_next_due = now_s + g_wait_s; g_due_known = 1; return; }
        if (now_s >= g_next_due) {
            load_local();
            g_next_due = now_s + FEED_LOCAL_S;
        }
        return;
    }

    if (!CAN(net_request)) return;

    if (g_inflight) {
        if (!g_req_known) { g_req_started = now_s; g_req_known = 1; return; }
        if (now_s - g_req_started >= FEED_RETRY_S) {
            /* Hung request: abandon this round (keeping the old set) and start fresh; any late answer will fail g_expect. */
            logf_line(MT_LOG_WARN, "feed: request timed out (keeping %d event(s); starting new round)", g_nevents);
            g_inflight = 0;
            g_expect = next_seq();
            start_round();
        }
        return;
    }

    if (!g_due_known) { g_next_due = now_s + g_wait_s; g_due_known = 1; return; }
    if (now_s >= g_next_due) start_round();
}

int feed_known(void) { return g_known; }

int feed_events(const Event **out) {
    if (out) *out = g_events;
    return g_nevents;
}
