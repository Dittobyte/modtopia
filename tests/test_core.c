/* The Modtopia core's tests. Everything runs in <build>/test-work, made fresh. MIT. */
#include "../core/src/mt_internal.h"
#include "../core/src/mt_loader.h"
#include "../core/src/mt_manifest.h"
#include "../core/src/mt_patch.h"
#include "vectors.h"
#include "png_vectors.h"

#include <locale.h>
#include <math.h>

static int g_fail, g_checks;
#define CHECK(c) do { g_checks++; if (!(c)) { g_fail++; fprintf(stderr, "%s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #c); } } while (0)
#define CHECKS(a, b) do { const char *a_ = (a), *b_ = (b); g_checks++; if (!a_ || !b_ || strcmp(a_, b_)) { g_fail++; fprintf(stderr, "%s:%d: \"%s\" != \"%s\"\n", __FILE__, __LINE__, a_ ? a_ : "(null)", b_ ? b_ : "(null)"); } } while (0)

static char *W;   /* the work folder */
static char *wpath(const char *rel) { return mt_path_join(W, rel); }
static void put(const char *rel, const char *text) {
    char *p = wpath(rel);
    char *slash = strrchr(p, '/'), *bs = strrchr(p, '\\'), *cut = slash > bs ? slash : bs;
    char k = *cut;
    *cut = 0;
    mt_mkdirs(p);
    *cut = k;
    CHECK(!mt_write_file(p, text, strlen(text)));
    free(p);
}

/* a zip of stored entries: name, text pairs */
static void put16(MtBuf *b, uint32_t v) { uint8_t x[2] = {(uint8_t)v, (uint8_t)(v >> 8)}; mt_buf_add(b, x, 2); }
static void put32(MtBuf *b, uint32_t v) { put16(b, v & 0xffff); put16(b, v >> 16); }
static void zip_entry(MtBuf *d, MtBuf *cd, int *n, const char *name, const void *data, size_t len, size_t usize, uint32_t crc, int method) {
    uint32_t off = (uint32_t)d->n, nl = (uint32_t)strlen(name);
    put32(d, 0x04034b50), put16(d, 20), put16(d, 0), put16(d, (uint32_t)method), put16(d, 0), put16(d, 0x21), put32(d, crc), put32(d, (uint32_t)len);
    put32(d, (uint32_t)usize), put16(d, nl), put16(d, 0);
    mt_buf_add(d, name, nl);
    mt_buf_add(d, data, len);
    put32(cd, 0x02014b50), put16(cd, 20), put16(cd, 20), put16(cd, 0), put16(cd, (uint32_t)method), put16(cd, 0), put16(cd, 0x21), put32(cd, crc);
    put32(cd, (uint32_t)len), put32(cd, (uint32_t)usize), put16(cd, nl), put16(cd, 0), put16(cd, 0), put16(cd, 0), put16(cd, 0), put32(cd, 0), put32(cd, off);
    mt_buf_add(cd, name, nl);
    (*n)++;
}
static void zip_write(const char *rel, const char *const *pairs) {
    MtBuf d = {0}, cd = {0};
    int n = 0;
    for (int i = 0; pairs[i]; i += 2) {
        size_t len = strlen(pairs[i + 1]);
        zip_entry(&d, &cd, &n, pairs[i], pairs[i + 1], len, len, mt_crc32(0, pairs[i + 1], len), 0);
    }
    uint32_t at = (uint32_t)d.n;
    mt_buf_add(&d, cd.p ? cd.p : "", cd.n);
    put32(&d, 0x06054b50), put16(&d, 0), put16(&d, 0), put16(&d, (uint32_t)n), put16(&d, (uint32_t)n), put32(&d, (uint32_t)cd.n), put32(&d, at), put16(&d, 0);
    char *p = wpath(rel);
    CHECK(!mt_write_file(p, d.p, d.n));
    free(p), free(d.p), free(cd.p);
}

/* ---------------------------------------------------------------- TOML */
static void test_toml(void) {
    char err[300];
    MtToml *t = mt_toml_parse("# a comment\n"
                              "id = \"x\" # after\n"
                              "n = 0x1F\nneg = -12_000\nf = 1.5e2\nb = true\n"
                              "lit = 'C:\\path'\n"
                              "arr = [1, 2,\n  3, # inside\n]\n"
                              "multi = \"\"\"\nline one\nline \\\n   two\"\"\"\n"
                              "uni = \"caf\\u00e9\"\n"
                              "dotted.key = 5\n"
                              "inline = { a = 1, b = \"two\" }\n"
                              "[table]\nk = 1\n[table.sub]\nq = 'r'\n"
                              "[[list]]\nv = 1\n[[list]]\nv = 2\n"
                              "[[hooks.\"2.0.1\"]]\nname = \"p\"\n",
                              err, sizeof err);
    CHECK(t != NULL);
    if (!t) { fprintf(stderr, "%s\n", err); return; }
    CHECKS(mt_toml_str(t, "id", NULL), "x");
    CHECK(mt_toml_int(t, "n", 0) == 31);
    CHECK(mt_toml_int(t, "neg", 0) == -12000);
    CHECK(mt_toml_num(t, "f", 0) == 150);
    CHECK(mt_toml_bool(t, "b", 0) == 1);
    CHECKS(mt_toml_str(t, "lit", NULL), "C:\\path");
    CHECK(mt_toml_get(t, "arr")->n == 3 && mt_toml_get(t, "arr")->items[2]->i == 3);
    CHECKS(mt_toml_str(t, "multi", NULL), "line one\nline two");
    CHECKS(mt_toml_str(t, "uni", NULL), "caf\xc3\xa9");
    CHECK(mt_toml_int(mt_toml_get(t, "dotted"), "key", 0) == 5);
    CHECKS(mt_toml_str(mt_toml_get(t, "inline"), "b", NULL), "two");
    CHECKS(mt_toml_str(mt_toml_get(mt_toml_get(t, "table"), "sub"), "q", NULL), "r");
    MtToml *l = mt_toml_get(t, "list");
    CHECK(l && l->type == MT_T_ARRAY && l->n == 2 && mt_toml_int(l->items[1], "v", 0) == 2);
    MtToml *h = mt_toml_get(mt_toml_get(t, "hooks"), "2.0.1");
    CHECK(h && h->n == 1 && !strcmp(mt_toml_str(h->items[0], "name", ""), "p"));
    mt_toml_free(t);
    static const char *bad[] = {"a = 1\na = 2\n", "[t]\n[t]\n", "a = \"open\n", "a = 1 b = 2\n", "a = 1979-05-27\n", "a = [1, 2\n", "= 3\n", "a.b = 1\na = 2\n", NULL};
    for (int i = 0; bad[i]; i++) {
        err[0] = 0;
        t = mt_toml_parse(bad[i], err, sizeof err);
        CHECK(!t && !strncmp(err, "line ", 5));
        mt_toml_free(t);
    }
}

static void test_mapping_300(void) {
    char *path = mt_path_join(MT_SOURCE_DIR, "mappings/3.0.0.toml");
    char *text = mt_read_file(path, NULL);
    char err[300] = {0};
    MtToml *t = text ? mt_toml_parse(text, err, sizeof err) : NULL;
    CHECK(t != NULL);
    if (t) {
        CHECKS(mt_toml_str(t, "game", NULL), "3.0.0");
        CHECKS(mt_toml_str(t, "build_id", NULL), "24b7f2793553d9d274609fdd0db4b90f");
        MtToml *max_stack = mt_toml_get(mt_toml_get(t, "functions"), "Item::MaxStack");
        CHECK(max_stack && !strcmp(mt_toml_str(max_stack, "at", ""), "main+0x2d1e0c"));
        MtToml *fields = mt_toml_get(t, "fields");
        CHECK(mt_toml_int(mt_toml_get(fields, "GameMgr.permissions"), "offset", 0) == 0xac);
        CHECK(mt_toml_int(mt_toml_get(fields, "GameMgr.online"), "offset", 0) == 0xb0);
        CHECK(mt_toml_int(mt_toml_get(fields, "Save.weather"), "offset", 0) == 0x1400f1e);
        CHECK(mt_toml_int(mt_toml_get(fields, "Camera.eye"), "offset", 0) == 0x10);
        CHECK(mt_toml_int(mt_toml_get(fields, "Camera.target"), "offset", 0) == 0x20);
        CHECK(mt_toml_int(mt_toml_get(fields, "Camera.up"), "offset", 0) == 0x30);
        CHECK(mt_toml_int(mt_toml_get(fields, "Camera.fov"), "offset", 0) == 0x148);
    }
    mt_toml_free(t);
    free(text);
    free(path);

    char *mods = mt_path_join(W, "mapping-300-mods");
    char *maps = mt_path_join(MT_SOURCE_DIR, "mappings");
    mt_mkdirs(mods);
    MtBackend be = {.size = sizeof be};
    be.game_version = "3.0.0";
    be.game_build_id = "24b7f2793553d9d274609fdd0db4b90f";
    MtOptions o = {mods, NULL, NULL, maps, 1, 0};
    MtLoader *L = mt_loader_new(&o, &be);
    CHECK(!mt_loader_scan(L));
    char module[16] = {0};
    uint64_t offset = 0;
    uint32_t word = 0;
    CHECK(mt_resolve_name(L, "Item::MaxStack", &word, module, &offset));
    CHECKS(module, "main");
    CHECK(offset == 0x2d1e0c && word == 0xd503237f);
    mt_loader_free(L);
    free(mods);
    free(maps);
}

static const MtModInfo *info(MtLoader *L, const char *id);
/* A mod may name a game version by another name its mappings give it (`aliases`), in `game` and in hook sets */
static void test_game_aliases(void) {
    put("alias-mods/listed/mod.toml", "id = \"listed\"\nversion = \"1.0.0\"\ngame = [\"2.0.1a\"]\n");
    put("alias-mods/other/mod.toml", "id = \"other\"\nversion = \"1.0.0\"\ngame = [\"3.0.0\"]\n");
    put("alias-mods/hooked/mod.toml", "id = \"hooked\"\nversion = \"1.0.0\"\ngame = [\"2.0.1a\"]\n"
                                      "[[hooks.\"2.0.1a\"]]\nname = \"h\"\ntarget = \"main+0x10\"\nword = 1\nkind = \"observe\"\n");
    put("alias-mods/both/mod.toml", "id = \"both\"\nversion = \"1.0.0\"\n"
                                    "[[hooks.\"2.0.1a\"]]\nname = \"h\"\ntarget = \"main+0x20\"\nword = 1\nkind = \"observe\"\n"
                                    "[[hooks.\"2.0.1\"]]\nname = \"h\"\ntarget = \"main+0x30\"\nword = 1\nkind = \"observe\"\n");
    char *mods = wpath("alias-mods"), *maps = mt_path_join(MT_SOURCE_DIR, "mappings");
    MtBackend be = {.size = sizeof be};
    be.game_version = "2.0.1";
    MtOptions o = {mods, NULL, NULL, maps, 1, 0};
    MtLoader *L = mt_loader_new(&o, &be);
    CHECK(!mt_loader_scan(L));
    const MtModInfo *i;
    CHECK((i = info(L, "listed")) && i->state == MT_STATE_OK);
    CHECK((i = info(L, "other")) && i->state == MT_STATE_OFF && strstr(i->message, "3.0.0"));
    CHECK((i = info(L, "hooked")) && i->state == MT_STATE_OK && i->hook_points == 1);
    CHECK((i = info(L, "both")) && i->state == MT_STATE_OK);
    CHECK(mt_plan_count(L) == 2);   /* the set under the version itself wins over the one under its other name */
    CHECK(mt_plan_point(L, 0) && mt_plan_point(L, 0)->offset == 0x10);
    CHECK(mt_plan_point(L, 1) && mt_plan_point(L, 1)->offset == 0x30);
    mt_loader_free(L);
    free(mods);
    free(maps);
}

/* A comma-decimal C locale (a Linux launcher's toolkit sets it) must not change how numbers read or write. Skipped when the
   system has none of these locales. */
static void test_numbers_ignore_locale(void) {
    static const char *const names[] = {"de_DE.UTF-8", "pt_BR.UTF-8", "de_DE", "de-DE", "German", NULL};
    const char *was = setlocale(LC_NUMERIC, NULL);
    char *keep = mt_strdup(was ? was : "C");
    int set = 0;
    for (int i = 0; names[i] && !set; i++) set = setlocale(LC_NUMERIC, names[i]) && strcmp(localeconv()->decimal_point, ".");
    if (set) {
        char err[256] = {0};
        MtToml *t = mt_toml_parse("f = 0.25\ng = 1.5e2\n", err, sizeof err);
        CHECK(t && mt_toml_num(t, "f", 0) == 0.25 && mt_toml_num(t, "g", 0) == 150);
        mt_toml_free(t);
        char *end = NULL;
        CHECK(mt_strtod_c("2.5x", &end) == 2.5 && end && *end == 'x');
        char *a = mt_num_c("%.1f", 3.0), *b = mt_num_c("%g", 0.25);
        CHECK(!strcmp(a, "3.0") && !strcmp(b, "0.25"));
        free(a), free(b);
    }
    setlocale(LC_NUMERIC, keep);
    free(keep);
}

/* ---------------------------------------------------------------- versions */
static void test_versions(void) {
    CHECK(mt_version_compare("1.0.0", "1.0.0") == 0);
    CHECK(mt_version_compare("1.0.0-alpha", "1.0.0") < 0);
    CHECK(mt_version_compare("1.0.0-alpha.1", "1.0.0-alpha.beta") < 0);
    CHECK(mt_version_compare("1.0.0-beta.11", "1.0.0-beta.2") > 0);
    CHECK(mt_version_compare("2.0.0", "10.0.0") < 0);
    CHECK(mt_version_satisfies("1.4.2", ">=1.2 <2") == 1);
    CHECK(mt_version_satisfies("2.0.0", ">=1.2 <2") == 0);
    CHECK(mt_version_satisfies("1.4.2", "^1.4.0") == 1);
    CHECK(mt_version_satisfies("1.3.9", "^1.4.0") == 0);
    CHECK(mt_version_satisfies("0.3.9", "^0.3.1") == 1);
    CHECK(mt_version_satisfies("0.4.0", "^0.3.1") == 0);
    CHECK(mt_version_satisfies("1.2.9", "~1.2") == 1);
    CHECK(mt_version_satisfies("1.3.0", "~1.2") == 0);
    CHECK(mt_version_satisfies("1.9.0", "1.x") == 1);
    CHECK(mt_version_satisfies("5.0.0", "*") == 1);
    CHECK(mt_version_satisfies("3.0.0", "<2 || >=3") == 1);
    CHECK(mt_version_satisfies("2.5.0", "<2 || >=3") == 0);
    CHECK(mt_version_satisfies("1.0.0", ">=1.0.0, <1.1.0") == 1);
    CHECK(mt_version_satisfies("2.0.0-rc.1", "^1.0.0") == 0);
    CHECK(mt_version_satisfies("0.1.0", ">=0.1.0 <1.0.0") == 1);
    CHECK(mt_version_satisfies("1.0", ">=1") == -1);
    CHECK(mt_version_satisfies("1.0.0", ">=banana") == -1);
}

/* ---------------------------------------------------------------- checksums, inflate, zip */
static uint8_t *gen_dynamic(void) {
    uint8_t *o = mt_alloc(vec_dynamic_out);
    uint32_t x = 12345;
    for (int i = 0; i < vec_dynamic_out; i++) {
        x = (x * 1103515245u + 12345u) & 0x7fffffffu;
        int r = (int)((x >> 16) % 100);
        o[i] = (uint8_t)(r < 70 ? "etaoinshr"[r % 9] : r < 85 ? ' ' : '0' + r % 10);
    }
    return o;
}
static void test_packages(void) {
    char h[65];
    mt_sha256_hex("abc", 3, h);
    CHECKS(h, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    mt_sha256_hex("", 0, h);
    CHECKS(h, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    char big[1000];
    memset(big, 'a', sizeof big);
    mt_sha256_hex(big, sizeof big, h);
    CHECKS(h, "41edece42d63e8d9bf515a9ba6932e1c20cbc9f5a5d134645adb5db1b9737ea3");
    CHECK(mt_crc32(0, "123456789", 9) == 0xCBF43926u);

    uint8_t out[4096];
    CHECK(!mt_inflate(vec_short, vec_short_n, out, vec_short_out) && !memcmp(out, "Modtopia mods for everyone.", 27));
    CHECK(!mt_inflate(vec_short_stored, vec_short_stored_n, out, vec_short_stored_out) && !memcmp(out, "Modtopia mods for everyone.", 27));
    uint8_t *want = gen_dynamic();
    CHECK(!mt_inflate(vec_dynamic, vec_dynamic_n, out, vec_dynamic_out) && !memcmp(out, want, vec_dynamic_out));
    CHECK(mt_crc32(0, out, vec_dynamic_out) == vec_dynamic_crc);
    CHECK(mt_inflate(vec_dynamic, vec_dynamic_n - 9, out, vec_dynamic_out) != 0);   /* cut short */
    CHECK(mt_inflate(vec_dynamic, vec_dynamic_n, out, vec_dynamic_out - 1) != 0);   /* too long for its size */

    /* a zip with a deflated entry and stored ones */
    MtBuf d = {0}, cd = {0};
    int n = 0;
    zip_entry(&d, &cd, &n, "mod.toml", "id = \"zipped\"\nversion = \"2.0.0\"\n", 32, 32, mt_crc32(0, "id = \"zipped\"\nversion = \"2.0.0\"\n", 32), 0);
    zip_entry(&d, &cd, &n, "assets/data.txt", vec_dynamic, vec_dynamic_n, vec_dynamic_out, vec_dynamic_crc, 8);
    zip_entry(&d, &cd, &n, "../evil.txt", "x", 1, 1, mt_crc32(0, "x", 1), 0);
    uint32_t at = (uint32_t)d.n;
    mt_buf_add(&d, cd.p, cd.n);
    put32(&d, 0x06054b50), put16(&d, 0), put16(&d, 0), put16(&d, (uint32_t)n), put16(&d, (uint32_t)n), put32(&d, (uint32_t)cd.n), put32(&d, at), put16(&d, 0);
    char *zp = wpath("test.zip");
    mt_write_file(zp, d.p, d.n);
    MtZip z;
    char err[300];
    CHECK(!mt_zip_open(&z, zp, err, sizeof err) && z.n == 3);
    size_t len;
    uint8_t *x = mt_zip_read(&z, mt_zip_find(&z, "assets/data.txt"), &len, err, sizeof err);
    CHECK(x && len == vec_dynamic_out && !memcmp(x, want, len));
    free(x);
    char *dir = wpath("unzipped");
    CHECK(mt_zip_extract(&z, "", dir, err, sizeof err) == -1 && strstr(err, "unsafe"));   /* ../evil.txt */
    CHECK(mt_zip_extract(&z, "assets/", dir, err, sizeof err) == 0);
    char *f = mt_path_join(dir, "data.txt");
    CHECK(mt_is_file(f));
    free(f), free(dir);
    mt_zip_close(&z);
    CHECK(mt_zip_safe_name("a/b.txt") == 1 && !mt_zip_safe_name("/etc/x") && !mt_zip_safe_name("C:/x") && !mt_zip_safe_name("a/../b") && !mt_zip_safe_name("a\\..\\b"));
    free(want), free(zp), free(d.p), free(cd.p);
}

/* ---------------------------------------------------------------- manifests */
static void test_manifest(void) {
    MtManifest m;
    char err[400];
    CHECK(!mt_manifest_parse("id = \"good_mod\"\nversion = \"1.2.3\"\nname = \"Good\"\nauthors = [\"A\", \"B\"]\naffects = \"visual\"\ngame = [\"2.0.1\"]\n"
                             "[[dependencies]]\nid = \"lib\"\nversion = \"^1\"\norder = \"before\"\n"
                             "[[settings]]\nkey = \"speed\"\ntype = \"number\"\nmin = 0.5\nmax = 3\ndefault = 1.5\n"
                             "[[settings]]\nkey = \"mode\"\ntype = \"choice\"\nchoices = [\"a\", \"b\"]\ndefault = \"b\"\n"
                             "[[hooks.\"2.0.1\"]]\nname = \"h\"\ntarget = \"main+0x100\"\nword = 0xd503237f\nkind = \"take_over\"\n",
                             &m, err, sizeof err));
    CHECKS(m.authors, "A, B");
    CHECK(!m.gameplay && m.ndeps == 1 && m.deps[0].order == -1 && m.deps[0].required == 1);
    CHECK(m.nsettings == 2 && m.settings[0].def_num == 1.5 && m.settings[1].def_num == 1);
    CHECK(m.nhooks == 1 && m.hooks[0].n == 1 && m.hooks[0].h[0].word == 0xd503237f && m.hooks[0].h[0].kind == MT_HOOK_TAKE_OVER);
    CHECK(m.network.n == 0);
    CHECK(!m.local && !m.default_off && !m.settings[0].info.hidden);
    mt_manifest_free(&m);
    CHECK(!mt_manifest_parse("id = \"loc\"\nversion = \"1.0.0\"\naffects = \"local\"\nenabled = false\n"
                             "[[settings]]\nkey = \"adv\"\ntype = \"bool\"\nhidden = true\n[[settings]]\nkey = \"shown\"\ntype = \"bool\"\n", &m, err, sizeof err));
    CHECK(m.local && !m.gameplay && m.default_off && m.settings[0].info.hidden == 1 && m.settings[1].info.hidden == 0);
    mt_manifest_free(&m);
    CHECK(!mt_manifest_parse("id = \"on_ok\"\nversion = \"1.0.0\"\nenabled = true\n", &m, err, sizeof err) && !m.default_off);
    CHECK(m.scope == MT_SCOPE_ALL && m.gameplay && !m.host_only && m.tags.n == 1 && !strcmp(m.tags.v[0], "gameplay"));
    mt_manifest_free(&m);
    /* scope + multi-tag affects/tags + legacy compat + unknown tag warning (kept, never rejected) */
    CHECK(!mt_manifest_parse("id = \"clock_mod\"\nversion = \"1.0.0\"\naffects = \"gameplay\"\nscope = \"host\"\ntags = [\"time\", \"weather\"]\n", &m, err, sizeof err));
    CHECK(m.scope == MT_SCOPE_HOST && m.host_only && !m.gameplay && !m.local && m.tags.n == 2 && !strcmp(m.tags.v[0], "time") && !strcmp(m.tags.v[1], "weather") && m.unknown_tags.n == 0);
    mt_manifest_free(&m);
    CHECK(!mt_manifest_parse("id = \"snd_mod\"\nversion = \"1.0.0\"\naffects = \"audio\"\n", &m, err, sizeof err));
    CHECK(m.scope == MT_SCOPE_CLIENT && !m.gameplay && !m.host_only && m.tags.n == 1 && !strcmp(m.tags.v[0], "audio"));
    mt_manifest_free(&m);
    CHECK(!mt_manifest_parse("id = \"map_mod\"\nversion = \"1.0.0\"\naffects = [\"map\", \"camera\"]\n", &m, err, sizeof err));
    CHECK(m.scope == MT_SCOPE_ALL && m.gameplay && m.tags.n == 2);
    mt_manifest_free(&m);
    CHECK(!mt_manifest_parse("id = \"fut_mod\"\nversion = \"1.0.0\"\naffects = \"both\"\n", &m, err, sizeof err));
    CHECK(m.scope == MT_SCOPE_ALL && m.gameplay && m.tags.n == 1 && !strcmp(m.tags.v[0], "both") && m.unknown_tags.n == 1 && !strcmp(m.unknown_tags.v[0], "both"));
    mt_manifest_free(&m);
    CHECK(mt_tag_count() >= 19 && mt_tag_known("time") && mt_tag_known("audio") && !mt_tag_known("both") && mt_tag_name(0) != NULL);
    {   /* the network's addresses: https to a named host only; http for localhost alone; no user@host tricks */
        MtStrs hosts = {0};
        mt_strs_add(&hosts, "stats.example.org"), mt_strs_add(&hosts, "localhost");
        CHECK(mt_net_url_allowed(&hosts, "https://stats.example.org/api/x?y=1") && mt_net_url_allowed(&hosts, "https://STATS.example.org:8443"));
        CHECK(!mt_net_url_allowed(&hosts, "http://stats.example.org/") && !mt_net_url_allowed(&hosts, "https://stats.example.org.evil.test/"));
        CHECK(!mt_net_url_allowed(&hosts, "https://evil.test/stats.example.org") && !mt_net_url_allowed(&hosts, "https://stats.example.org@evil.test/"));
        CHECK(!mt_net_url_allowed(&hosts, "ftp://stats.example.org/") && !mt_net_url_allowed(&hosts, "https:///x"));
        CHECK(mt_net_url_allowed(&hosts, "http://localhost:8787/api") && !mt_net_url_allowed(&hosts, "http://127.0.0.1:8787/"));
        CHECK(mt_net_host_valid("a-b.example.org") && !mt_net_host_valid("") && !mt_net_host_valid("a b") && !mt_net_host_valid("a:80") && !mt_net_host_valid(".a"));
        mt_strs_free(&hosts);
    }
    static const char *bad[][2] = {
        {"version = \"1.0.0\"\n", "no id"},
        {"id = \"Bad\"\nversion = \"1.0.0\"\n", "lowercase"},
        {"id = \"ok\"\nversion = \"1.0\"\n", "semantic version"},
        {"id = \"ok\"\nversion = \"1.0.0\"\nscope = \"team\"\n", "scope must be"},
        {"id = \"ok\"\nversion = \"1.0.0\"\nscope = 123\n", "scope must be"},
        {"id = \"ok\"\nversion = \"1.0.0\"\naffects = 123\n", "'affects' must be"},
        {"id = \"ok\"\nversion = \"1.0.0\"\ntags = [\"\"]\n", "empty tag"},
        {"id = \"ok\"\nversion = \"1.0.0\"\nenabled = \"no\"\n", "enabled"},
        {"id = \"ok\"\nversion = \"1.0.0\"\n[[hooks.\"2.0.1\"]]\nname = \"h\"\ntarget = \"main+0x10\"\nkind = \"observe\"\n", "instruction word"},
        {"id = \"ok\"\nversion = \"1.0.0\"\n[[hooks.\"2.0.1\"]]\nname = \"h\"\ntarget = \"F\"\nkind = \"maybe\"\n", "kind must be"},
        {"id = \"ok\"\nversion = \"1.0.0\"\n[[hooks.\"2.0.1\"]]\nname = \"h\"\ntarget = \"F\"\noffset = 8\nword = 1\nkind = \"replace\"\n", "entry"},
        {"id = \"ok\"\nversion = \"1.0.0\"\n[[settings]]\nkey = \"s\"\ntype = \"number\"\nmin = 1\nmax = 2\ndefault = 5\n", "outside"},
        {"id = \"ok\"\nversion = \"1.0.0\"\n[[settings]]\nkey = \"s\"\ntype = \"choice\"\nchoices = [\"a\"]\ndefault = \"z\"\n", "one of its choices"},
        {"id = \"ok\"\nversion = \"1.0.0\"\n[[dependencies]]\nid = \"ok\"\n", "itself"},
        {"id = \"ok\"\nversion = \"1.0.0\"\ndata = \"../x\"\n", "inside the package"},
        {"id = \"ok\"\nversion = \"1.0.0\"\nnetwork = [\"https://stats.example.org\"]\n", "names hosts only"},
        {"id = \"ok\"\nversion = \"1.0.0\"\nnetwork = [\"stats.example.org/api\"]\n", "names hosts only"},
        {"id = \"ok\"\nversion = \"1.0.0\"\nconflicts = [\"Date Time\"]\n", "'conflicts' names mod ids"},
        {"id = \"ok\"\nversion = \"1.0.0\"\nconflicts = [\"ok\"]\n", "conflicts with itself"},
        {"id = \"ok\"\nversion = \"1.0.0\"\nconflicts = 3\n", "'conflicts' must be"},
        {"id = \"ok\"\nversion = \"1.0.0\"\nconflicts = [\"lib\"]\n[[dependencies]]\nid = \"lib\"\n", "both needs and conflicts"},
        {NULL, NULL}};
    for (int i = 0; bad[i][0]; i++) {
        err[0] = 0;
        int rc = mt_manifest_parse(bad[i][0], &m, err, sizeof err);
        CHECK(rc == -1 && strstr(err, bad[i][1]));
        if (rc != -1 || !strstr(err, bad[i][1])) fprintf(stderr, "  case %d: %s\n", i, err);
    }
}

/* ---------------------------------------------------------------- enabled = false and affects = "local" */
static const MtModInfo *info(MtLoader *L, const char *id);
static void gp_count(void *user, const char *id_at_version) { (*(int *)user)++; (void)id_at_version; }
static void gp_find(void *user, const char *id_at_version) { if (!strcmp(id_at_version, "loc_mod@1.0.0")) (*(int *)user)++; }

static void test_default_off(void) {
    put("dflt/mods/loc_mod/mod.toml", "id = \"loc_mod\"\nversion = \"1.0.0\"\naffects = \"local\"\nenabled = false\n");
    put("dflt/mods/host_mod/mod.toml", "id = \"host_mod\"\nversion = \"1.0.0\"\naffects = \"gameplay\"\nscope = \"host\"\ntags = [\"time\"]\n");
    put("dflt/mods/plain_mod/mod.toml", "id = \"plain_mod\"\nversion = \"1.0.0\"\n");
    put("dflt/mods/modtopia.toml", "order = [\"plain_mod\", \"host_mod\"]\ndisabled = []\n");
    char *mods = wpath("dflt/mods"), *list = wpath("dflt/mods/modtopia.toml");
    MtOptions o = {mods, NULL, NULL, NULL, 1, 0};
    MtLoader *L = mt_loader_new(&o, NULL);
    CHECK(!mt_loader_scan(L));
    const MtModInfo *i;
    CHECK((i = info(L, "loc_mod")) && i->state == MT_STATE_OFF && !i->enabled && strstr(i->message, "off until you switch it on"));
    CHECK(i && (i->flags & MT_MOD_LOCAL) && !(i->flags & MT_MOD_GAMEPLAY) && i->scope == MT_SCOPE_CLIENT);
    CHECK((i = info(L, "host_mod")) && i->state == MT_STATE_OK && i->enabled && (i->flags & MT_MOD_HOST_ONLY) && !(i->flags & MT_MOD_GAMEPLAY) && i->scope == MT_SCOPE_HOST);
    CHECKS(i->tags, "time");
    CHECK((i = info(L, "plain_mod")) && i->state == MT_STATE_OK && i->enabled && (i->flags & MT_MOD_GAMEPLAY) && !(i->flags & MT_MOD_LOCAL) && i->scope == MT_SCOPE_ALL);
    int nh = 0;
    CHECK(mt_loader_host_mods(L, gp_count, &nh) == 1 && nh == 1);
    CHECK(mt_loader_gameplay_mods(L, NULL, NULL) == 1);
    CHECK(!mt_loader_set_enabled(L, "plain_mod", 1));
    char *text = mt_read_file(list, NULL);
    CHECK(text && !strstr(text, "loc_mod"));   /* a mod that starts off joins the order only when the player switches it on */
    free(text);
    /* switched on: saved, and kept by a new loader; local, so not in the Link Play list */
    CHECK(!mt_loader_set_enabled(L, "loc_mod", 1));
    text = mt_read_file(list, NULL);
    CHECK(text && strstr(text, "disabled = []") && strstr(text, "\"loc_mod\"]"));
    free(text);
    mt_loader_free(L);
    L = mt_loader_new(&o, NULL);
    mt_loader_scan(L);
    CHECK((i = info(L, "loc_mod")) && i->state == MT_STATE_OK && i->enabled && (i->flags & MT_MOD_LOCAL));
    int n = 0, found = 0;
    CHECK(mt_loader_gameplay_mods(L, gp_count, &n) == 1 && n == 1);   /* plain_mod only */
    CHECK(mt_loader_gameplay_mods(L, gp_find, &found) == 1 && found == 0);
    /* switched off again: saved as a switch-off */
    CHECK(!mt_loader_set_enabled(L, "loc_mod", 0));
    text = mt_read_file(list, NULL);
    CHECK(text && strstr(text, "disabled = [\"loc_mod\"]"));
    free(text);
    mt_loader_free(L);
    L = mt_loader_new(&o, NULL);
    mt_loader_scan(L);
    CHECK((i = info(L, "loc_mod")) && i->state == MT_STATE_OFF && !i->enabled && strstr(i->message, "switched off"));
    /* and on once more after that */
    CHECK(!mt_loader_set_enabled(L, "loc_mod", 1));
    mt_loader_free(L);
    L = mt_loader_new(&o, NULL);
    mt_loader_scan(L);
    CHECK((i = info(L, "loc_mod")) && i->state == MT_STATE_OK && i->enabled);
    CHECK(mt_loader_set_affects(L, "loc_mod", "local") == MT_ERR_UNKNOWN);   /* the player's override stays gameplay or visual */
    mt_loader_free(L);
    /* a mod the player already has (its first scan saved the order): an update that adds enabled = false leaves it on */
    put("dflt/mods/new_mod/mod.toml", "id = \"new_mod\"\nversion = \"1.0.0\"\n");
    L = mt_loader_new(&o, NULL);
    mt_loader_scan(L);
    mt_loader_free(L);
    put("dflt/mods/new_mod/mod.toml", "id = \"new_mod\"\nversion = \"1.1.0\"\nenabled = false\n");
    L = mt_loader_new(&o, NULL);
    mt_loader_scan(L);
    CHECK((i = info(L, "new_mod")) && i->state == MT_STATE_OK && i->enabled);
    mt_loader_free(L);
    free(mods), free(list);
}

/* ---------------------------------------------------------------- conflicts (#191): read both ways, refused at the switch, settled at the scan */
static int find(MtLoader *L, const char *id);
static void test_conflicts(void) {
    MtManifest m;
    char err[400];
    CHECK(!mt_manifest_parse("id = \"coop_clock\"\nversion = \"1.0.0\"\nconflicts = [\"date_time\", \"date_time\", \"other\"]\n"
                             "[[dependencies]]\nid = \"date_time\"\nrequired = false\n", &m, err, sizeof err));
    CHECK(m.conflicts.n == 2 && !strcmp(m.conflicts.v[0], "date_time") && !strcmp(m.conflicts.v[1], "other"));   /* deduplicated; an optional dependency may conflict */
    mt_manifest_free(&m);

    put("conf/mods/date_time/mod.toml", "id = \"date_time\"\nversion = \"1.0.0\"\nname = \"Date and Time\"\n");
    put("conf/mods/coop_clock/mod.toml", "id = \"coop_clock\"\nversion = \"1.0.0\"\nname = \"Co-op Clock\"\nscope = \"host\"\nconflicts = [\"date_time\"]\n");
    put("conf/mods/needs_clock/mod.toml", "id = \"needs_clock\"\nversion = \"1.0.0\"\n[[dependencies]]\nid = \"coop_clock\"\n");
    put("conf/mods/plain/mod.toml", "id = \"plain\"\nversion = \"1.0.0\"\n");
    /* both on (written by hand): the earlier in the player's order runs, the other is off and blocked, its dependent with it */
    put("conf/mods/modtopia.toml", "order = [\"date_time\", \"coop_clock\", \"needs_clock\", \"plain\"]\ndisabled = []\n");
    char *mods = wpath("conf/mods"), *list = wpath("conf/mods/modtopia.toml");
    MtOptions o = {mods, NULL, NULL, NULL, 1, 0};
    MtLoader *L = mt_loader_new(&o, NULL);
    CHECK(!mt_loader_scan(L));
    const MtModInfo *i;
    CHECK((i = info(L, "date_time")) && i->state == MT_STATE_OK && i->enabled && !(i->flags & MT_MOD_BLOCKED) && !i->conflicts[0]);
    CHECK((i = info(L, "coop_clock")) && i->state == MT_STATE_OFF && !i->enabled && (i->flags & MT_MOD_BLOCKED));
    CHECK(i && strstr(i->message, "incompatible with Date and Time"));
    CHECKS(i->conflicts, "date_time");
    CHECK((i = info(L, "needs_clock")) && i->state == MT_STATE_ERROR);
    CHECK((i = info(L, "plain")) && i->state == MT_STATE_OK && !(i->flags & MT_MOD_BLOCKED));
    CHECK(mt_loader_conflicts(L, "date_time", "coop_clock") == 1 && mt_loader_conflicts(L, "coop_clock", "date_time") == 1);   /* both ways */
    CHECK(mt_loader_conflicts(L, "plain", "date_time") == 0 && mt_loader_conflicts(L, "nope", "date_time") == 0);
    CHECK(mt_loader_blocker(L, "coop_clock") == find(L, "date_time") && mt_loader_blocker(L, "plain") < 0);
    /* the backstop wrote nothing */
    char *text = mt_read_file(list, NULL);
    CHECK(text && strstr(text, "disabled = []"));
    free(text);
    mt_loader_free(L);

    /* date_time switched on, coop_clock off: the switch-on is refused, nothing written; enable_instead swaps the pair */
    put("conf/mods/modtopia.toml", "order = [\"date_time\", \"coop_clock\", \"needs_clock\", \"plain\"]\ndisabled = [\"coop_clock\"]\n");
    L = mt_loader_new(&o, NULL);
    CHECK(!mt_loader_scan(L));
    CHECK((i = info(L, "coop_clock")) && i->state == MT_STATE_OFF && (i->flags & MT_MOD_BLOCKED) && strstr(i->message, "incompatible with Date and Time"));
    CHECK(mt_loader_set_enabled(L, "coop_clock", 1) == MT_ERR_STATE && !info(L, "coop_clock")->enabled);
    text = mt_read_file(list, NULL);
    CHECK(text && strstr(text, "disabled = [\"coop_clock\"]"));
    free(text);
    CHECK(mt_loader_enable_instead(L, "nope") == MT_ERR_UNKNOWN);
    CHECK(!mt_loader_enable_instead(L, "coop_clock"));
    CHECK((i = info(L, "coop_clock")) && i->enabled && !(i->flags & MT_MOD_BLOCKED));
    CHECK((i = info(L, "date_time")) && !i->enabled && (i->flags & MT_MOD_BLOCKED) && strstr(i->message, "incompatible with Co-op Clock"));
    text = mt_read_file(list, NULL);
    CHECK(text && strstr(text, "disabled = [\"date_time\"]"));
    free(text);
    mt_loader_free(L);
    L = mt_loader_new(&o, NULL);
    CHECK(!mt_loader_scan(L));
    CHECK((i = info(L, "coop_clock")) && i->state == MT_STATE_OK && i->enabled);
    CHECK((i = info(L, "needs_clock")) && i->state == MT_STATE_OK);
    CHECK((i = info(L, "date_time")) && i->state == MT_STATE_OFF && (i->flags & MT_MOD_BLOCKED));
    /* switching the blocker off frees the other: it can be switched on again */
    CHECK(!mt_loader_set_enabled(L, "coop_clock", 0));
    CHECK((i = info(L, "date_time")) && !(i->flags & MT_MOD_BLOCKED) && strstr(i->message, "switched off"));
    CHECK(!mt_loader_set_enabled(L, "date_time", 1));
    mt_loader_free(L);
    free(mods), free(list);
}

/* ---------------------------------------------------------------- the loader without a game (what a launcher's plan sees) */
static int find(MtLoader *L, const char *id) { return mt_loader_find(L, id); }
static const MtModInfo *info(MtLoader *L, const char *id) { int i = find(L, id); return i < 0 ? NULL : mt_loader_info(L, i); }

static void test_resolve(void) {
    put("mods/base/mod.toml", "id = \"base\"\nversion = \"1.5.0\"\naffects = \"visual\"\n");
    put("mods/base/assets/ui/a.txt", "base");
    put("mods/needs_base/mod.toml", "id = \"needs_base\"\nversion = \"1.0.0\"\n[[dependencies]]\nid = \"base\"\nversion = \"^1.2\"\n");
    put("mods/needs_base/assets/ui/a.txt", "needs_base");
    put("mods/before_base/mod.toml", "id = \"before_base\"\nversion = \"1.0.0\"\naffects = \"visual\"\n[[dependencies]]\nid = \"base\"\norder = \"before\"\n");
    put("mods/wants_new/mod.toml", "id = \"wants_new\"\nversion = \"1.0.0\"\n[[dependencies]]\nid = \"base\"\nversion = \">=2\"\n");
    put("mods/needs_missing/mod.toml", "id = \"needs_missing\"\nversion = \"1.0.0\"\n[[dependencies]]\nid = \"ghost\"\n");
    put("mods/optional/mod.toml", "id = \"optional\"\nversion = \"1.0.0\"\naffects = \"visual\"\n[[dependencies]]\nid = \"ghost\"\nrequired = false\n");
    put("mods/chain/mod.toml", "id = \"chain\"\nversion = \"1.0.0\"\n[[dependencies]]\nid = \"wants_new\"\n");
    put("mods/loop_a/mod.toml", "id = \"loop_a\"\nversion = \"1.0.0\"\n[[dependencies]]\nid = \"loop_b\"\n");
    put("mods/loop_b/mod.toml", "id = \"loop_b\"\nversion = \"1.0.0\"\n[[dependencies]]\nid = \"loop_a\"\n");
    put("mods/old_game/mod.toml", "id = \"old_game\"\nversion = \"1.0.0\"\ngame = [\"1.0.5\"]\n");
    put("mods/no_hooks_here/mod.toml", "id = \"no_hooks_here\"\nversion = \"1.0.0\"\n[[hooks.\"1.0.5\"]]\nname = \"h\"\ntarget = \"main+0x10\"\nword = 1\nkind = \"observe\"\n");
    put("mods/hooks_a/mod.toml", "id = \"hooks_a\"\nversion = \"1.0.0\"\n"
                                 "[[hooks.\"2.0.1\"]]\nname = \"r\"\ntarget = \"main+0x1000\"\nword = 0xd503237f\nkind = \"replace\"\n"
                                 "[[hooks.\"2.0.1\"]]\nname = \"o\"\ntarget = \"main+0x2000\"\nword = 0x11111111\nkind = \"observe\"\n"
                                 "[[hooks.\"2.0.1\"]]\nname = \"m\"\ntarget = \"Camera::BuildProjection\"\nkind = \"observe\"\n");
    put("mods/hooks_b/mod.toml", "id = \"hooks_b\"\nversion = \"1.0.0\"\n"
                                 "[[hooks.\"2.0.1\"]]\nname = \"t\"\ntarget = \"main+0x2000\"\nword = 0x11111111\nkind = \"take_over\"\n");
    put("mods/hooks_c/mod.toml", "id = \"hooks_c\"\nversion = \"1.0.0\"\n"
                                 "[[hooks.\"2.0.1\"]]\nname = \"r2\"\ntarget = \"main+0x1000\"\nword = 0xd503237f\nkind = \"replace\"\n");
    put("mods/hooks_d/mod.toml", "id = \"hooks_d\"\nversion = \"1.0.0\"\n"
                                 "[[hooks.\"2.0.1\"]]\nname = \"w\"\ntarget = \"main+0x2000\"\nword = 0x22222222\nkind = \"observe\"\n");
    put("mods/unmapped/mod.toml", "id = \"unmapped\"\nversion = \"1.0.0\"\n[[hooks.\"2.0.1\"]]\nname = \"x\"\ntarget = \"Nobody::Knows\"\nkind = \"observe\"\n");
    put("mods/broken/mod.toml", "id = \"broken\"\nversion = 1\n");
    put("mods/switched_off/mod.toml", "id = \"switched_off\"\nversion = \"1.0.0\"\n");
    put("mods/no_code_here/mod.toml", "id = \"no_code_here\"\nversion = \"1.0.0\"\n");
    put("mods/no_code_here/bin/some-other-os/mod.bin", "x");
    put("mods/dup_one/mod.toml", "id = \"dup\"\nversion = \"1.0.0\"\n");
    put("mods/dup_two/mod.toml", "id = \"dup\"\nversion = \"1.1.0\"\n");
    /* LayeredFS: plain, romfs/, a named folder with romfs/ and exefs/, and a zip in the emulator layout */
    put("mods/Plain Data/ui/a.txt", "plain");
    put("mods/Romfs Style/romfs/ui/b.txt", "romfs");
    put("mods/Looks Only/romfs/movie_asset/a.webm", "movie");
    put("mods/Looks Only/romfs/ui/icon.PNG", "picture");
    put("mods/Named/My Translation/romfs/ui/c.txt", "named");
    put("mods/Named/My Translation/exefs/patch.ips", "x");
    {
        static const char *pairs[] = {"Zipped Mod/romfs/ui/d.txt", "zipped", "Zipped Mod/romfs/ui/a.txt", "zip wins?", NULL};
        zip_write("mods/Zipped Translation.zip", pairs);
    }
    {
        static const char *pairs[] = {"pack_mod/mod.toml", "id = \"pack_mod\"\nversion = \"3.0.0\"\naffects = \"visual\"\n", "pack_mod/assets/ui/e.txt", "pack", NULL};
        zip_write("mods/pack_mod-3.0.0.pkmod", pairs);
    }
    put("mods/modtopia.toml", "order = [\"pack_mod\", \"needs_base\", \"base\"]\ndisabled = [\"switched_off\"]\n");
    put("mappings/2.0.1.toml", "game = \"2.0.1\"\n[functions]\n\"Camera::BuildProjection\" = { at = \"main+0x1f12114\", word = 0xd503237f }\n");

    char *mods = wpath("mods"), *maps = wpath("mappings");
    MtBackend be = {.size = sizeof be};
    be.game_version = "2.0.1";
    be.platform = "testos-x64";
    MtOptions o = {mods, NULL, NULL, maps, 1, 0};
    MtLoader *L = mt_loader_new(&o, &be);
    CHECK(!mt_loader_scan(L));
    const MtModInfo *i;
    CHECK((i = info(L, "base")) && i->state == MT_STATE_OK);
    CHECK((i = info(L, "needs_base")) && i->state == MT_STATE_OK && i->load_index > info(L, "base")->load_index);
    CHECK((i = info(L, "before_base")) && i->state == MT_STATE_OK && i->load_index < info(L, "base")->load_index);
    CHECK((i = info(L, "wants_new")) && i->state == MT_STATE_ERROR && strstr(i->message, ">=2"));
    CHECK((i = info(L, "chain")) && i->state == MT_STATE_ERROR && strstr(i->message, "not working"));
    CHECK((i = info(L, "needs_missing")) && i->state == MT_STATE_ERROR && strstr(i->message, "not in the mods folder"));
    CHECK((i = info(L, "optional")) && i->state == MT_STATE_OK);
    CHECK((i = info(L, "loop_a")) && i->state == MT_STATE_ERROR && strstr(i->message, "loop"));
    CHECK((i = info(L, "old_game")) && i->state == MT_STATE_OFF && strstr(i->message, "1.0.5"));
    CHECK((i = info(L, "no_hooks_here")) && i->state == MT_STATE_OFF && strstr(i->message, "no hook points for game version 2.0.1"));
    CHECK((i = info(L, "hooks_a")) && i->state == MT_STATE_OK && i->hook_points == 3);
    CHECK((i = info(L, "hooks_b")) && i->state == MT_STATE_OK);
    CHECK((i = info(L, "hooks_c")) && i->state == MT_STATE_ERROR && strstr(i->message, "replaces main+0x1000"));
    CHECK((i = info(L, "hooks_d")) && i->state == MT_STATE_ERROR && strstr(i->message, "another instruction"));
    CHECK((i = info(L, "unmapped")) && i->state == MT_STATE_OFF && strstr(i->message, "Nobody::Knows"));
    CHECK((i = info(L, "broken")) && i->state == MT_STATE_ERROR);
    CHECK((i = info(L, "switched_off")) && i->state == MT_STATE_OFF && !i->enabled);
    CHECK((i = info(L, "no_code_here")) && i->state == MT_STATE_OFF && strstr(i->message, "no code for testos-x64"));
    int dups = 0, ok_dups = 0;
    for (int k = 0; k < mt_loader_count(L); k++)
        if (!strcmp(mt_loader_info(L, k)->id, "dup")) dups++, ok_dups += mt_loader_info(L, k)->state == MT_STATE_OK && !strcmp(mt_loader_info(L, k)->version, "1.1.0");
    CHECK(dups == 2 && ok_dups == 1);
    /* a LayeredFS mod counts as gameplay unless every file is a visual-only kind; the loader's guess is marked */
    CHECK((i = info(L, "fs-plain-data")) && i->state == MT_STATE_OK && (i->flags & MT_MOD_LAYEREDFS) && (i->flags & MT_MOD_GAMEPLAY) &&
          (i->flags & MT_MOD_KIND_GUESSED));
    CHECK((i = info(L, "fs-looks-only")) && i->state == MT_STATE_OK && !(i->flags & MT_MOD_GAMEPLAY) && (i->flags & MT_MOD_KIND_GUESSED));
    CHECK((i = info(L, "fs-romfs-style")) && i->state == MT_STATE_OK);
    CHECK((i = info(L, "fs-named")) && i->state == MT_STATE_OK && strstr(i->message, "exefs"));
    CHECK((i = info(L, "fs-zipped-translation")) && i->state == MT_STATE_OK && strlen(i->sha256) == 64);
    CHECK((i = info(L, "pack_mod")) && i->state == MT_STATE_OK && i->load_index == 0);   /* first in the player's order, no constraints */
    /* the overlay: last loaded first; each root is where that mod's files are */
    int nov = mt_loader_overlay_count(L), seen_named = 0, seen_zip = 0, seen_romfs = 0;
    for (int k = 0; k < nov; k++) {
        const char *r = mt_loader_overlay_root(L, k);
        seen_named += mt_ends_with(r, "My Translation/romfs") || mt_ends_with(r, "My Translation\\romfs");
        seen_romfs += mt_ends_with(r, "Romfs Style/romfs") || mt_ends_with(r, "Romfs Style\\romfs");
        if (strstr(r, "fs-zipped-translation")) {
            char *f = mt_path_join(r, "ui/d.txt");
            seen_zip += mt_is_file(f);
            free(f);
        }
    }
    CHECK(seen_named == 1 && seen_zip == 1 && seen_romfs == 1);
    const char *first = mt_loader_overlay_root(L, nov - 1);   /* the first mod loaded is last in the overlay */
    CHECK(first && strstr(first, "pack_mod"));
    /* the plan: hooks_a's three points merged with hooks_b's take-over; the mapped name resolved */
    CHECK(mt_plan_count(L) == 3);
    const MtPlanPoint *p0 = mt_plan_point(L, 0), *p1 = mt_plan_point(L, 1), *p2 = mt_plan_point(L, 2);
    CHECK(p0 && p0->offset == 0x1000 && p0->kind == MT_HOOK_REPLACE);
    CHECK(p1 && p1->offset == 0x2000 && p1->kind == MT_HOOK_TAKE_OVER && p1->word == 0x11111111);
    CHECK(p2 && p2->offset == 0x1f12114 && p2->word == 0xd503237f && !strcmp(p2->module, "main"));
    char hash[65];
    snprintf(hash, sizeof hash, "%s", mt_plan_hash(L));
    CHECK(strlen(hash) == 64);
    char *hooks = wpath("hooks.tsv");
    CHECK(!mt_plan_write(L, hooks));
    char *text = mt_read_file(hooks, NULL);
    CHECK(text && strstr(text, "# modtopia hooks 1") && strstr(text, "main\t0x2000\ttake_over\t0x11111111"));
    free(text);
    /* Link Play: the gameplay mods, id@version */
    MtBuf gp = {0};
    struct cb { MtBuf *b; } cbd = {&gp};
    (void)cbd;
    int ngp = 0;
    for (int k = 0; k < mt_loader_count(L); k++) {
        const MtModInfo *x = mt_loader_info(L, k);
        if (x->state == MT_STATE_OK && (x->flags & MT_MOD_GAMEPLAY)) ngp++;
    }
    CHECK(mt_loader_gameplay_mods(L, NULL, NULL) == ngp && ngp >= 3);
    /* the player's word: plain data counts as visual/host/all, and that is saved in mods/modtopia.toml */
    CHECK(!mt_loader_set_affects(L, "fs-plain-data", "host"));
    CHECK((i = info(L, "fs-plain-data")) && (i->flags & MT_MOD_HOST_ONLY) && !(i->flags & MT_MOD_GAMEPLAY) && i->scope == MT_SCOPE_HOST && !(i->flags & MT_MOD_KIND_GUESSED));
    CHECK(!mt_loader_set_affects(L, "fs-plain-data", "visual"));
    CHECK((i = info(L, "fs-plain-data")) && !(i->flags & MT_MOD_GAMEPLAY) && !(i->flags & MT_MOD_HOST_ONLY) && i->scope == MT_SCOPE_CLIENT && !(i->flags & MT_MOD_KIND_GUESSED));
    CHECK(mt_loader_set_affects(L, "fs-plain-data", "sometimes") == MT_ERR_UNKNOWN);
    free(gp.p);
    /* switches: off, then on again, saved in mods/modtopia.toml */
    CHECK(!mt_loader_set_enabled(L, "base", 0));
    char *list = wpath("mods/modtopia.toml");
    text = mt_read_file(list, NULL);
    CHECK(text && strstr(text, "\"base\"") && strstr(text, "disabled = [\"switched_off\", \"base\"]") && strstr(text, "\"fs-plain-data\" = \"visual\""));
    free(text);
    mt_loader_free(L);
    /* the same scan again gives the same hash; with base off, needs_base fails */
    L = mt_loader_new(&o, &be);
    mt_loader_scan(L);
    CHECK((i = info(L, "needs_base")) && i->state == MT_STATE_ERROR && strstr(i->message, "switched off"));
    CHECK((i = info(L, "fs-plain-data")) && !(i->flags & MT_MOD_GAMEPLAY) && !(i->flags & MT_MOD_KIND_GUESSED));   /* the word was kept */
    CHECK(!mt_loader_set_affects(L, "fs-plain-data", NULL));
    CHECK((i = info(L, "fs-plain-data")) && (i->flags & MT_MOD_GAMEPLAY) && (i->flags & MT_MOD_KIND_GUESSED));   /* the guess again */
    CHECK(!strcmp(mt_plan_hash(L), hash));
    CHECK(!mt_loader_set_enabled(L, "base", 1));
    CHECK(!mt_loader_move(L, "base", -1));
    mt_loader_free(L);
    L = mt_loader_new(&o, &be);
    mt_loader_scan(L);
    CHECK((i = info(L, "needs_base")) && i->state == MT_STATE_OK && info(L, "base")->load_index < i->load_index);
    mt_loader_free(L);
    free(list), free(hooks), free(mods), free(maps);
}

static void test_config(void) {
    put("cfg/mods/conf/mod.toml", "id = \"conf\"\nversion = \"1.0.0\"\n"
                                  "[[settings]]\nkey = \"on\"\ntype = \"bool\"\ndefault = true\n"
                                  "[[settings]]\nkey = \"speed\"\ntype = \"number\"\nmin = 0\nmax = 10\nstep = 0.5\ndefault = 2\n"
                                  "[[settings]]\nkey = \"mode\"\ntype = \"choice\"\nchoices = [\"slow\", \"fast\"]\ndefault = \"slow\"\n"
                                  "[[settings]]\nkey = \"who\"\ntype = \"text\"\ndefault = \"me\"\n"
                                  "[[settings]]\nkey = \"adv\"\ntype = \"number\"\nmin = 0\nmax = 5\ndefault = 1\nhidden = true\n");
    put("cfg/config/conf.toml", "speed = 99\nmode = \"fast\"\nwho = 5\nadv = 9\n");
    char *mods = wpath("cfg/mods");
    MtOptions o = {mods, NULL, NULL, NULL, 1, 0};
    MtLoader *L = mt_loader_new(&o, NULL);
    mt_loader_scan(L);
    int m = mt_loader_find(L, "conf");
    CHECK(m >= 0 && mt_setting_count(L, m) == 5);
    CHECK(mt_setting_get_number(L, m, 0) == 1);
    CHECK(mt_setting_info(L, m, 4)->hidden == 1 && mt_setting_info(L, m, 1)->hidden == 0);   /* a menu leaves it out; it is read and clamped as any */
    CHECK(mt_setting_get_number(L, m, 4) == 5);
    CHECK(mt_setting_get_number(L, m, 1) == 10);   /* clamped */
    char v[64];
    mt_setting_get_text(L, m, 2, v, sizeof v);
    CHECKS(v, "fast");
    mt_setting_get_text(L, m, 3, v, sizeof v);
    CHECKS(v, "me");   /* a number is no text: the default stays */
    CHECK(!mt_setting_set_number(L, m, 1, 3.3));
    CHECK(fabs(mt_setting_get_number(L, m, 1) - 3.5) < 1e-9);   /* to the step */
    CHECK(!mt_setting_set_text(L, m, 2, "slow") && mt_setting_get_number(L, m, 2) == 0);
    CHECK(mt_setting_set_text(L, m, 2, "warp") == MT_ERR_UNKNOWN);
    CHECK(!mt_setting_set_text(L, m, 3, "you \"quoted\""));
    mt_loader_free(L);
    L = mt_loader_new(&o, NULL);
    mt_loader_scan(L);
    m = mt_loader_find(L, "conf");
    CHECK(fabs(mt_setting_get_number(L, m, 1) - 3.5) < 1e-9);
    mt_setting_get_text(L, m, 3, v, sizeof v);
    CHECKS(v, "you \"quoted\"");
    mt_loader_free(L);
    free(mods);
}

/* ---------------------------------------------------------------- running a code mod against a stand-in host */
typedef struct { uint64_t x[33]; uint8_t v[32][16]; } Regs;
static uint8_t g_main[0x400];   /* "main" at 0x7100000000 */
static int g_hook_calls_original;
static uint64_t g_bypass;
static MtLoader *g_run;
static int t_mem_read(void *u, uint64_t a, void *out, size_t n) {
    if (a < 0x7100000000ull || a + n > 0x7100000000ull + sizeof g_main) return MT_ERR_FAULT;
    memcpy(out, g_main + (a - 0x7100000000ull), n);
    return MT_OK;
}
static int t_mem_write(void *u, uint64_t a, const void *in, size_t n) {
    if (a < 0x7100000000ull || a + n > 0x7100000000ull + sizeof g_main) return MT_ERR_FAULT;
    memcpy(g_main + (a - 0x7100000000ull), in, n);
    return MT_OK;
}
static uint64_t t_base(void *u, const char *m) { return !strcmp(m, "main") ? 0x7100000000ull : 0; }
static int t_reg_get(void *u, void *ctx, int r, uint64_t *out) { *out = ((Regs *)ctx)->x[r]; return MT_OK; }
static int t_reg_set(void *u, void *ctx, int r, uint64_t v) { ((Regs *)ctx)->x[r] = v; return MT_OK; }
static int t_vget(void *u, void *ctx, int r, void *o) { memcpy(o, ((Regs *)ctx)->v[r], 16); return MT_OK; }
static int t_vset(void *u, void *ctx, int r, const void *i) { memcpy(((Regs *)ctx)->v[r], i, 16); return MT_OK; }
/* the "game function" at 0x7100000300: x0 = x0 + 100, behind a replace hook */
static void game_fn(Regs *r) {
    if (g_bypass != 0x7100000300ull) { if (mt_hook_dispatch(g_run, 0x7100000300ull, r) == MT_HANDLED) return; }
    g_bypass = 0;
    r->x[0] += 100;
}
static int t_call_original(void *u, void *ctx, uint64_t site) {
    g_hook_calls_original++;
    g_bypass = site;
    game_fn(ctx);
    return MT_OK;
}
static int t_call_guest(void *u, void *ctx, uint64_t addr, MtCall *c) { c->x[0] = c->x[0] * c->x[1]; return addr == 0x7100000200ull ? MT_OK : MT_ERR; }
static int t_built(void *u, uint64_t a, int kind) { return a != 0x7100000380ull; }
/* API 0.2: what the mods' calls reach */
static int g_notes, g_shots, g_hold_null;
static MtPad g_hold_seen;
static float g_cm0 = -1;
static int g_cm_null;
static int t_notify(void *u, const char *id, const char *t, double s) { g_notes += !strcmp(id, "test_mod") && !strcmp(t, "hello player") && s == 2; return MT_OK; }
static int t_shot(void *u, const char *p) { g_shots += strstr(p, "screenshots") != NULL; return MT_OK; }
static int t_pad_read(void *u, int p, MtPad *o) { memset(o, 0, sizeof *o); o->buttons = p == 1 ? MT_PAD_B : 0; return MT_OK; }
static int t_pad_hold(void *u, int p, const MtPad *a) { g_hold_null = !a; if (a) g_hold_seen = *a; return MT_OK; }
static int t_key(void *u, const char *k) { return !strcmp(k, "F2"); }
static int t_cmat(void *u, const float *m) { g_cm_null = !m; if (m) g_cm0 = m[0]; return MT_OK; }
static MtPad g_block_seen;
static int g_block_null = -1, g_ui = -1;
static int t_pad_block(void *u, int p, const MtPad *a) { g_block_null = !a; if (a) g_block_seen = *a; return MT_OK; }
static int t_ui(void *u, int v) { g_ui = v; return MT_OK; }
/* a message with a picture: the text, and the picture's corner and middle pixels */
static char g_pic_text[64];
static uint8_t g_pic_corner[4], g_pic_mid[4];
static int g_pic_calls;
static int t_notify_image(void *u, const char *id, const char *text, double secs, const uint8_t *rgba) {
    snprintf(g_pic_text, sizeof g_pic_text, "%s", text), g_pic_calls++;
    memcpy(g_pic_corner, rgba, 4), memcpy(g_pic_mid, rgba + ((size_t)64 * MT_NOTIFY_IMAGE + 32) * 4, 4);
    return MT_OK;
}
/* API 0.9: game memory for mods from the top of "main" (64 bytes, then none), and a mod's wish to end the game */
static uint64_t g_heap_next = 0x71000003c0ull;
static int g_quit_asks = -1;
static uint64_t t_guest_alloc(void *u, size_t n) {
    if (n & 15 || g_heap_next + n > 0x7100000000ull + sizeof g_main) return 0;
    uint64_t a = g_heap_next;
    g_heap_next += n;
    return a;
}
static int t_quit(void *u, const char *id, int ask) { g_quit_asks = !strcmp(id, "test_mod") ? ask : -2; return MT_OK; }
/* API 0.10: what the mods draw */
static int g_lines, g_rects, g_texts;
static uint32_t g_draw_rgba;
static char g_draw_text[32];
static int t_draw_line(void *u, float x0, float y0, float x1, float y1, float w, uint32_t c) { g_lines += x1 == 100 && w == 2; g_draw_rgba = c; return MT_OK; }
static int t_draw_rect(void *u, float x, float y, float w, float h, uint32_t c) { g_rects++; return MT_OK; }
static int t_draw_text(void *u, float x, float y, float s, uint32_t c, const char *t) { g_texts++; snprintf(g_draw_text, sizeof g_draw_text, "%s", t); return MT_OK; }
/* API 0.11: the pointer (two notches of the wheel a call), and a question the test answers later, as another thread would */
static int t_pointer_read(void *u, MtPointer *o) { o->x = 100, o->y = 200, o->buttons = 1u << MT_POINTER_RIGHT, o->wheel = 2, o->inside = 1; return MT_OK; }
static void (*g_ask_done)(void *token, int ok, const char *text);
static void *g_ask_token;
static int g_ask_kind, g_ask_max;
static char g_ask_title[64], g_ask_initial[64], g_ask_mod[32];
static int t_ask(void *u, const char *id, int kind, const char *title, const char *initial, int max, void (*done)(void *, int, const char *), void *token) {
    snprintf(g_ask_mod, sizeof g_ask_mod, "%s", id), snprintf(g_ask_title, sizeof g_ask_title, "%s", title), snprintf(g_ask_initial, sizeof g_ask_initial, "%s", initial);
    g_ask_kind = kind, g_ask_max = max, g_ask_done = done, g_ask_token = token;
    return MT_OK;
}
/* API 0.12: selected save identity */
static int g_save_id_ok;
static int t_save_identity(void *u, MtSaveIdentity *out) {
    if (!g_save_id_ok) return MT_ERR_STATE;
    out->title_id = 0x0100123456789abcull;
    for (int i = 0; i < 16; i++) out->account_id[i] = (uint8_t)(i == 0 ? 0xde : i == 15 ? 0xef : i);
    return MT_OK;
}
/* sound: what the mods wrote, by voice */
static int g_snd_frames[MT_AUDIO_VOICES], g_snd_last = -1;
static int t_snd_write(void *u, int voice, const int16_t *pcm, int frames) { g_snd_frames[voice] += frames, g_snd_last = pcm[2 * frames - 1]; return frames; }
static int t_snd_queued(void *u, int voice) { return g_snd_frames[voice]; }
static int t_snd_clear(void *u, int voice) { g_snd_frames[voice] = 0; return MT_OK; }
/* the network: the test keeps the request and answers it later, as another thread would */
static void (*g_net_done)(void *token, int status, const char *body, size_t n);
static void *g_net_token;
static char g_net_url[200], g_net_method[8];
static size_t g_net_sent;
static int t_net(void *u, const char *method, const char *url, const char *body, size_t n, void (*done)(void *, int, const char *, size_t), void *token) {
    snprintf(g_net_url, sizeof g_net_url, "%s", url), snprintf(g_net_method, sizeof g_net_method, "%s", method);
    g_net_sent = n, g_net_done = done, g_net_token = token;
    return MT_OK;
}

static void test_png(void) {
    int w = 0, h = 0;
    uint8_t *p = mt_png_rgba(png_rgba16, sizeof png_rgba16, &w, &h);
    CHECK(p && w == 16 && h == 16);
    if (p) {
        int bad = 0;
        for (int y = 0; y < 16; y++)
            for (int x = 0; x < 16; x++) {
                const uint8_t *q = p + (y * 16 + x) * 4;
                bad += q[0] != x * 16 || q[1] != y * 16 || q[2] != (x * y) % 256 || q[3] != (x < 12 ? 255 : 64);
            }
        CHECK(bad == 0);
        uint8_t fit[8 * 8 * 4];
        mt_png_fit(p, 16, 16, fit, 8);   /* halved: each pixel the mean of four */
        CHECK(fit[0] == 8 && fit[1] == 8 && fit[3] == 255 && fit[(7 * 8 + 7) * 4 + 3] == 64 && fit[(7 * 8 + 7) * 4] == 232);
    }
    free(p);
    p = mt_png_rgba(png_pal8, sizeof png_pal8, &w, &h);
    CHECK(p && w == 8 && h == 8 && p[0] == 0 && p[3] == 255 && p[4] == 255 && p[5] == 0 && p[2 * 4 + 1] == 255 && p[3 * 4 + 2] == 255);
    free(p);
    p = mt_png_rgba(png_grey32, sizeof png_grey32, &w, &h);
    CHECK(p && w == 32 && h == 8 && p[4 * 5] == 40 && p[4 * 5 + 1] == 40 && p[4 * 5 + 3] == 255);
    if (p) {
        uint8_t fit[16 * 16 * 4];
        mt_png_fit(p, 32, 8, fit, 16);   /* a wide picture: 16 x 4 in the middle, clear above and below */
        CHECK(fit[3] == 0 && fit[(6 * 16) * 4 + 3] == 255 && fit[(6 * 16 + 1) * 4] == 20 && fit[(15 * 16) * 4 + 3] == 0);
    }
    free(p);
    CHECK(mt_png_rgba(png_interlaced, sizeof png_interlaced, &w, &h) == NULL);   /* a cut-off file */
    CHECK(mt_png_rgba((const uint8_t *)"not a picture at all, just some text", 36, &w, &h) == NULL);
}

static void test_runtime(void) {
    /* the test mod staged as a folder mod */
    char *lib = mt_strdup(MT_TEST_MOD);
    size_t n;
    char *bytes = mt_read_file(lib, &n);
    CHECK(bytes != NULL);
    char *sub = mt_fmt("run/mods/tester/bin/%s", mt_platform()), *dst = wpath(sub);
    free(sub);
    mt_mkdirs(dst);
    char *dl = mt_path_join(dst, mt_ends_with(lib, ".dll") ? "mod.dll" : mt_ends_with(lib, ".dylib") ? "mod.dylib" : "mod.so");
    CHECK(!mt_write_file(dl, bytes, n));
    put("run/mods/tester/mod.toml", "id = \"test_mod\"\nversion = \"1.0.0\"\nentry = \"start_here\"\n"
                                    "network = [\"stats.example.org\"]\n"
                                    "[[settings]]\nkey = \"speed\"\ntype = \"number\"\nmin = 0\nmax = 5\ndefault = 2\n"
                                    "[[settings]]\nkey = \"item\"\ntype = \"choice\"\nchoices = [\"(none)\"]\n"
                                    "[[settings]]\nkey = \"go\"\ntype = \"action\"\nlabel = \"Do it\"\n"
                                    "[[hooks.\"2.0.1\"]]\nname = \"take\"\ntarget = \"main+0x100\"\nword = 0x12345678\nkind = \"take_over\"\n"
                                    "[[hooks.\"2.0.1\"]]\nname = \"watch\"\ntarget = \"main+0x104\"\nword = 0\nkind = \"observe\"\n"
                                    "[[hooks.\"2.0.1\"]]\nname = \"swap\"\ntarget = \"main+0x300\"\nword = 0xd65f03c0\nkind = \"replace\"\n");
    put("run/mods/unbuilt/mod.toml", "id = \"unbuilt\"\nversion = \"1.0.0\"\n[[hooks.\"2.0.1\"]]\nname = \"u\"\ntarget = \"main+0x380\"\nword = 0\nkind = \"observe\"\n");
    put("run/mods/wrong_word/mod.toml", "id = \"wrong_word\"\nversion = \"1.0.0\"\n[[hooks.\"2.0.1\"]]\nname = \"u\"\ntarget = \"main+0x108\"\nword = 0x99\nkind = \"observe\"\n");
    put("run/mappings/2.0.1.toml", "game = \"2.0.1\"\n[core]\narea = { global = \"GameMgr\", field = \"GameMgr.stage\", ready = \"GameMgr.permissions\" }\n"
                                   "online = { global = \"GameMgr\", field = \"GameMgr.online\", bit = 2 }\n[globals]\nGameMgr = \"main+0x200\"\n"
                                   "[fields]\n\"GameMgr.stage\" = { offset = 0x18, size = 1 }\n\"GameMgr.permissions\" = { offset = 0x8c, size = 4 }\n"
                                   "\"GameMgr.online\" = { offset = 0x90, size = 1 }\n"
                                   "[areas]\n\"12\" = \"Palette Town\"\n");
    memset(g_main, 0, sizeof g_main);
    uint32_t w = 0x12345678, r = 0xd65f03c0;
    memcpy(g_main + 0x100, &w, 4);
    memcpy(g_main + 0x300, &r, 4);
    char *mods = wpath("run/mods"), *maps = wpath("run/mappings");
    MtBackend be = {.size = sizeof be};
    be.game_version = "2.0.1";
    be.host_name = "the test host";
    be.mem_read = t_mem_read, be.mem_write = t_mem_write, be.module_base = t_base;
    be.reg_get = t_reg_get, be.reg_set = t_reg_set, be.vreg_get = t_vget, be.vreg_set = t_vset;
    be.call_original = t_call_original, be.call_guest = t_call_guest, be.hook_built_in = t_built;
    be.notify = t_notify, be.screenshot = t_shot, be.pad_read = t_pad_read, be.pad_hold = t_pad_hold, be.key_down = t_key, be.color_matrix = t_cmat;
    be.pad_block = t_pad_block, be.ui_visible = t_ui;
    be.net_request = t_net;
    be.audio_write = t_snd_write, be.audio_queued = t_snd_queued, be.audio_clear = t_snd_clear;
    be.notify_image = t_notify_image;
    be.guest_alloc = t_guest_alloc, be.request_quit = t_quit;
    be.draw_line = t_draw_line, be.draw_rect = t_draw_rect, be.draw_text = t_draw_text;
    be.pointer_read = t_pointer_read, be.ask = t_ask;
    g_save_id_ok = 0;
    be.save_identity = t_save_identity;
    MtOptions o = {mods, NULL, NULL, maps, 0, 0};
    MtLoader *L = g_run = mt_loader_new(&o, &be);
    CHECK(!mt_loader_scan(L));
    const MtModInfo *i = info(L, "test_mod");
    CHECK(i && i->state == MT_STATE_OK && (i->flags & MT_MOD_HAS_CODE) && (i->flags & MT_MOD_NEW_CODE));
    CHECK(mt_loader_start(L) == 1);
    CHECK((i = info(L, "test_mod")) && i->started);
    CHECK((i = info(L, "unbuilt")) && i->state == MT_STATE_OFF && strstr(i->message, "not built into the game"));
    CHECK((i = info(L, "wrong_word")) && i->state == MT_STATE_ERROR && strstr(i->message, "does not fit"));
    void *h = mt_lib_open(dl, NULL, 0);
    int (*counts)(int) = (int (*)(int))mt_lib_sym(h, "test_counts");
    CHECK(counts != NULL);
    if (!counts) return;
    /* take_over: continue with x0 doubled, or handled when x1 is 7 */
    Regs regs;
    memset(&regs, 0, sizeof regs);
    regs.x[0] = 21;
    CHECK(mt_hook_dispatch(L, 0x7100000100ull, &regs) == MT_CONTINUE && regs.x[0] == 42);
    regs.x[1] = 7;
    CHECK(mt_hook_dispatch(L, 0x7100000100ull, &regs) == MT_HANDLED && regs.x[0] == 84);
    /* observe: a register write is refused, and "handled" means nothing */
    regs.x[0] = 5;
    CHECK(mt_hook_dispatch(L, 0x7100000104ull, &regs) == MT_CONTINUE && regs.x[0] == 5);
    /* replace: the original (x0 + 100) through call_original, then + 1 */
    regs.x[0] = 1;
    game_fn(&regs);
    CHECK(regs.x[0] == 102 && g_hook_calls_original == 1);
    CHECK(mt_hook_active(L, 0x7100000300ull) && !mt_hook_active(L, 0x7100000500ull));
    /* events: frames, then the area appears (SaveLoaded first), changes, and stays */
    for (int k = 0; k < 8; k++) mt_loader_frame(L);
    CHECK(counts(0) == 8 && counts(1) == 0 && counts(3) == 0);
    uint64_t mgr = 0x7100000040ull;
    memcpy(g_main + 0x200, &mgr, 8);
    g_main[0x40 + 0x18] = 12;   /* the title has an area too, but the world is not up (the ready field is 0): nothing yet */
    for (int k = 0; k < 8; k++) mt_loader_frame(L);
    CHECK(counts(1) == 0 && counts(3) == 0);
    g_main[0x40 + 0x8c] = 0xff;   /* the save loaded: SaveLoaded, then the area */
    for (int k = 0; k < 8; k++) mt_loader_frame(L);
    CHECK(counts(1) == 1 && counts(2) == 12 && counts(3) == 1);
    g_main[0x40 + 0x18] = 3;
    for (int k = 0; k < 16; k++) mt_loader_frame(L);
    CHECK(counts(1) == 2 && counts(2) == 3 && counts(3) == 1);
    g_main[0x40 + 0x8c] = 0;   /* back to the title, and the save loaded again: SaveLoaded and the area once more */
    for (int k = 0; k < 8; k++) mt_loader_frame(L);
    g_main[0x40 + 0x8c] = 0xff;
    for (int k = 0; k < 8; k++) mt_loader_frame(L);
    CHECK(counts(1) == 3 && counts(2) == 3 && counts(3) == 2);
    /* custom events: named after the mod, cancellable; another name is refused */
    CHECK(counts(6) == 1 && counts(5) == 21);
    CHECK(counts(7) == MT_ERR);
    /* settings: the mod reads them; a change reaches it */
    CHECK(counts(8) == 20);
    int m = mt_loader_find(L, "test_mod");
    CHECK(!mt_setting_set_number(L, m, 0, 4));
    CHECK(counts(8) == 40 && counts(4) == 1);
    /* memory by name, guest calls */
    CHECK((uint32_t)counts(9) == 0x12345678u);
    CHECK(counts(10) == 30);
    /* API 0.2: messages, held input (combined by the core), the picture's matrix, screenshots, the mod's own folder, keys, input */
    CHECK(counts(20) == MT_OK && g_notes == 1);
    CHECK(counts(21) == MT_OK && !g_hold_null && g_hold_seen.buttons == MT_PAD_A && g_hold_seen.lx == 1000);
    CHECK(counts(22) == MT_OK && g_hold_null);
    CHECK(counts(23) == MT_OK && !g_cm_null && g_cm0 == 0.5f);
    CHECK(counts(24) == MT_OK && g_cm_null);
    CHECK(counts(25) == 1 && g_shots == 1);
    CHECK(counts(26) == 1);
    CHECK(counts(27) == 1);
    CHECK(counts(28) == MT_PAD_B);
    /* API 0.3: blocked input (a stick is blocked whole), the game's 2D hidden and shown */
    CHECK(counts(30) == MT_OK && !g_block_null && g_block_seen.buttons == MT_PAD_LSTICK && g_block_seen.lx && g_block_seen.ly && !g_block_seen.rx);
    CHECK(counts(31) == MT_OK && g_block_null == 1);
    CHECK(counts(32) == MT_OK && g_ui == 0);
    CHECK(counts(33) == MT_OK && g_ui == 1);
    /* API 0.6: a message with a picture: the PNG read, fitted to the host's square; no file: the text alone, through notify */
    {
        void (*png_path)(const char *) = (void (*)(const char *))mt_lib_sym(h, "test_png_path");
        char *pp = wpath("run/pic.png");
        CHECK(png_path && !mt_write_file(pp, png_rgba16, sizeof png_rgba16));
        if (png_path) png_path(pp);
        CHECK(counts(60) == MT_OK && g_pic_calls == 1 && !strcmp(g_pic_text, "with a picture"));
        CHECK(g_pic_corner[0] == 0 && g_pic_corner[1] == 0 && g_pic_corner[3] == 255);   /* the picture's (0, 0), spread over 8 x 8 */
        CHECK(g_pic_mid[0] == 64 && g_pic_mid[1] == 128 && g_pic_mid[2] == 32 && g_pic_mid[3] == 255);   /* (32, 64) of 128 is (4, 8) of 16 */
        CHECK(counts(61) == MT_OK && g_pic_calls == 1);
        free(pp);
    }
    /* API 0.9: game memory of the mod's own (zeroed by the core, whatever was there; 24 bytes are 32), too much or none refused without
       the host being asked, and nothing once the host has no more */
    memset(g_main + 0x3c0, 0xaa, 0x40);
    CHECK(counts(70) == 0x3c0 && g_heap_next == 0x71000003e0ull && !strcmp((char *)g_main + 0x3c0, "a text for the game") && g_main[0x3d8] == 0);
    CHECK(counts(71) == 1 && g_heap_next == 0x71000003e0ull);
    CHECK(counts(72) == 1 && counts(72) == 1 && counts(72) == 0 && counts(72) == 0);
    /* a mod asks to end the game: the host hears who and how */
    CHECK(counts(73) == MT_OK && g_quit_asks == 1);
    /* a pointer button: every press and release reaches the mod; the one it takes is kept from the game */
    {
        MtPointerData at = {50, 500, MT_POINTER_LEFT, 1};
        CHECK(mt_loader_pointer(L, &at) == 1 && counts(74) == 1 && counts(75) == 50);
        at.down = 0;
        CHECK(mt_loader_pointer(L, &at) == 0 && counts(74) == 2);
        at.down = 1, at.x = 960;
        CHECK(mt_loader_pointer(L, &at) == 0 && counts(74) == 3 && counts(75) == 960);
        at.x = 50, at.button = MT_POINTER_RIGHT;
        CHECK(mt_loader_pointer(L, &at) == 0 && counts(74) == 4);
        CHECK(mt_loader_pointer(L, NULL) == 0 && counts(74) == 4);
    }
    /* API 0.10: an action is a button (the mod hears it, nothing is kept); the mod changes its own settings without hearing itself, and
       gives a choice setting the list the running game has (the value kept by its name) */
    {
        const MtSettingInfo *si = mt_setting_info(L, m, 2);
        char shown[32] = "?";
        int calls = counts(4);
        CHECK(si && si->type == MT_SET_ACTION && !strcmp(si->label, "Do it") && !mt_setting_get_text(L, m, 2, shown, sizeof shown) && !*shown);
        CHECK(!mt_setting_set_number(L, m, 2, 1) && counts(4) == calls + 1);
        CHECK(counts(80) == MT_OK && counts(8) == 50 && counts(4) == calls + 1 && mt_setting_get_number(L, m, 0) == 5);
        CHECK(counts(81) == 1);
        si = mt_setting_info(L, m, 1);
        CHECK(si && si->nchoices == 1 && counts(82) == MT_OK && si->nchoices == 3 && !strcmp(si->choices[2], "Leaf") && mt_setting_get_number(L, m, 1) == 0);
        CHECK(counts(83) == 1 && mt_setting_get_number(L, m, 1) == 2);
        CHECK(counts(84) == 1 && si->nchoices == 2 && mt_setting_get_number(L, m, 1) == 0 && counts(85) == 1 && si->nchoices == 2);
        CHECK(!mt_setting_set_text(L, m, 1, "Stone") && mt_setting_get_number(L, m, 1) == 1 && mt_setting_set_text(L, m, 1, "Apple") == MT_ERR_UNKNOWN);
        char *cf = wpath("run/config/test_mod.toml"), *saved = mt_read_file(cf, NULL);
        CHECK(saved && strstr(saved, "item = \"Stone\"") && strstr(saved, "speed = 5.0") && !strstr(saved, "go ="));
        free(cf), free(saved);
    }
    /* API 0.10: drawing reaches the host; a shape that is not one is refused; a mod has so many a frame, and as many again the next */
    CHECK(counts(86) == 1 && g_lines == 1 && g_rects == 1 && g_texts == 1 && g_draw_rgba == 0xff0000ffu && !strcmp(g_draw_text, "42 m"));
    CHECK(counts(87) == 1 && g_rects == 1);
    CHECK(counts(88) == MT_DRAW_MAX - 3 && g_rects == 1 + MT_DRAW_MAX - 3);
    mt_loader_frame(L);
    CHECK(counts(88) == MT_DRAW_MAX);
    /* API 0.11: what a mod offers is found by its full name; a call handed to the game's thread runs at the next frame, in order; the
       clock goes forward; the pointer, with the wheel's notches since the mod last asked */
    CHECK(counts(91) == -1 && counts(90) == MT_OK && counts(91) == 77 && counts(92) == 1);
    CHECK(counts(93) == 1 && counts(94) == 0);
    mt_loader_frame(L);
    CHECK(counts(94) == 25);
    mt_loader_frame(L);
    CHECK(counts(94) == 25 && counts(95) == 1);
    CHECK(counts(96) == 2 && counts(96) == 2);
    /* a question to the player: the host shows it with the mod's name, one of a mod at a time; the answer comes at the next frame */
    CHECK(counts(101) == 1 && !g_ask_done);
    CHECK(counts(97) == MT_OK && g_ask_done && g_ask_kind == MT_ASK_TEXT && g_ask_max == 32 && !strcmp(g_ask_mod, "test_mod") && !strcmp(g_ask_title, "Search")
          && !strcmp(g_ask_initial, "ber"));
    CHECK(counts(98) == MT_ERR_STATE);
    g_ask_done(g_ask_token, 1, "berry");
    CHECK(counts(99) == -1);   /* not before the frame */
    mt_loader_frame(L);
    CHECK(counts(99) == 11 && counts(100) == 1);
    CHECK(counts(98) == MT_OK && g_ask_kind == MT_ASK_CONFIRM && !strcmp(g_ask_title, "Set the stack to 99?"));
    g_ask_done(g_ask_token, 0, NULL);
    mt_loader_frame(L);
    CHECK(counts(99) == 20 && counts(100) == 0);
    CHECK(counts(98) == MT_OK);   /* left open: its answer comes after the loader is gone, and is dropped */
    void (*late_ask)(void *, int, const char *) = g_ask_done;
    void *late_ask_token = g_ask_token;
    /* Link Play: the mappings' bit turns on, then off */
    CHECK(counts(102) == 0);
    g_main[0x40 + 0x90] = 4;
    for (int k = 0; k < 8; k++) mt_loader_frame(L);
    CHECK(counts(102) == 10);
    for (int k = 0; k < 8; k++) mt_loader_frame(L);
    g_main[0x40 + 0x90] = 3;
    for (int k = 0; k < 8; k++) mt_loader_frame(L);
    CHECK(counts(102) == 11);
    /* API 0.12: selected save identity */
    g_save_id_ok = 1;
    CHECK(counts(103) == 1);
    g_save_id_ok = 0;
    CHECK(counts(104) == 1);
    /* API 0.5: the mod's sound goes to its voice (the first mod to play gets voice 0) */
    CHECK(counts(51) == 0 && counts(50) == 4 && g_snd_frames[0] == 4 && g_snd_last == 8);
    CHECK(counts(50) == 4 && counts(51) == 8 && counts(52) == MT_OK && counts(51) == 0);
    /* API 0.4: only the host the mod.toml names, over https; the answer comes at the next frame */
    CHECK((i = info(L, "test_mod")) && (i->flags & MT_MOD_NETWORK) && !strcmp(i->network, "stats.example.org"));
    CHECK(counts(41) == MT_ERR_STATE && counts(42) == MT_ERR_STATE && !g_net_done);
    CHECK(counts(40) == MT_OK && g_net_done && !strcmp(g_net_method, "POST") && !strcmp(g_net_url, "https://stats.example.org/api/report") && g_net_sent == 7);
    CHECK(counts(45) == 0);
    g_net_done(g_net_token, 200, "{\"players\":3}", 13);
    CHECK(counts(45) == 0);   /* not before the frame */
    mt_loader_frame(L);
    CHECK(counts(45) == 1 && counts(43) == 200 && counts(44) == 13);
    for (int k = 0; k < 4; k++) CHECK(counts(40) == MT_OK);   /* four may wait, the fifth is refused */
    CHECK(counts(40) == MT_ERR_STATE);
    void (*late)(void *, int, const char *, size_t) = g_net_done;
    void *late_token = g_net_token;
    /* allowing one mod's code leaves the others new; a mod without code, or none of that name, cannot be allowed */
    CHECK(mt_loader_trust_mod(L, "unbuilt") == MT_ERR_UNKNOWN && mt_loader_trust_mod(L, "nobody") == MT_ERR_UNKNOWN);
    CHECK((i = info(L, "test_mod")) && (i->flags & MT_MOD_NEW_CODE));
    CHECK(!mt_loader_trust_mod(L, "test_mod") && (i = info(L, "test_mod")) && !(i->flags & MT_MOD_NEW_CODE));
    /* the code is allowed now: no longer new */
    CHECK(!mt_loader_trust_code(L));
    mt_loader_free(L);
    late(late_token, 200, "late", 4);   /* an answer after its loader is gone: dropped */
    late_ask(late_ask_token, 1, "late");
    L = mt_loader_new(&o, &be);
    mt_loader_scan(L);
    CHECK((i = info(L, "test_mod")) && !(i->flags & MT_MOD_NEW_CODE));
    mt_loader_free(L);
    free(mods), free(maps), free(dl), free(dst), free(bytes), free(lib);
}

/* ---------------------------------------------------------------- code the player has not allowed: held for one run */
static int g_size_calls;
static int64_t t_file_size(void *u, const char *p) { g_size_calls++; return -1; }
static int64_t t_file_read(void *u, const char *p, uint64_t off, void *buf, uint64_t n) { return -1; }
static void t_quiet_log(void *u, int level, const char *line) {}
static void gameplay_count(void *u, const char *s) { (*(int *)u)++; }
static int overlay_has(MtLoader *L, const char *id) {
    for (int k = 0; k < mt_loader_overlay_count(L); k++)
        if (!strcmp(mt_loader_overlay_mod(L, k), id)) return 1;
    return 0;
}
static void hold_code_mod(const char *id, const char *point, const char *lib, size_t n, const char *libname) {
    char *rel = mt_fmt("hold/mods/%s/bin/%s", id, mt_platform()), *dst = wpath(rel), *f = mt_path_join(dst, libname);
    mt_mkdirs(dst);
    CHECK(!mt_write_file(f, lib, n));
    free(rel), free(dst), free(f);
    char *toml = mt_fmt("id = \"%s\"\nversion = \"1.0.0\"\nentry = \"quiet_start\"\n[[hooks.\"2.0.1\"]]\nname = \"pt\"\ntarget = \"main+%s\"\nword = 0\nkind = \"observe\"\n",
                        id, point);
    char *tp = mt_fmt("hold/mods/%s/mod.toml", id), *ap = mt_fmt("hold/mods/%s/assets/ui/%s.txt", id, id);
    put(tp, toml), put(ap, id);
    free(toml), free(tp), free(ap);
}
/* what both ways of holding share: allowed_mod runs; new_mod and what needs it do not; the plan is as without the hold */
static void hold_checks(MtLoader *L, const char *why, int plan_n, const char *plan_hash) {
    const MtModInfo *i;
    CHECK((i = info(L, "allowed_mod")) && i->state == MT_STATE_OK && !(i->flags & MT_MOD_HELD) && !(i->flags & MT_MOD_NEW_CODE));
    CHECK((i = info(L, "new_mod")) && i->state == MT_STATE_OFF && (i->flags & MT_MOD_HELD) && (i->flags & MT_MOD_NEW_CODE) && i->enabled && i->load_index < 0);
    if (i) CHECKS(i->message, why);
    CHECK((i = info(L, "needs_new")) && i->state == MT_STATE_OFF && !(i->flags & MT_MOD_HELD) && i->enabled && strstr(i->message, "needs new_mod"));
    CHECK((i = info(L, "wants_new")) && i->state == MT_STATE_OK && i->enabled);
    CHECK(mt_plan_count(L) == plan_n && !strcmp(mt_plan_hash(L), plan_hash));
    CHECK(mt_loader_overlay_count(L) == 2 && overlay_has(L, "allowed_mod") && overlay_has(L, "wants_new") && !overlay_has(L, "new_mod") && !overlay_has(L, "needs_new"));
    CHECK(mt_loader_point_count(L) == 1);
    CHECK(mt_loader_start(L) == 1);
    CHECK((i = info(L, "allowed_mod")) && i->started);
    CHECK((i = info(L, "new_mod")) && !i->started && i->state == MT_STATE_OFF);
    CHECK(mt_hook_active(L, 0x7100000110ull) && !mt_hook_active(L, 0x7100000114ull) && !mt_hook_active(L, 0x7100000118ull));
    int g = 0;
    CHECK(mt_loader_gameplay_mods(L, gameplay_count, &g) == 2 && g == 2);
    CHECK(mt_loader_hold(L, "allowed_mod", NULL) == MT_ERR_STATE);   /* too late */
}
static void test_hold(void) {
    char *lib = mt_strdup(MT_TEST_MOD);
    size_t n;
    char *bytes = mt_read_file(lib, &n);
    CHECK(bytes != NULL);
    const char *libname = mt_ends_with(lib, ".dll") ? "mod.dll" : mt_ends_with(lib, ".dylib") ? "mod.dylib" : "mod.so";
    hold_code_mod("allowed_mod", "0x110", bytes, n, libname);
    hold_code_mod("new_mod", "0x114", bytes, n, libname);
    put("hold/mods/new_mod/patches/ui/new_mod.txt.mtpatch", "not a patch");
    put("hold/mods/needs_new/mod.toml", "id = \"needs_new\"\nversion = \"1.0.0\"\n[[dependencies]]\nid = \"new_mod\"\n"
                                        "[[hooks.\"2.0.1\"]]\nname = \"pt\"\ntarget = \"main+0x118\"\nword = 0\nkind = \"observe\"\n");
    put("hold/mods/needs_new/assets/ui/needs_new.txt", "needs_new");
    put("hold/mods/wants_new/mod.toml", "id = \"wants_new\"\nversion = \"1.0.0\"\n[[dependencies]]\nid = \"new_mod\"\nrequired = false\n");
    put("hold/mods/wants_new/assets/ui/wants_new.txt", "wants_new");
    memset(g_main, 0, sizeof g_main);
    char *mods = wpath("hold/mods"), *maps = wpath("run/mappings"), *list = wpath("hold/mods/modtopia.toml");
    MtBackend be = {.size = sizeof be};
    be.game_version = "2.0.1";
    be.host_name = "the test host";
    be.log = t_quiet_log;
    be.mem_read = t_mem_read, be.mem_write = t_mem_write, be.module_base = t_base, be.hook_built_in = t_built;
    be.game_file_size = t_file_size, be.game_read = t_file_read;
    MtOptions o = {mods, NULL, NULL, maps, 0, 0};
    const MtModInfo *i;
    /* the player allows allowed_mod only; this run, with no hold, gives the plan and the overlay to compare with */
    MtLoader *L = mt_loader_new(&o, &be);
    CHECK(!mt_loader_scan(L));
    CHECK(!mt_loader_trust_mod(L, "allowed_mod"));
    CHECK((i = info(L, "new_mod")) && (i->flags & MT_MOD_NEW_CODE) && !(i->flags & MT_MOD_HELD));
    int plan_n = mt_plan_count(L);
    char plan_hash[65];
    snprintf(plan_hash, sizeof plan_hash, "%s", mt_plan_hash(L));
    CHECK(plan_n == 3 && plan_hash[0] && mt_loader_overlay_count(L) == 4);
    mt_loader_free(L);
    MtOptions launcher = o;   /* a launcher's plan runs with no_code */
    launcher.no_code = 1;
    L = mt_loader_new(&launcher, &be);
    CHECK(!mt_loader_scan(L) && mt_plan_count(L) == plan_n && !strcmp(mt_plan_hash(L), plan_hash));
    mt_loader_free(L);
    /* allowed_code_only: held inside the scan, so the overlay is right at once; nothing is written */
    MtOptions only = o;
    only.allowed_code_only = 1;
    mt_remove_file(list);   /* the full runs above saved the order */
    L = mt_loader_new(&only, &be);
    CHECK(!mt_loader_scan(L));
    CHECK(mt_loader_overlay_count(L) == 2 && !overlay_has(L, "new_mod"));
    hold_checks(L, "its code is new or changed and has not been allowed yet", plan_n, plan_hash);
    g_size_calls = 0;
    mt_loader_apply_patches(L);
    CHECK(g_size_calls == 0);   /* its patches/ were left alone */
    CHECK(!mt_is_file(list));
    mt_loader_free(L);
    /* a fresh loader without the option starts both code mods, and looks at the patch */
    L = mt_loader_new(&o, &be);
    CHECK(!mt_loader_scan(L));
    CHECK((i = info(L, "new_mod")) && i->state == MT_STATE_OK && !(i->flags & MT_MOD_HELD) && i->enabled);
    CHECK((i = info(L, "needs_new")) && i->state == MT_STATE_OK);
    CHECK(mt_loader_overlay_count(L) == 4);
    g_size_calls = 0;
    mt_loader_apply_patches(L);
    CHECK(g_size_calls == 1);
    CHECK(mt_loader_start(L) == 2);
    CHECK(mt_hook_active(L, 0x7100000110ull) && mt_hook_active(L, 0x7100000114ull) && !mt_hook_active(L, 0x7100000118ull));
    CHECK(mt_loader_hold(L, "new_mod", NULL) == MT_ERR_STATE);
    mt_loader_free(L);
    /* mt_loader_hold on a named mod, with the player's list in place: the same bytes afterwards */
    put("hold/mods/modtopia.toml", "order = [\"wants_new\", \"new_mod\"]\ndisabled = [\"nobody\"]\n");
    L = mt_loader_new(&o, &be);
    CHECK(!mt_loader_scan(L));   /* the scan adds needs_new to the order */
    char *before = mt_read_file(list, NULL);
    CHECK(mt_loader_hold(L, "nobody", "x") == MT_ERR_UNKNOWN);
    CHECK((i = info(L, "new_mod")) && i->state == MT_STATE_OK && mt_loader_overlay_count(L) == 4);
    CHECK(mt_loader_hold(L, "new_mod", "the player has not said yes yet") == MT_OK);
    hold_checks(L, "the player has not said yes yet", plan_n, plan_hash);
    char *after = mt_read_file(list, NULL);
    CHECK(before && after && !strcmp(before, after));
    mt_loader_free(L);
    free(before), free(after);
    /* the same mod held twice; a mod that is off already stays as it was; the next run loads both */
    L = mt_loader_new(&o, &be);
    CHECK(!mt_loader_scan(L));
    CHECK(mt_loader_hold(L, "new_mod", NULL) == MT_OK && mt_loader_hold(L, "new_mod", NULL) == MT_OK);
    CHECK((i = info(L, "needs_new")) && i->state == MT_STATE_OFF && strstr(i->message, "needs new_mod"));
    CHECK(mt_loader_hold(L, "needs_new", "again") == MT_OK && (i = info(L, "needs_new")) && strstr(i->message, "needs new_mod"));
    mt_loader_free(L);
    L = mt_loader_new(&o, &be);
    CHECK(!mt_loader_scan(L));
    CHECK((i = info(L, "new_mod")) && i->state == MT_STATE_OK && (i = info(L, "needs_new")) && i->state == MT_STATE_OK);
    mt_loader_free(L);
    free(mods), free(maps), free(list), free(bytes), free(lib);
}

/* ---------------------------------------------------------------- patches (SPEC §10) */
static uint32_t g_rng = 12345;
static uint8_t rnd8(void) { g_rng = g_rng * 1103515245u + 12345u; return (uint8_t)(g_rng >> 16); }
typedef struct { const uint8_t *d; size_t n; } MemSrc;
static int64_t mem_src_read(void *u, uint64_t off, void *buf, uint64_t n) {
    MemSrc *s = u;
    if (off > s->n) return -1;
    uint64_t k = s->n - off < n ? s->n - off : n;
    memcpy(buf, s->d + off, (size_t)k);
    return (int64_t)k;
}
static void put_bin(const char *rel, const void *d, size_t n) {
    char *p = wpath(rel);
    char *slash = strrchr(p, '/'), *bs = strrchr(p, '\\'), *cut = slash > bs ? slash : bs;
    char k = *cut;
    *cut = 0;
    mt_mkdirs(p);
    *cut = k;
    CHECK(!mt_write_file(p, d, n));
    free(p);
}
static int same_file(const char *path, const uint8_t *d, size_t n) {
    size_t m = 0;
    char *t = mt_read_file(path, &m);
    int eq = t && m == n && !memcmp(t, d, n);
    free(t);
    return eq;
}
/* the "game": one file, served through the backend's game_file_size / game_read */
static MemSrc g_game_file;
static int64_t t_game_size(void *u, const char *p) { return !strcmp(p, "data/big.bin") ? (int64_t)g_game_file.n : -1; }
static int64_t t_game_read(void *u, const char *p, uint64_t off, void *buf, uint64_t n) {
    return strcmp(p, "data/big.bin") ? -1 : mem_src_read(&g_game_file, off, buf, n);
}
static int t_game_has(void *u, const char *p) { return !strcmp(p, "data/big.bin"); }

static void test_patches(void) {
    enum { N = 300000 };
    uint8_t *src = malloc(N), *dst = malloc(N + 70000);
    for (size_t i = 0; i < N; i++) src[i] = rnd8();
    /* the changed file: a few new bytes, a removed run, a moved block, padding, and new bytes at its end */
    size_t n = 0;
    memcpy(dst + n, src, 1000), n += 1000;
    memcpy(dst + n, "Modtopia was here", 17), n += 17;
    memcpy(dst + n, src + 1000, 50000), n += 50000;
    memcpy(dst + n, src + 61000, 100000), n += 100000;   /* 10000 bytes removed */
    memset(dst + n, 0, 5000), n += 5000;
    memcpy(dst + n, src + 200000, 40000), n += 40000;
    memcpy(dst + n, src + 2000, 20000), n += 20000;      /* a block seen before, again */
    memcpy(dst + n, src + 240000, N - 240000), n += N - 240000;
    for (int i = 0; i < 3000; i++) dst[n++] = rnd8();
    dst[100] ^= 0xff, dst[150000] ^= 0x55;
    put_bin("patch/orig.bin", src, N);
    put_bin("patch/changed.bin", dst, n);
    char *orig = wpath("patch/orig.bin"), *changed = wpath("patch/changed.bin"), *pp = wpath("patch/a.mtpatch"), *out = wpath("patch/out/x.bin");
    char *why = NULL;
    MtPatchStats st;
    CHECK(!mt_patch_make(orig, changed, pp, &why, &st));
    CHECK(st.added < 3200 && st.filled > 4900 && st.copied + st.added + st.filled == n);   /* only the change is carried */
    size_t pn = 0;
    uint8_t *patch = (uint8_t *)mt_read_file(pp, &pn);
    CHECK(patch && pn < 4000);
    CHECK(!mt_patch_check(patch, pn, &why));
    MtSrcRead rd = mem_src_read;
    MemSrc ms = {src, N};
    int refused = 1;
    CHECK(!mt_patch_apply(patch, pn, N, rd, &ms, out, &why, &refused) && !refused);
    CHECK(same_file(out, dst, n));
    /* another version of the original: refused by its checksum, the old result left alone */
    src[5] ^= 1;
    CHECK(mt_patch_apply(patch, pn, N, rd, &ms, out, &why, &refused) && !refused && strstr(why, "another game version"));
    free(why), why = NULL;
    src[5] ^= 1;
    CHECK(mt_patch_apply(patch, pn, N - 1, rd, &ms, out, &why, &refused) && strstr(why, "bytes"));
    free(why), why = NULL;
    /* a cut or garbled patch */
    CHECK(mt_patch_check(patch, pn - 1, &why) && why);
    free(why), why = NULL;
    CHECK(mt_patch_check((const uint8_t *)"MTPATCH0", 8, &why) && why);
    free(why), why = NULL;
    /* the legal line: a "patch" that adds the original's own bytes instead of copying them is refused */
    {
        MtBuf b = {0};
        uint8_t head[96] = {0};
        memcpy(head, patch, 96);                 /* the same source and target, so only the legal check can stop it */
        mt_buf_add(&b, head, 96);
        uint8_t op = 2;
        mt_buf_add(&b, &op, 1);
        uint64_t v = n;
        do { uint8_t c = (uint8_t)(v & 0x7f); v >>= 7; if (v) c |= 0x80; mt_buf_add(&b, &c, 1); } while (v);
        mt_buf_add(&b, dst, n);
        op = 0, mt_buf_add(&b, &op, 1);
        CHECK(!mt_patch_check((uint8_t *)b.p, b.n, &why));
        CHECK(mt_patch_apply((uint8_t *)b.p, b.n, N, rd, &ms, out, &why, &refused) && refused && strstr(why, "refused"));
        free(why), why = NULL;
        CHECK(same_file(out, dst, n));   /* the earlier result is left alone */
        free(b.p);
    }
    /* a mod with patches/: applied once into the cache, laid over the game after its own files, reused at the next start */
    put("pmods/mods/pm/mod.toml", "id = \"pm\"\nversion = \"1.0.0\"\naffects = \"visual\"\n");
    put("pmods/mods/pm/assets/data/own.txt", "mine");
    {
        char *dir = wpath("pmods/mods/pm/patches/data");
        mt_mkdirs(dir);
        free(dir);
        char *to = wpath("pmods/mods/pm/patches/data/big.bin.mtpatch");
        CHECK(!mt_write_file(to, patch, pn));
        free(to);
    }
    g_game_file.d = src, g_game_file.n = N;
    char *pmods = wpath("pmods/mods");
    MtBackend be = {.size = sizeof be};
    be.game_version = "2.0.1", be.game_build_id = "76a489f3";
    be.game_has_file = t_game_has, be.game_file_size = t_game_size, be.game_read = t_game_read;
    MtOptions o = {pmods, NULL, NULL, NULL, 1, 0};
    for (int run = 0; run < 2; run++) {
        MtLoader *L = mt_loader_new(&o, &be);
        CHECK(!mt_loader_scan(L));
        const MtModInfo *i = info(L, "pm");
        CHECK(i && i->state == MT_STATE_OK && i->patches == 1 && (i->flags & MT_MOD_HAS_PATCHES));
        CHECK(mt_loader_overlay_count(L) == 1);
        CHECK(mt_loader_apply_patches(L) == 1);
        CHECK(mt_loader_overlay_count(L) == 2);
        CHECK(mt_ends_with(mt_loader_overlay_root(L, 0), "assets") && strstr(mt_loader_overlay_root(L, 1), "patched"));
        char *pf = mt_path_join(mt_loader_overlay_root(L, 1), "data/big.bin");
        CHECK(same_file(pf, dst, n));
        free(pf);
        mt_loader_free(L);
    }
    /* a refused patch turns its mod off, now and at the next start */
    {
        char *to = wpath("pmods/mods/pm/patches/data/big.bin.mtpatch");
        size_t bn = 96 + 1 + 3 + n + 1;
        uint8_t *bad = malloc(bn + 8);
        size_t k = 0;
        memcpy(bad, patch, 96), k = 96;
        bad[k++] = 2;
        uint64_t v = n;
        do { uint8_t c = (uint8_t)(v & 0x7f); v >>= 7; if (v) c |= 0x80; bad[k++] = c; } while (v);
        memcpy(bad + k, dst, n), k += n;
        bad[k++] = 0;
        CHECK(!mt_write_file(to, bad, k));
        MtLoader *L = mt_loader_new(&o, &be);
        CHECK(!mt_loader_scan(L));
        CHECK(mt_loader_apply_patches(L) == 0);
        const MtModInfo *i = info(L, "pm");
        CHECK(i && i->state == MT_STATE_ERROR && strstr(i->message, "refused"));
        CHECK(mt_loader_overlay_count(L) == 0);
        mt_loader_free(L);
        L = mt_loader_new(&o, &be);
        CHECK(!mt_loader_scan(L));
        CHECK((i = info(L, "pm")) && i->state == MT_STATE_ERROR && strstr(i->message, "refused"));
        mt_loader_free(L);
        free(bad), free(to);
    }
    free(src), free(dst), free(orig), free(changed), free(pp), free(out), free(patch), free(pmods);
}

static void test_account_config(void) {
    put("acc/mods/mod_a/mod.toml", "id = \"mod_a\"\nversion = \"1.0.0\"\n"
                                     "[[settings]]\nkey = \"flag\"\ntype = \"bool\"\ndefault = false\n"
                                     "[[settings]]\nkey = \"speed\"\ntype = \"number\"\nmin = 1\nmax = 10\nstep = 0.5\ndefault = 2\n"
                                     "[[settings]]\nkey = \"mode\"\ntype = \"choice\"\nchoices = [\"a\", \"b\"]\ndefault = \"a\"\n"
                                     "[[settings]]\nkey = \"note\"\ntype = \"text\"\ndefault = \"def\"\n"
                                     "[[settings]]\nkey = \"btn\"\ntype = \"action\"\nlabel = \"Act\"\n");
    put("acc/mods/mod_b/mod.toml", "id = \"mod_b\"\nversion = \"1.0.0\"\nenabled = false\n");
    put("acc/config/mod_a.toml", "speed = 5.0\nnote = \"global\"\n");
    char *mods = wpath("acc/mods");
    MtOptions o = {mods, NULL, NULL, NULL, 1, 0};
    const char *acct = "000102030405060708090a0b0c0d0e0f";

    MtLoader *L = mt_loader_new(&o, NULL);
    CHECK(mt_loader_set_config_account(NULL, acct) == MT_ERR);
    CHECK(mt_loader_set_config_account(L, "short") == MT_ERR);
    CHECK(mt_loader_set_config_account(L, "zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz") == MT_ERR);
    CHECK(mt_loader_set_config_account(L, "00000000000000000000000000000000") == MT_ERR);
    CHECK(mt_loader_set_config_account(L, "AABBCCDDEEFF00112233445566778899") == MT_OK);
    CHECK(mt_loader_set_config_account(L, acct) == MT_OK);
    CHECK(!mt_loader_scan(L));
    CHECK(mt_loader_set_config_account(L, NULL) == MT_ERR_STATE);

    int a = mt_loader_find(L, "mod_a"), b = mt_loader_find(L, "mod_b");
    const MtModInfo *ib = mt_loader_info(L, b);
    CHECK(a >= 0 && b >= 0 && ib && !ib->enabled && ib->state == MT_STATE_OFF);
    CHECK(fabs(mt_setting_get_number(L, a, 1) - 5.0) < 1e-9);
    CHECK(!mt_setting_is_overridden(L, a, 1));
    char v[64];
    CHECK(!mt_setting_get_text(L, a, 3, v, sizeof v));
    CHECKS(v, "global");

    /* sparse setting override and clear */
    CHECK(!mt_setting_set_number(L, a, 1, 8.0));
    CHECK(mt_setting_is_overridden(L, a, 1));
    char *ap = wpath("acc/config/accounts/000102030405060708090a0b0c0d0e0f/mod_a.toml"), *raw = mt_read_file(ap, NULL);
    CHECK(raw && strstr(raw, "speed = 8.0") && !strstr(raw, "note =") && !strstr(raw, "flag =") && !strstr(raw, "btn ="));
    free(raw);
    CHECK(!mt_setting_clear_override(L, a, 1));
    CHECK(!mt_setting_is_overridden(L, a, 1) && fabs(mt_setting_get_number(L, a, 1) - 5.0) < 1e-9);
    CHECK(!mt_setting_set_number(L, a, 0, 1));
    CHECK(!mt_setting_set_text(L, a, 2, "b"));

    /* per-account enabled override must not leak default_off globally */
    CHECK(mt_loader_global_enabled(L, "mod_b") == 0 && mt_loader_enabled_override(L, "mod_b") == -1);
    CHECK(!mt_loader_set_enabled(L, "mod_b", 1));
    CHECK(mt_loader_enabled_override(L, "mod_b") == 1 && (ib = mt_loader_info(L, b)) && ib->enabled);
    mt_loader_free(L);

    /* auto-selected via be.save_identity */
    g_save_id_ok = 1;
    MtBackend be = {.size = sizeof be};
    be.save_identity = t_save_identity;
    L = mt_loader_new(&o, &be);
    g_save_id_ok = 0;
    CHECK(!mt_loader_scan(L));
    a = mt_loader_find(L, "mod_a"), b = mt_loader_find(L, "mod_b");
    CHECK(fabs(mt_setting_get_number(L, a, 1) - 5.0) < 1e-9);
    mt_loader_free(L);

    /* profile 1 persists both setting and enabled overrides across scan */
    L = mt_loader_new(&o, NULL);
    CHECK(!mt_loader_set_config_account(L, acct) && !mt_loader_scan(L));
    a = mt_loader_find(L, "mod_a"), b = mt_loader_find(L, "mod_b");
    CHECK(mt_setting_get_number(L, a, 0) == 1 && mt_setting_get_number(L, a, 2) == 1);
    CHECK((ib = mt_loader_info(L, b)) && ib->enabled && ib->state == MT_STATE_OK);
    CHECK(!mt_loader_clear_enabled_override(L, "mod_b"));
    CHECK(mt_loader_enabled_override(L, "mod_b") == -1 && (ib = mt_loader_info(L, b)) && !ib->enabled);
    mt_loader_free(L);

    /* global context stayed clean */
    L = mt_loader_new(&o, NULL);
    CHECK(!mt_loader_scan(L));
    a = mt_loader_find(L, "mod_a"), b = mt_loader_find(L, "mod_b");
    CHECK(mt_setting_get_number(L, a, 0) == 0 && mt_setting_get_number(L, a, 2) == 0);
    CHECK((ib = mt_loader_info(L, b)) && !ib->enabled && ib->state == MT_STATE_OFF);
    mt_loader_free(L);

    /* invalid profile config file puts both mod_a and a required dependent in error, while corrupt .enabled.toml refuses writes */
    put("acc/mods/dep_a/mod.toml", "id = \"dep_a\"\nversion = \"1.0.0\"\n[[dependencies]]\nid = \"mod_a\"\nrequired = true\n");
    put("acc/config/accounts/000102030405060708090a0b0c0d0e0f/mod_a.toml", "speed = [broken\n");
    L = mt_loader_new(&o, NULL);
    CHECK(!mt_loader_set_config_account(L, acct) && !mt_loader_scan(L));
    CHECK((ib = mt_loader_info(L, mt_loader_find(L, "mod_a"))) && ib->state == MT_STATE_ERROR);
    CHECK((ib = mt_loader_info(L, mt_loader_find(L, "dep_a"))) && ib->state == MT_STATE_ERROR);
    CHECK(mt_setting_set_number(L, mt_loader_find(L, "mod_a"), 1, 3.0) == MT_ERR_STATE);
    mt_loader_free(L);

    put("acc/config/accounts/000102030405060708090a0b0c0d0e0f/mod_a.toml", "speed = 8.0\n");
    put("acc/config/accounts/000102030405060708090a0b0c0d0e0f/.enabled.toml", "[enabled]\nmod_a = \"bad\"\n");
    L = mt_loader_new(&o, NULL);
    CHECK(!mt_loader_set_config_account(L, acct) && !mt_loader_scan(L));
    CHECK((ib = mt_loader_info(L, mt_loader_find(L, "mod_a"))) && ib->state == MT_STATE_ERROR);
    CHECK(mt_loader_set_enabled(L, "mod_a", 0) == MT_ERR_STATE);
    mt_loader_free(L);

    CHECK(mt_host_abi_version() == MT_HOST_ABI_VERSION);
    CHECK(mt_sdk_api_version() == MT_API_VERSION);
    CHECKS(mt_core_version(), MT_CORE_VERSION);
    free(ap), free(mods);
}

int main(void) {
    char *cwd = mt_path_abs(".");
    W = mt_path_join(cwd, "test-work");
    free(cwd);
    mt_remove_tree(W);
    mt_mkdirs(W);
    test_toml();
    test_mapping_300();
    test_game_aliases();
    test_numbers_ignore_locale();
    test_versions();
    test_packages();
    test_manifest();
    test_png();
    test_resolve();
    test_default_off();
    test_conflicts();
    test_config();
    test_account_config();
    test_runtime();
    test_hold();
    test_patches();
    printf("modtopia core: %d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
