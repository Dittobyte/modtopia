/* Recompia Events tests: strict parser (parse.c) and feed/cache/local-dir state machine (feed.c).
   Also exposes --check-index <path> and --check-event <filename> <path> so test_check_events.py can verify
   parse.c and scripts/check_events.py agree on every sample.
   MIT. */
#include "events.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#define SETENV(k, v) _putenv_s((k), (v) ? (v) : "")
#else
#include <sys/stat.h>
#define MKDIR(p) mkdir((p), 0755)
#define SETENV(k, v) ((v) && (v)[0] ? setenv((k), (v), 1) : unsetenv(k))
#endif

static int g_checks, g_fail;
#define CHECK(c) do { g_checks++; if (!(c)) { g_fail++; fprintf(stderr, "%s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #c); } } while (0)
#define CHECKS(a, b) do { \
    const char *a_ = (a), *b_ = (b); g_checks++; \
    if (!a_ || !b_ || strcmp(a_, b_) != 0) { \
        g_fail++; fprintf(stderr, "%s:%d: \"%s\" != \"%s\"\n", __FILE__, __LINE__, a_ ? a_ : "(null)", b_ ? b_ : "(null)"); \
    } \
} while (0)

/* ---------------------------------------------------------------- helpers */
static int read_all_file(const char *path, char **out, size_t *out_n) {
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return -1; }
    long sz = ftell(f);
    if (sz < 0) { fclose(f); return -1; }
    rewind(f);
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return -1; }
    size_t r = sz ? fread(buf, 1, (size_t)sz, f) : 0;
    fclose(f);
    if (r != (size_t)sz) { free(buf); return -1; }
    buf[sz] = '\0';
    *out = buf;
    *out_n = (size_t)sz;
    return 0;
}

static int write_all_file(const char *path, const void *data, size_t n) {
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    int ok = (n == 0 || fwrite(data, 1, n, f) == n);
    if (fclose(f) != 0) ok = 0;
    return ok ? 0 : -1;
}

/* Allocates an exact-size non-NUL-terminated copy to catch any read past n. */
static char *exact_copy(const char *s, size_t n) {
    char *p = (char *)malloc(n ? n : 1);
    if (n) memcpy(p, s, n);
    return p;
}

static int parse_idx_exact(const char *s, size_t n, EvIndex *out, char *why, size_t why_n) {
    char *buf = exact_copy(s, n);
    int r = ev_parse_index(buf, n, out, why, why_n);
    free(buf);
    return r;
}

static int parse_ev_exact(const char *s, size_t n, const char *file, Event *out, char *why, size_t why_n) {
    char *buf = exact_copy(s, n);
    int r = ev_parse_event(buf, n, file, out, why, why_n);
    free(buf);
    return r;
}

/* ---------------------------------------------------------------- parser tests */
static const char k_good_index[] =
    "{\"format\": 1, \"events\": [\"new-year-2027.json\", \"spring-01.json\"], \"extra\": {\"k\": [1.5, true, false, null]}}";

static const char k_good_event[] =
    "{"
    "\"format\": 1,"
    "\"id\": \"new-year-2027\","
    "\"number\": 1262,"
    "\"title\": \"Happy New Year! \\uD83C\\uDF89\","
    "\"text\": \"Caf\\u00e9 gift for everyone!\","
    "\"starts\": \"2026-12-31\","
    "\"ends\": \"2027-01-14\","
    "\"gifts\": ["
    "  {\"item\": 92, \"name\": \"Star Piece\", \"count\": 3},"
    "  {\"item\": 5999, \"count\": 99, \"future_meta\": [1, 2.5, null]}"
    "],"
    "\"unknown_future_key\": {\"nested\": [1, 2, 3]}"
    "}";

static void test_parse_good(void) {
    char why[192];
    EvIndex idx;
    Event ev;

    /* Empty index */
    const char *empty_idx = "{\"format\":1,\"events\":[]}";
    CHECK(parse_idx_exact(empty_idx, strlen(empty_idx), &idx, why, sizeof why) == EV_OK);
    CHECK(idx.n == 0);

    /* Good index with unknown keys & floats in unknown fields */
    CHECK(parse_idx_exact(k_good_index, strlen(k_good_index), &idx, why, sizeof why) == EV_OK);
    CHECK(idx.n == 2);
    CHECKS(idx.file[0], "new-year-2027.json");
    CHECKS(idx.file[1], "spring-01.json");

    /* Escaped key "\u0066ormat" and long unknown key (> 64 bytes) */
    const char *esc_idx = "{\"\\u0066ormat\":1,\"events\":[\"a.json\"],"
                          "\"this_is_a_very_long_unknown_key_exceeding_sixty_four_bytes_for_testing_purposes\":true}";
    CHECK(parse_idx_exact(esc_idx, strlen(esc_idx), &idx, why, sizeof why) == EV_OK);
    CHECK(idx.n == 1 && strcmp(idx.file[0], "a.json") == 0);

    /* Max 32 events in index */
    char max_idx[2048];
    size_t pos = (size_t)snprintf(max_idx, sizeof max_idx, "{\"format\":1,\"events\":[");
    for (int i = 0; i < EV_MAX_EVENTS; i++)
        pos += (size_t)snprintf(max_idx + pos, sizeof max_idx - pos, "%s\"ev-%02d.json\"", i ? "," : "", i);
    pos += (size_t)snprintf(max_idx + pos, sizeof max_idx - pos, "]}");
    CHECK(parse_idx_exact(max_idx, pos, &idx, why, sizeof why) == EV_OK);
    CHECK(idx.n == EV_MAX_EVENTS);

    /* Good event: surrogate pair, \u escape, optional name omitted on 2nd gift, unknown keys */
    CHECK(parse_ev_exact(k_good_event, strlen(k_good_event), "new-year-2027.json", &ev, why, sizeof why) == EV_OK);
    CHECKS(ev.id, "new-year-2027");
    CHECKS(ev.title, "Happy New Year! \xf0\x9f\x8e\x89");
    CHECKS(ev.text, "Caf\xc3\xa9 gift for everyone!");
    CHECK(ev.starts == 20261231 && ev.ends == 20270114);
    CHECK(ev.number == 1262);
    CHECK(ev.ngifts == 2);
    CHECK(ev.gifts[0].item == 92 && ev.gifts[0].count == 3);
    CHECK(ev.gifts[1].item == 5999 && ev.gifts[1].count == 99);

    /* Same-day leap-year event (2024-02-29 and 2000-02-29) & max boundary lengths */
    char id47[48], fname52[56], title95[96], text255[256], big_ev[1024];
    memset(id47, 'a', 47); id47[47] = '\0';
    snprintf(fname52, sizeof fname52, "%s.json", id47);
    memset(title95, 'T', 95); title95[95] = '\0';
    memset(text255, 'X', 255); text255[255] = '\0';
    int bn = snprintf(big_ev, sizeof big_ev,
        "{\"format\":1,\"id\":\"%s\",\"number\":1100,\"title\":\"%s\",\"text\":\"%s\","
        "\"starts\":\"2000-02-29\",\"ends\":\"2024-02-29\","
        "\"gifts\":[{\"item\":1,\"count\":1},{\"item\":2,\"count\":2},{\"item\":3,\"count\":3},{\"item\":4,\"count\":4},"
        "{\"item\":5,\"count\":5},{\"item\":6,\"count\":6}]}",
        id47, title95, text255);
    CHECK(parse_ev_exact(big_ev, (size_t)bn, fname52, &ev, why, sizeof why) == EV_OK);
    CHECK(ev.starts == 20000229 && ev.ends == 20240229 && ev.ngifts == 6);
    CHECK(strlen(ev.id) == 47 && strlen(ev.title) == 95 && strlen(ev.text) == 255);

    /* Same day starts == ends */
    const char *oneday = "{\"format\":1,\"id\":\"d\",\"number\":1100,\"title\":\"D\",\"text\":\"T\",\"starts\":\"2026-05-05\",\"ends\":\"2026-05-05\",\"gifts\":[{\"item\":1,\"count\":1}]}";
    CHECK(parse_ev_exact(oneday, strlen(oneday), "d.json", &ev, why, sizeof why) == EV_OK);
    CHECK(ev.starts == 20260505 && ev.ends == 20260505);

    /* Duplicate unknown keys are allowed (only duplicate known keys are rejected) */
    const char *dup_unk = "{\"format\":1,\"x\":1,\"x\":2,\"events\":[]}";
    CHECK(parse_idx_exact(dup_unk, strlen(dup_unk), &idx, why, sizeof why) == EV_OK);
}

static void test_parse_code(void) {
    static const struct { int format; const char *extra; int result, quiet; const char *code; } k[] = {
        {2, "", EV_OK, 0, ""},
        {2, "\"code\":\"ABCDEFGH12345678\",", EV_OK, 1, "ABCDEFGH12345678"},
        {2, "\"code\":\"A\",\"quiet\":false,", EV_OK, 1, "A"},
        {2, "\"quiet\":true,", EV_OK, 1, ""},
        {2, "\"quiet\":false,", EV_OK, 0, ""},
        {1, "\"code\":\"A\",", EV_BAD, 0, ""},
        {1, "\"quiet\":true,", EV_BAD, 0, ""},
        {2, "\"code\":\"\",", EV_BAD, 0, ""},
        {2, "\"code\":\"ABCDEFGH123456789\",", EV_BAD, 0, ""},
        {2, "\"code\":\"abc\",", EV_BAD, 0, ""},
        {2, "\"code\":\"A B\",", EV_BAD, 0, ""},
        {2, "\"code\":5,", EV_BAD, 0, ""},
        {2, "\"code\":\"A\",\"code\":\"A\",", EV_BAD, 0, ""},
        {2, "\"quiet\":1,", EV_BAD, 0, ""},
        {2, "\"quiet\":\"true\",", EV_BAD, 0, ""},
        {2, "\"quiet\":true,\"quiet\":true,", EV_BAD, 0, ""},
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; i++) {
        char json[512], why[192];
        Event ev;
        int n = snprintf(json, sizeof json, "{\"format\":%d,\"id\":\"ev\",%s\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\","
                         "\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}", k[i].format, k[i].extra);
        int r = parse_ev_exact(json, (size_t)n, "ev.json", &ev, why, sizeof why);
        CHECK(r == k[i].result);
        if (r == EV_OK) { CHECK(ev.quiet == k[i].quiet); CHECKS(ev.code, k[i].code); }
    }
}

static void test_parse_newer(void) {
    char why[192];
    EvIndex idx;
    Event ev;

    /* Format > EV_FORMAT gives EV_NEWER even when format is last and other parts are unknown */
    const char *newer_idx = "{\"future\":[{\"a\":1.5}],\"format\":3}";
    CHECK(parse_idx_exact(newer_idx, strlen(newer_idx), &idx, why, sizeof why) == EV_NEWER);

    const char *newer_ev = "{\"quests\":[{\"goal\":10}],\"id\":12345,\"format\":99}";
    CHECK(parse_ev_exact(newer_ev, strlen(newer_ev), "q.json", &ev, why, sizeof why) == EV_NEWER);

    /* Format > EV_FORMAT with invalid JSON or duplicate format is still EV_BAD */
    const char *bad_newer1 = "{\"format\":3,\"broken\":";
    CHECK(parse_ev_exact(bad_newer1, strlen(bad_newer1), "q.json", &ev, why, sizeof why) == EV_BAD);
    const char *bad_newer2 = "{\"format\":3,\"format\":3}";
    CHECK(parse_ev_exact(bad_newer2, strlen(bad_newer2), "q.json", &ev, why, sizeof why) == EV_BAD);
}

static void test_parse_bad_and_hostile(void) {
    char why[192];
    EvIndex idx;
    Event ev;

    /* NULL / empty / over EV_MAX_FILE */
    CHECK(ev_parse_index(NULL, 0, &idx, why, sizeof why) == EV_BAD);
    CHECK(ev_parse_index("", 0, &idx, why, sizeof why) == EV_BAD);
    CHECK(ev_parse_index("{\"format\":1,\"events\":[]}", 24, NULL, why, sizeof why) == EV_BAD);
    CHECK(ev_parse_event(k_good_event, strlen(k_good_event), NULL, &ev, why, sizeof why) == EV_BAD);
    CHECK(ev_parse_event(k_good_event, strlen(k_good_event), "../new-year-2027.json", &ev, why, sizeof why) == EV_BAD);

    char *huge = (char *)malloc(EV_MAX_FILE + 16);
    memset(huge, ' ', EV_MAX_FILE + 16);
    memcpy(huge, "{\"format\":1,\"events\":[]}", 24);
    CHECK(ev_parse_index(huge, EV_MAX_FILE + 1, &idx, why, sizeof why) == EV_BAD);
    CHECK(ev_parse_index(huge, EV_MAX_FILE, &idx, why, sizeof why) == EV_OK); /* exact limit ok */
    free(huge);

    /* Bad index cases */
    static const char *const bad_idx[] = {
        "\xef\xbb\xbf{\"format\":1,\"events\":[]}", /* BOM */
        "[]",
        "{}",
        "{\"format\":0,\"events\":[]}",
        "{\"format\":-1,\"events\":[]}",
        "{\"format\":1.0,\"events\":[]}",
        "{\"format\":1e0,\"events\":[]}",
        "{\"format\":\"1\",\"events\":[]}",
        "{\"format\":true,\"events\":[]}",
        "{\"format\":1,\"format\":1,\"events\":[]}",
        "{\"format\":1,\"\\u0066ormat\":1,\"events\":[]}",
        "{\"format\":1}",
        "{\"format\":1,\"events\":[],\"events\":[]}",
        "{\"format\":1,\"events\":{}}",
        "{\"format\":1,\"events\":[\"a.json\",\"a.json\"]}",
        "{\"format\":1,\"events\":[\"../a.json\"]}",
        "{\"format\":1,\"events\":[\"sub/a.json\"]}",
        "{\"format\":1,\"events\":[\"sub\\\\a.json\"]}",
        "{\"format\":1,\"events\":[\"Upper.json\"]}",
        "{\"format\":1,\"events\":[\"bad_id.json\"]}",
        "{\"format\":1,\"events\":[\".json\"]}",
        "{\"format\":1,\"events\":[\"no-ext\"]}",
        "{\"format\":1,\"events\":[\"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa.json\"]}", /* 48-char id */
        "{\"format\":1,\"events\":[\"a.json\",]}",
        "{\"format\":1,\"events\":[]} trailing",
        "{\"format\":1,\"events\":[],\"x\":NaN}",
        "{\"format\":1,\"events\":[],\"x\":Infinity}",
        "{\"format\":1,\"events\":[],\"x\":01}",
        "{\"format\":99999999999999999999999,\"events\":[]}",
        "{\"format\\u0000\":1,\"events\":[]}",
    };
    for (size_t i = 0; i < sizeof bad_idx / sizeof bad_idx[0]; i++) {
        int r = parse_idx_exact(bad_idx[i], strlen(bad_idx[i]), &idx, why, sizeof why);
        CHECK(r == EV_BAD);
        if (r != EV_BAD) fprintf(stderr, "  bad_idx[%zu] unexpectedly returned %d: %s\n", i, r, bad_idx[i]);
    }

    /* 33 events in index -> EV_BAD */
    char too_many_idx[2048];
    size_t pos = (size_t)snprintf(too_many_idx, sizeof too_many_idx, "{\"format\":1,\"events\":[");
    for (int i = 0; i <= EV_MAX_EVENTS; i++)
        pos += (size_t)snprintf(too_many_idx + pos, sizeof too_many_idx - pos, "%s\"e-%02d.json\"", i ? "," : "", i);
    pos += (size_t)snprintf(too_many_idx + pos, sizeof too_many_idx - pos, "]}");
    CHECK(parse_idx_exact(too_many_idx, pos, &idx, why, sizeof why) == EV_BAD);

    /* Bad event cases (against "ev.json") */
    static const char *const bad_ev[] = {
        /* mismatch id */
        "{\"format\":1,\"id\":\"other\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        /* missing fields */
        "{\"format\":1,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\"}",
        /* duplicate known keys */
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1,\"name\":\"A\",\"name\":\"B\"}]}",
        /* bad dates */
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-02-29\",\"ends\":\"2026-03-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"1900-02-29\",\"ends\":\"1900-03-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2100-02-29\",\"ends\":\"2100-03-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-04-31\",\"ends\":\"2026-05-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-13-01\",\"ends\":\"2026-13-02\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"0000-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-10\",\"ends\":\"2026-01-09\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        /* number: missing, twice, outside 1024..2047, not a whole number */
        "{\"format\":1,\"id\":\"ev\",\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"number\":1101,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1023,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1263,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":-1,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100.0,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        /* gifts count/item bounds & floats */
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":0,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":6000,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1.0,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":0}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":100}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1e1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1},{\"item\":1,\"count\":1},{\"item\":1,\"count\":1},{\"item\":1,\"count\":1},{\"item\":1,\"count\":1},{\"item\":1,\"count\":1},{\"item\":1,\"count\":1},{\"item\":1,\"count\":1},{\"item\":1,\"count\":1}]}",
        /* empty / whitespace / control chars / surrogates / bad escapes */
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"   \",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"A\\nB\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"A\\tB\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"A\\u0000B\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"A\\u007fB\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"A\\u0085B\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"A\xc2\x85" "B\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"A\x7f" "B\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1,\"name\":\"\"}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1,\"name\":\"bad\\u0007\"}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"\\uD800\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"\\uD800\\u0041\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"\\uDC00\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"\\x41\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        /* invalid UTF-8 */
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"\xc0\xaf\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"\xed\xa0\x80\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"\xf4\x90\x80\x80\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"\x80\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}",
    };
    for (size_t i = 0; i < sizeof bad_ev / sizeof bad_ev[0]; i++) {
        int r = parse_ev_exact(bad_ev[i], strlen(bad_ev[i]), "ev.json", &ev, why, sizeof why);
        CHECK(r == EV_BAD);
        if (r != EV_BAD) fprintf(stderr, "  bad_ev[%zu] unexpectedly returned %d\n", i, r);
    }

    /* Too-long title (96 bytes) and too-long text (256 bytes) */
    char t96[97], x256[257], over_ev[512];
    memset(t96, 'A', 96); t96[96] = '\0';
    memset(x256, 'B', 256); x256[256] = '\0';
    int n1 = snprintf(over_ev, sizeof over_ev,
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"%s\",\"text\":\"X\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}", t96);
    CHECK(parse_ev_exact(over_ev, (size_t)n1, "ev.json", &ev, why, sizeof why) == EV_BAD);
    int n2 = snprintf(over_ev, sizeof over_ev,
        "{\"format\":1,\"id\":\"ev\",\"number\":1100,\"title\":\"T\",\"text\":\"%s\",\"starts\":\"2026-01-01\",\"ends\":\"2026-01-01\",\"gifts\":[{\"item\":1,\"count\":1}]}", x256);
    CHECK(parse_ev_exact(over_ev, (size_t)n2, "ev.json", &ev, why, sizeof why) == EV_BAD);

    /* Embedded NUL byte inside input */
    char nul_in[] = "{\"format\":1,\"events\":[]}\0 ";
    CHECK(parse_idx_exact(nul_in, sizeof nul_in - 1, &idx, why, sizeof why) == EV_BAD);

    /* Nesting limit: 32 total levels OK, 33 rejected, 10000 brackets no stack blow-up */
    char nest[512];
    size_t p = (size_t)snprintf(nest, sizeof nest, "{\"format\":1,\"events\":[],\"d\":");
    for (int i = 0; i < 31; i++) nest[p++] = '[';
    for (int i = 0; i < 31; i++) nest[p++] = ']';
    nest[p++] = '}';
    CHECK(parse_idx_exact(nest, p, &idx, why, sizeof why) == EV_OK);

    p = (size_t)snprintf(nest, sizeof nest, "{\"format\":1,\"events\":[],\"d\":");
    for (int i = 0; i < 32; i++) nest[p++] = '[';
    for (int i = 0; i < 32; i++) nest[p++] = ']';
    nest[p++] = '}';
    CHECK(parse_idx_exact(nest, p, &idx, why, sizeof why) == EV_BAD);

    char *bomb = (char *)malloc(12000);
    p = (size_t)snprintf(bomb, 12000, "{\"format\":1,\"events\":[],\"d\":");
    for (int i = 0; i < 5000; i++) bomb[p++] = '[';
    for (int i = 0; i < 5000; i++) bomb[p++] = ']';
    bomb[p++] = '}';
    CHECK(ev_parse_index(bomb, p, &idx, why, sizeof why) == EV_BAD);
    free(bomb);
}

static void test_parse_truncation_and_fuzz(void) {
    char why[192];
    EvIndex idx;
    Event ev;

    /* Every strict truncation of good index and good event must return EV_BAD */
    size_t ilen = strlen(k_good_index);
    for (size_t k = 0; k < ilen; k++) {
        int r = parse_idx_exact(k_good_index, k, &idx, why, sizeof why);
        CHECK(r == EV_BAD);
    }
    size_t elen = strlen(k_good_event);
    for (size_t k = 0; k < elen; k++) {
        int r = parse_ev_exact(k_good_event, k, "new-year-2027.json", &ev, why, sizeof why);
        CHECK(r == EV_BAD);
    }

    /* Deterministic random byte flips on good index and good event */
    uint32_t rng = 0x12345678u;
    char buf[1024];
    for (int iter = 0; iter < 500; iter++) {
        memcpy(buf, k_good_index, ilen);
        int flips = 1 + (int)(iter % 4);
        for (int f = 0; f < flips; f++) {
            rng = rng * 1664525u + 1013904223u;
            size_t at = (size_t)(rng % (uint32_t)ilen);
            rng = rng * 1664525u + 1013904223u;
            buf[at] ^= (char)(1u + (rng % 255u));
        }
        int r = parse_idx_exact(buf, ilen, &idx, why, sizeof why);
        CHECK(r == EV_OK || r == EV_BAD || r == EV_NEWER);
        if (r == EV_OK) {
            CHECK(idx.n >= 0 && idx.n <= EV_MAX_EVENTS);
            for (int i = 0; i < idx.n; i++) CHECK(strlen(idx.file[i]) >= 6 && strlen(idx.file[i]) <= 52);
        }
    }

    for (int iter = 0; iter < 500; iter++) {
        memcpy(buf, k_good_event, elen);
        int flips = 1 + (int)(iter % 4);
        for (int f = 0; f < flips; f++) {
            rng = rng * 1664525u + 1013904223u;
            size_t at = (size_t)(rng % (uint32_t)elen);
            rng = rng * 1664525u + 1013904223u;
            buf[at] ^= (char)(1u + (rng % 255u));
        }
        int r = parse_ev_exact(buf, elen, "new-year-2027.json", &ev, why, sizeof why);
        CHECK(r == EV_OK || r == EV_BAD || r == EV_NEWER);
        if (r == EV_OK) {
            CHECK(strcmp(ev.id, "new-year-2027") == 0);
            CHECK(ev.ends >= ev.starts);
            CHECK(ev.ngifts >= 1 && ev.ngifts <= EV_MAX_GIFTS);
            for (int g = 0; g < ev.ngifts; g++) {
                CHECK(ev.gifts[g].item >= 1 && ev.gifts[g].item <= EV_MAX_ITEM);
                CHECK(ev.gifts[g].count >= 1 && ev.gifts[g].count <= EV_MAX_COUNT);
            }
        }
    }
}

/* ---------------------------------------------------------------- fake MtHost for feed tests */
#define MAX_PENDING 32
#define MAX_LOGS    64

typedef struct {
    MtMod *mod;
    char method[16];
    char url[256];
    int has_body;
    MtNetFn done;
    void *user;
    int answered;
} FakeReq;

static struct {
    char data_dir[512];
    int req_count;
    int inflight_now;
    int max_inflight;
    int net_rc;
    FakeReq reqs[MAX_PENDING];
    int nlogs;
    int log_levels[MAX_LOGS];
    char logs[MAX_LOGS][256];
} F;

static void fake_reset(const char *data_dir) {
    memset(&F, 0, sizeof F);
    snprintf(F.data_dir, sizeof F.data_dir, "%s", data_dir ? data_dir : "");
    F.net_rc = MT_OK;
}

static void fake_log(MtMod *mod, int level, const char *line) {
    (void)mod;
    if (F.nlogs < MAX_LOGS) {
        F.log_levels[F.nlogs] = level;
        snprintf(F.logs[F.nlogs], sizeof F.logs[0], "%s", line ? line : "");
        F.nlogs++;
    }
}

static const char *fake_data_dir(MtMod *mod) {
    (void)mod;
    return F.data_dir[0] ? F.data_dir : NULL;
}

static int fake_net_request(MtMod *mod, const char *method, const char *url, const char *body, MtNetFn done, void *user) {
    if (F.net_rc != MT_OK) return F.net_rc;
    if (F.req_count >= MAX_PENDING) return MT_ERR_STATE;
    FakeReq *r = &F.reqs[F.req_count++];
    memset(r, 0, sizeof *r);
    r->mod = mod;
    snprintf(r->method, sizeof r->method, "%s", method ? method : "");
    snprintf(r->url, sizeof r->url, "%s", url ? url : "");
    r->has_body = body != NULL;
    r->done = done;
    r->user = user;
    F.inflight_now++;
    if (F.inflight_now > F.max_inflight) F.max_inflight = F.inflight_now;
    return MT_OK;
}

static void fake_answer(int idx, int status, const char *body, size_t n) {
    CHECK(idx < F.req_count);
    if (idx >= F.req_count) return;
    FakeReq *r = &F.reqs[idx];
    if (!r->answered) { r->answered = 1; F.inflight_now--; }
    r->done(r->mod, status, body, n, r->user);
}

static int logs_contain(const char *needle) {
    for (int i = 0; i < F.nlogs; i++)
        if (strstr(F.logs[i], needle)) return 1;
    return 0;
}

static MtHost make_host(void) {
    MtHost h;
    memset(&h, 0, sizeof h);
    h.size = sizeof h;
    h.api_version = MT_API_VERSION;
    h.log = fake_log;
    h.data_dir = fake_data_dir;
    h.net_request = fake_net_request;
    return h;
}

static const char k_ev1[] =
    "{\"format\":1,\"id\":\"ev-one\",\"number\":1100,\"title\":\"One\",\"text\":\"First gift\",\"starts\":\"2026-12-01\",\"ends\":\"2026-12-31\",\"gifts\":[{\"item\":10,\"name\":\"Potion\",\"count\":2}]}";
static const char k_ev2[] =
    "{\"format\":2,\"id\":\"ev-two\",\"code\":\"TW0\",\"number\":1101,\"title\":\"Two\",\"text\":\"Second gift\",\"starts\":\"2027-01-01\",\"ends\":\"2027-01-31\",\"gifts\":[{\"item\":20,\"name\":\"Berry\",\"count\":5}]}";
static const char k_ev_bad[] = "{\"format\":1,\"id\":\"ev-bad\",\"number\":1100,\"title\":\"Broken\",\"starts\":\"2026-02-29\"}";
static const char k_ev_newer[] = "{\"format\":3,\"id\":\"ev-newer\",\"number\":1100,\"quests\":[]}";

static void test_feed(void) {
    SETENV("RECOMPIA_EVENTS_DIR", "");

    const char *work_data = "recompia_events_test_data";
    const char *work_local = "recompia_events_test_local";
    MKDIR(work_data);
    MKDIR(work_local);

    char cache_path[512];
    snprintf(cache_path, sizeof cache_path, "%s/events.cache", work_data);
    remove(cache_path);

    MtHost host = make_host();
    MtMod *mod = (MtMod *)(uintptr_t)0x1234;
    const Event *evs = NULL;

    /* 1. Success: one request at a time, plain GET, no query strings, atomic swap, 30-min refresh */
    fake_reset(work_data);
    feed_start(&host, mod);
    CHECK(F.req_count == 1);
    CHECKS(F.reqs[0].method, "GET");
    CHECKS(F.reqs[0].url, "https://raw.githubusercontent.com/Dittobyte/modtopia/main/events/index.json");
    CHECK(!F.reqs[0].has_body);
    CHECK(strchr(F.reqs[0].url, '?') == NULL);
    CHECK(feed_events(&evs) == 0);

    feed_tick(100);
    const char *idx12 = "{\"format\":1,\"events\":[\"ev-one.json\",\"ev-two.json\"]}";
    fake_answer(0, 200, idx12, strlen(idx12));
    CHECK(F.req_count == 2);
    CHECKS(F.reqs[1].url, "https://raw.githubusercontent.com/Dittobyte/modtopia/main/events/ev-one.json");
    CHECK(F.max_inflight == 1);

    fake_answer(1, 200, k_ev1, strlen(k_ev1));
    CHECK(F.req_count == 3);
    CHECKS(F.reqs[2].url, "https://raw.githubusercontent.com/Dittobyte/modtopia/main/events/ev-two.json");
    /* Mid-round: set must not be half there yet */
    CHECK(feed_events(&evs) == 0);

    fake_answer(2, 200, k_ev2, strlen(k_ev2));
    CHECK(F.max_inflight == 1);
    CHECK(feed_events(&evs) == 2);
    CHECKS(evs[0].id, "ev-one");
    CHECKS(evs[1].id, "ev-two");

    /* 30 minute refresh interval: not at +1799s, starts at +1800s */
    feed_tick(1899);
    CHECK(F.req_count == 3);
    feed_tick(1900);
    CHECK(F.req_count == 4);
    CHECKS(F.reqs[3].url, "https://raw.githubusercontent.com/Dittobyte/modtopia/main/events/index.json");

    /* 2. Failed request (HTTP 500 on index, HTTP 404 on 2nd event, > EV_MAX_FILE) keeps whole old set and retries in 5m */
    fake_answer(3, 500, "err", 3);
    CHECK(feed_events(&evs) == 2);
    CHECKS(evs[0].id, "ev-one");
    feed_tick(1900 + 299);
    CHECK(F.req_count == 4);
    feed_tick(1900 + 300);
    CHECK(F.req_count == 5);

    /* Index OK, ev-one OK, ev-two 404 -> keeps whole old set */
    fake_answer(4, 200, idx12, strlen(idx12));
    fake_answer(5, 200, k_ev1, strlen(k_ev1));
    fake_answer(6, 404, "not found", 9);
    CHECK(feed_events(&evs) == 2);
    CHECKS(evs[0].id, "ev-one");
    CHECKS(evs[1].id, "ev-two");

    /* Retry at +300s, response over EV_MAX_FILE keeps whole old set */
    feed_tick(2200 + 300);
    CHECK(F.req_count == 8);
    char *oversize = (char *)malloc(EV_MAX_FILE + 2);
    memset(oversize, ' ', EV_MAX_FILE + 2);
    fake_answer(7, 200, oversize, EV_MAX_FILE + 1);
    free(oversize);
    CHECK(feed_events(&evs) == 2);

    /* 3. One bad event + one newer event: skipped with one log line each, others still count */
    F.nlogs = 0;
    feed_tick(2500 + 300);
    CHECK(F.req_count == 9);
    const char *idx_mixed = "{\"format\":1,\"events\":[\"ev-one.json\",\"ev-bad.json\",\"ev-newer.json\",\"ev-two.json\"]}";
    fake_answer(8, 200, idx_mixed, strlen(idx_mixed));
    fake_answer(9, 200, k_ev1, strlen(k_ev1));
    fake_answer(10, 200, k_ev_bad, strlen(k_ev_bad));
    fake_answer(11, 200, k_ev_newer, strlen(k_ev_newer));
    fake_answer(12, 200, k_ev2, strlen(k_ev2));
    CHECK(feed_events(&evs) == 2);
    CHECKS(evs[0].id, "ev-one");
    CHECKS(evs[1].id, "ev-two");
    CHECK(logs_contain("ev-bad.json"));
    CHECK(logs_contain("ev-newer.json"));

    /* 3b. An event over EV_MAX_FILE (a later version's big file) is skipped, first or last in the list: it must not stop the others */
    {
        const char *idx_big = "{\"format\":1,\"events\":[\"ev-big.json\",\"ev-one.json\",\"ev-two.json\",\"ev-huge.json\"]}";
        char *big = (char *)malloc(EV_MAX_FILE + 1);
        memset(big, ' ', EV_MAX_FILE + 1);
        F.nlogs = 0;
        feed_tick(2800 + 1800);
        CHECK(F.req_count == 14);
        fake_answer(13, 200, idx_big, strlen(idx_big));
        fake_answer(14, 200, big, EV_MAX_FILE + 1);
        fake_answer(15, 200, k_ev1, strlen(k_ev1));
        fake_answer(16, 200, k_ev2, strlen(k_ev2));
        fake_answer(17, 200, big, EV_MAX_FILE + 1);
        free(big);
        CHECK(F.req_count == 18);
        CHECK(feed_events(&evs) == 2);
        CHECKS(evs[0].id, "ev-one");
        CHECK(logs_contain("ev-big.json"));
        CHECK(logs_contain("ev-huge.json"));
        feed_tick(4600 + 1799);
        CHECK(F.req_count == 18);   /* a good round: the next one after 30 minutes */
    }

    /* 4. Offline start: kept set loaded from data_dir even when net fails immediately */
    fake_reset(work_data);
    feed_start(&host, mod);
    CHECK(feed_events(&evs) == 2);
    CHECKS(evs[0].id, "ev-one");
    CHECKS(evs[1].id, "ev-two");
    CHECK(feed_known());
    CHECK(evs[0].number == 1100 && !evs[0].quiet && !evs[0].code[0]);
    CHECK(evs[1].number == 1101 && evs[1].quiet);
    CHECKS(evs[1].code, "TW0");
    fake_answer(0, 0, "", 0);
    CHECK(feed_events(&evs) == 2);

    /* Host without net_request (NULL and old host size) still loads kept set */
    MtHost no_net = host;
    no_net.net_request = NULL;
    fake_reset(work_data);
    feed_start(&no_net, mod);
    CHECK(F.req_count == 0);
    CHECK(feed_events(&evs) == 2);
    feed_tick(10000);
    CHECK(F.req_count == 0);

    MtHost old_host = host;
    old_host.size = (uint32_t)offsetof(MtHost, net_request); /* MT_HOST_HAS(h, net_request) == 0 */
    fake_reset(work_data);
    feed_start(&old_host, mod);
    CHECK(F.req_count == 0);
    CHECK(feed_events(&evs) == 2);

    /* 5. Withdrawal: remove ev-one from index, then empty index -> empty set persisted to cache */
    fake_reset(work_data);
    feed_start(&host, mod);
    feed_tick(10);
    const char *idx_two = "{\"format\":1,\"events\":[\"ev-two.json\"]}";
    fake_answer(0, 200, idx_two, strlen(idx_two));
    fake_answer(1, 200, k_ev2, strlen(k_ev2));
    CHECK(feed_events(&evs) == 1);
    CHECKS(evs[0].id, "ev-two");

    feed_tick(10 + 1800);
    const char *idx_empty = "{\"format\":1,\"events\":[]}";
    fake_answer(2, 200, idx_empty, strlen(idx_empty));
    CHECK(feed_events(&evs) == 0);

    /* Offline start now sees 0 events (withdrawn events don't return) */
    fake_reset(work_data);
    feed_start(&no_net, mod);
    CHECK(feed_events(&evs) == 0);

    /* 6. Damaged kept set file is ignored cleanly */
    fake_reset(work_data);
    feed_start(&host, mod);
    fake_answer(0, 200, idx_two, strlen(idx_two));
    fake_answer(1, 200, k_ev2, strlen(k_ev2));
    CHECK(feed_events(&evs) == 1);

    char *raw_cache = NULL;
    size_t raw_n = 0;
    CHECK(read_all_file(cache_path, &raw_cache, &raw_n) == 0 && raw_n > 16);
    raw_cache[raw_n - 1] ^= 0x55; /* flip last byte */
    CHECK(write_all_file(cache_path, raw_cache, raw_n) == 0);
    free(raw_cache);

    fake_reset(work_data);
    feed_start(&no_net, mod);
    CHECK(feed_events(&evs) == 0);
    CHECK(!feed_known());
    CHECK(logs_contain("damaged"));

    /* Restore valid 1-event cache for subsequent tests */
    fake_reset(work_data);
    feed_start(&host, mod);
    fake_answer(0, 200, idx_two, strlen(idx_two));
    fake_answer(1, 200, k_ev2, strlen(k_ev2));
    CHECK(feed_events(&evs) == 1);

    /* 7. Late answers must never mix two rounds */
    fake_reset(work_data);
    feed_start(&host, mod);
    feed_tick(100);
    CHECK(F.req_count == 1); /* round 1 index (req 0), never answered */
    feed_tick(400); /* 300s timeout -> abandons round 1, starts round 2 (req 1) */
    CHECK(F.req_count == 2);
    /* Late answer from round 1 arrives with ev-one: must be ignored! */
    fake_answer(0, 200, "{\"format\":1,\"events\":[\"ev-one.json\"]}", 37);
    CHECK(F.req_count == 2); /* did NOT trigger ev-one fetch */
    CHECK(feed_events(&evs) == 1 && strcmp(evs[0].id, "ev-two") == 0);

    /* Round 2 answers with ev-one -> succeeds */
    fake_answer(1, 200, "{\"format\":1,\"events\":[\"ev-one.json\"]}", 37);
    CHECK(F.req_count == 3);
    CHECKS(F.reqs[2].url, "https://raw.githubusercontent.com/Dittobyte/modtopia/main/events/ev-one.json");
    /* Duplicate late callback of req 1 while req 2 is in flight: ignored */
    fake_answer(1, 200, idx_empty, strlen(idx_empty));
    CHECK(feed_events(&evs) == 1 && strcmp(evs[0].id, "ev-two") == 0);
    fake_answer(2, 200, k_ev1, strlen(k_ev1));
    CHECK(feed_events(&evs) == 1 && strcmp(evs[0].id, "ev-one") == 0);

    /* Late answer from before a feed_start() reset: ignored */
    feed_tick(400 + 1800);
    CHECK(F.req_count == 4);
    FakeReq saved = F.reqs[3];
    fake_reset(work_data);
    feed_start(&host, mod);
    CHECK(F.req_count == 1);
    saved.done(saved.mod, 200, idx_empty, strlen(idx_empty), saved.user);
    CHECK(feed_events(&evs) == 1 && strcmp(evs[0].id, "ev-one") == 0);

    /* 8. RECOMPIA_EVENTS_DIR: local folder mode every 5s, no net calls, kept set untouched */
    char lp_idx[512], lp_ev2[512], lp_ev1[512];
    snprintf(lp_idx, sizeof lp_idx, "%s/index.json", work_local);
    snprintf(lp_ev1, sizeof lp_ev1, "%s/ev-one.json", work_local);
    snprintf(lp_ev2, sizeof lp_ev2, "%s/ev-two.json", work_local);
    CHECK(write_all_file(lp_idx, idx_two, strlen(idx_two)) == 0);
    CHECK(write_all_file(lp_ev2, k_ev2, strlen(k_ev2)) == 0);
    CHECK(write_all_file(lp_ev1, k_ev1, strlen(k_ev1)) == 0);

    SETENV("RECOMPIA_EVENTS_DIR", work_local);
    fake_reset(work_data);
    feed_start(&host, mod);
    CHECK(F.req_count == 0); /* never hits the net */
    CHECK(feed_events(&evs) == 1);
    CHECKS(evs[0].id, "ev-two");

    /* Modify local index to list both events: not reloaded at +4s, reloaded at +5s */
    feed_tick(50);
    CHECK(write_all_file(lp_idx, idx12, strlen(idx12)) == 0);
    feed_tick(54);
    CHECK(feed_events(&evs) == 1);
    feed_tick(55);
    CHECK(feed_events(&evs) == 2);
    CHECKS(evs[0].id, "ev-one");
    CHECKS(evs[1].id, "ev-two");
    CHECK(F.req_count == 0);

    /* Unset RECOMPIA_EVENTS_DIR and check kept set in data_dir was untouched (still ev-one) */
    SETENV("RECOMPIA_EVENTS_DIR", "");
    fake_reset(work_data);
    feed_start(&no_net, mod);
    CHECK(feed_events(&evs) == 1);
    CHECKS(evs[0].id, "ev-one");

    /* Cleanup temp files */
    remove(cache_path);
    remove(lp_idx);
    remove(lp_ev1);
    remove(lp_ev2);
}

/* ---------------------------------------------------------------- CLI mode for Python cross-check */
static int cli_check(int argc, char **argv) {
    char *buf = NULL;
    size_t n = 0;
    char why[256] = "";
    int r = EV_BAD;
    if (argc == 3 && strcmp(argv[1], "--check-index") == 0) {
        if (read_all_file(argv[2], &buf, &n) != 0) { fprintf(stderr, "cannot read %s\n", argv[2]); return 3; }
        EvIndex idx;
        r = ev_parse_index(buf, n, &idx, why, sizeof why);
    } else if (argc == 4 && strcmp(argv[1], "--check-event") == 0) {
        if (read_all_file(argv[3], &buf, &n) != 0) { fprintf(stderr, "cannot read %s\n", argv[3]); return 3; }
        Event ev;
        r = ev_parse_event(buf, n, argv[2], &ev, why, sizeof why);
    } else {
        fprintf(stderr, "usage: %s [--check-index <file> | --check-event <name> <file>]\n", argv[0]);
        return 3;
    }
    free(buf);
    if (r == EV_OK) { puts("OK"); return 0; }
    if (r == EV_NEWER) { printf("NEWER: %s\n", why); return 2; }
    printf("BAD: %s\n", why);
    return 1;
}

int main(int argc, char **argv) {
    if (argc > 1) return cli_check(argc, argv);
    test_parse_good();
    test_parse_code();
    test_parse_newer();
    test_parse_bad_and_hostile();
    test_parse_truncation_and_fuzz();
    test_feed();
    printf("recompia_events: %d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
