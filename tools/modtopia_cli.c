/* modtopia: the loader core on the command line, for launchers, builders and mod authors. MIT.
 *
 *   modtopia list    <mods dir> [--game V] [--build-id ID] [--mappings DIR] [--json] [--allowed-code-only]
 *                    --allowed-code-only: shows what a host that holds code the player has not allowed would run (those mods: "held")
 *   modtopia plan    <mods dir> --game V [--build-id ID] [--mappings DIR] [--out hooks.tsv] [--json plan.json]
 *                    the hook points the recompiler builds in, and their hash (printed: "hash <hex>", empty when there are none)
 *   modtopia enable  <mods dir> <id> [--instead]   modtopia disable <mods dir> <id>
 *                    a mod that conflicts with one that is on is refused; --instead switches those off first
 *   modtopia move    <mods dir> <id> up|down
 *   modtopia affects <mods dir> <id> all|host|client|gameplay|visual|auto   what a LayeredFS mod counts as for Link Play
 *   modtopia trust   <mods dir> [--game V] [--only <id>]  every code mod found now counts as allowed; --only: that one mod alone
 *   modtopia version                        "modtopia <the loader's version>" (0.6.1 is the first with it and with trust --only)
 *   modtopia check   <package or folder>    is it a valid mod? (what a host would say about it)
 *   modtopia pack    <folder> <out.pkmod>   a package from a mod folder (mod.toml at its top)
 *   modtopia diff    <original> <changed> <out.mtpatch>   a patch for patches/ (made from your own game files; it holds only the change)
 *   modtopia patch   <original> <in.mtpatch> <out>        applies one, as a host does (the same checks)
 *
 * Exit codes: 0 fine, 1 a problem with the mods (printed), 2 a usage error. */
#include "../core/src/mt_internal.h"
#include "../core/src/mt_manifest.h"
#include "../core/src/mt_patch.h"

static void usage(void) {
    fputs("usage: modtopia list|plan|enable|disable|move|affects|trust <mods dir> ...\n"
          "       modtopia trust <mods dir> --only <mod id>\n"
          "       modtopia version\n"
          "       modtopia check <package or folder>\n"
          "       modtopia pack <folder> <out.pkmod>\n"
          "       modtopia diff <original> <changed> <out.mtpatch>\n"
          "       modtopia patch <original> <in.mtpatch> <out>\n"
          "(see the top of tools/modtopia_cli.c)\n",
          stderr);
}

static void json_str(MtBuf *b, const char *s) {
    mt_buf_str(b, "\"");
    for (; s && *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') mt_buf_fmt(b, "\\%c", c);
        else if (c < 0x20) mt_buf_fmt(b, "\\u%04x", c);
        else mt_buf_add(b, s, 1);
    }
    mt_buf_str(b, "\"");
}
static const char *state_name(int s) { return s == MT_STATE_OK ? "ok" : s == MT_STATE_OFF ? "off" : "error"; }

static const char *scope_name(int s) { return s == MT_SCOPE_HOST ? "host" : s == MT_SCOPE_CLIENT ? "client" : "all"; }

static void json_tags(MtBuf *b, const char *tags) {
    mt_buf_str(b, "[");
    int first = 1;
    for (const char *p = tags; p && *p;) {
        while (*p == ' ' || *p == ',') p++;
        if (!*p) break;
        const char *q = strchr(p, ',');
        size_t n = q ? (size_t)(q - p) : strlen(p);
        while (n && p[n - 1] == ' ') n--;
        char *tag = mt_strndup(p, n);
        mt_buf_str(b, first ? "" : ", ");
        json_str(b, tag);
        free(tag);
        first = 0;
        p = q ? q + 1 : p + strlen(p);
    }
    mt_buf_str(b, "]");
}

static char *plan_json(MtLoader *L, const char *game) {
    MtBuf b = {0};
    mt_buf_str(&b, "{\n  \"loader\": \"" MT_CORE_VERSION "\",\n  \"game\": ");
    json_str(&b, game ? game : "");
    mt_buf_fmt(&b, ",\n  \"hash\": \"%s\",\n  \"points\": %d,\n  \"mods\": [", mt_plan_hash(L), mt_plan_count(L));
    for (int i = 0; i < mt_loader_count(L); i++) {
        const MtModInfo *m = mt_loader_info(L, i);
        mt_buf_str(&b, i ? ",\n    {" : "\n    {");
        mt_buf_str(&b, "\"id\": "), json_str(&b, m->id);
        mt_buf_str(&b, ", \"name\": "), json_str(&b, m->name);
        mt_buf_str(&b, ", \"version\": "), json_str(&b, m->version);
        mt_buf_str(&b, ", \"authors\": "), json_str(&b, m->authors);
        mt_buf_str(&b, ", \"source\": "), json_str(&b, m->source);
        mt_buf_fmt(&b, ", \"state\": \"%s\", \"enabled\": %s, \"order\": %d", state_name(m->state), m->enabled ? "true" : "false", m->load_index);
        mt_buf_fmt(&b, ", \"kind_guessed\": %s", m->flags & MT_MOD_KIND_GUESSED ? "true" : "false");
        mt_buf_fmt(&b, ", \"scope\": \"%s\"", scope_name(m->scope));
        mt_buf_str(&b, ", \"tags\": "), json_tags(&b, m->tags);
        mt_buf_str(&b, ", \"conflicts\": "), json_tags(&b, m->conflicts);
        {
            int k = (m->flags & MT_MOD_BLOCKED) ? mt_loader_blocker(L, m->id) : -1;
            mt_buf_str(&b, ", \"blocked_by\": ");
            if (k >= 0) json_str(&b, mt_loader_info(L, k)->id);
            else mt_buf_str(&b, "null");
        }
        mt_buf_fmt(&b, ", \"code\": %s, \"data\": %s, \"layeredfs\": %s, \"gameplay\": %s, \"host_only\": %s, \"local\": %s, \"new_code\": %s, \"held\": %s, \"hook_points\": %d",
                   m->flags & MT_MOD_HAS_CODE ? "true" : "false", m->flags & MT_MOD_HAS_DATA ? "true" : "false", m->flags & MT_MOD_LAYEREDFS ? "true" : "false",
                   m->flags & MT_MOD_GAMEPLAY ? "true" : "false", m->flags & MT_MOD_HOST_ONLY ? "true" : "false", m->flags & MT_MOD_LOCAL ? "true" : "false",
                   m->flags & MT_MOD_NEW_CODE ? "true" : "false", m->flags & MT_MOD_HELD ? "true" : "false", m->hook_points);
        mt_buf_str(&b, ", \"sha256\": "), json_str(&b, m->sha256);
        mt_buf_str(&b, ", \"message\": "), json_str(&b, m->message);
        mt_buf_str(&b, "}");
    }
    mt_buf_str(&b, "\n  ],\n  \"overlay\": [");
    for (int i = 0; i < mt_loader_overlay_count(L); i++) {
        mt_buf_str(&b, i ? ", " : "");
        json_str(&b, mt_loader_overlay_root(L, i));
    }
    mt_buf_str(&b, "],\n  \"gameplay\": [");
    for (int i = 0, k = 0; i < mt_loader_count(L); i++) {
        const MtModInfo *m = mt_loader_info(L, i);
        if (m->state != MT_STATE_OK || !(m->flags & MT_MOD_GAMEPLAY)) continue;
        char *s = mt_fmt("%s@%s", m->id, m->version);
        mt_buf_str(&b, k++ ? ", " : "");
        json_str(&b, s);
        free(s);
    }
    mt_buf_str(&b, "],\n  \"host_only\": [");
    for (int i = 0, k = 0; i < mt_loader_count(L); i++) {
        const MtModInfo *m = mt_loader_info(L, i);
        if (m->state != MT_STATE_OK || !(m->flags & MT_MOD_HOST_ONLY)) continue;
        char *s = mt_fmt("%s@%s", m->id, m->version);
        mt_buf_str(&b, k++ ? ", " : "");
        json_str(&b, s);
        free(s);
    }
    mt_buf_str(&b, "]\n}\n");
    return mt_buf_take(&b);
}

static void print_list(MtLoader *L) {
    int n = mt_loader_count(L);
    if (!n) { puts("no mods"); return; }
    for (int i = 0; i < n; i++) {
        const MtModInfo *m = mt_loader_info(L, i);
        const char *sc = m->flags & MT_MOD_GAMEPLAY ? "[gameplay] " : m->flags & MT_MOD_HOST_ONLY ? "[host] " : m->flags & MT_MOD_LOCAL ? "[local] " : "[visual] ";
        printf("%-6s %-24s %-10s %s%s%s%s%s%s%s%s%s%s\n", state_name(m->state), m->id, m->version, m->flags & MT_MOD_HAS_CODE ? "[code] " : "",
               m->flags & MT_MOD_HAS_DATA ? "[data] " : "", m->flags & MT_MOD_LAYEREDFS ? "[LayeredFS] " : "", sc,
               m->flags & MT_MOD_KIND_GUESSED ? "(guessed) " : "", m->flags & MT_MOD_NEW_CODE ? "[new code] " : "", m->flags & MT_MOD_HELD ? "[held] " : "",
               m->flags & MT_MOD_BLOCKED ? "[blocked] " : "", m->tags && m->tags[0] ? "tags: " : "", m->tags ? m->tags : "");
        if (m->message[0]) printf("       %s\n", m->message);
    }
}

/* ---------------------------------------------------------------- pack: a stored (uncompressed) zip */
typedef struct { MtBuf data, dir; int n; const char *root; int bad; } packer;
static void put16(MtBuf *b, uint32_t v) { uint8_t x[2] = {(uint8_t)v, (uint8_t)(v >> 8)}; mt_buf_add(b, x, 2); }
static void put32(MtBuf *b, uint32_t v) { put16(b, v & 0xffff); put16(b, v >> 16); }
static void pack_file(void *u, const char *rel) {
    packer *p = u;
    if (rel[0] == '.' || strstr(rel, "/.")) return;   /* hidden files and folders stay out */
    char *full = mt_path_join(p->root, rel);
    size_t n;
    char *d = mt_read_file(full, &n);
    free(full);
    if (!d || n > 0x7fffffff) { fprintf(stderr, "modtopia: cannot read %s\n", rel); p->bad = 1; free(d); return; }
    uint32_t crc = mt_crc32(0, d, n), off = (uint32_t)p->data.n, nl = (uint32_t)strlen(rel);
    put32(&p->data, 0x04034b50), put16(&p->data, 20), put16(&p->data, 0x0800), put16(&p->data, 0), put16(&p->data, 0), put16(&p->data, 0x21);
    put32(&p->data, crc), put32(&p->data, (uint32_t)n), put32(&p->data, (uint32_t)n), put16(&p->data, nl), put16(&p->data, 0);
    mt_buf_add(&p->data, rel, nl);
    mt_buf_add(&p->data, d, n);
    put32(&p->dir, 0x02014b50), put16(&p->dir, 20), put16(&p->dir, 20), put16(&p->dir, 0x0800), put16(&p->dir, 0), put16(&p->dir, 0), put16(&p->dir, 0x21);
    put32(&p->dir, crc), put32(&p->dir, (uint32_t)n), put32(&p->dir, (uint32_t)n), put16(&p->dir, nl), put16(&p->dir, 0), put16(&p->dir, 0);
    put16(&p->dir, 0), put16(&p->dir, 0), put32(&p->dir, 0), put32(&p->dir, off);
    mt_buf_add(&p->dir, rel, nl);
    p->n++;
    free(d);
}
static int cmd_pack(const char *dir, const char *out) {
    char *mt = mt_path_join(dir, "mod.toml");
    char *text = mt_read_file(mt, NULL);
    free(mt);
    MtManifest m;
    char err[400];
    if (!text || mt_manifest_parse(text, &m, err, sizeof err)) {
        fprintf(stderr, "modtopia: %s\n", text ? err : "no mod.toml in that folder");
        free(text);
        return 1;
    }
    free(text);
    packer p = {{0}, {0}, 0, dir, 0};
    mt_walk_files(dir, pack_file, &p);
    if (p.bad || p.n > 0xfffe) { mt_manifest_free(&m); return 1; }
    uint32_t cd = (uint32_t)p.data.n;
    mt_buf_add(&p.data, p.dir.p ? p.dir.p : "", p.dir.n);
    put32(&p.data, 0x06054b50), put16(&p.data, 0), put16(&p.data, 0), put16(&p.data, (uint32_t)p.n), put16(&p.data, (uint32_t)p.n);
    put32(&p.data, (uint32_t)p.dir.n), put32(&p.data, cd), put16(&p.data, 0);
    int rc = mt_write_file(out, p.data.p, p.data.n);
    char sha[65];
    mt_sha256_hex(p.data.p, p.data.n, sha);
    if (!rc) printf("%s %s: %d files, %zu bytes, sha256 %s\n", m.id, m.version, p.n, p.data.n, sha);
    else fprintf(stderr, "modtopia: cannot write %s\n", out);
    free(p.data.p), free(p.dir.p);
    mt_manifest_free(&m);
    return rc ? 1 : 0;
}

/* ---------------------------------------------------------------- check: one package or folder, as a host would see it */
/* ---------------------------------------------------------------- patches */
static int seek_to(FILE *f, uint64_t off) {
#ifdef _WIN32
    return _fseeki64(f, (long long)off, SEEK_SET);
#else
    return fseeko(f, (off_t)off, SEEK_SET);
#endif
}
static int64_t read_at(void *ctx, uint64_t off, void *buf, uint64_t n) {
    if (seek_to(ctx, off)) return -1;
    return (int64_t)fread(buf, 1, (size_t)n, ctx);
}
static int cmd_diff(const char *orig, const char *changed, const char *out) {
    char *why = NULL;
    MtPatchStats st;
    if (mt_patch_make(orig, changed, out, &why, &st)) { fprintf(stderr, "modtopia: %s\n", why); free(why); return 1; }
    printf("%s: %llu bytes: %llu new, %llu copied from the original, %llu repeated, in %d operations\n", out, (unsigned long long)st.size,
           (unsigned long long)st.added, (unsigned long long)st.copied, (unsigned long long)st.filled, st.ops);
    return 0;
}
static int cmd_patch(const char *orig, const char *patch, const char *out) {
    size_t n = 0;
    uint64_t size = 0;
    int64_t mtime = 0;
    char *p = mt_read_file(patch, &n), *why = NULL;
    FILE *f = mt_fopen(orig, "rb");
    int refused = 0, rc = 1;
    if (!p || !f || mt_file_info(orig, &size, &mtime)) fprintf(stderr, "modtopia: cannot read %s\n", !p ? patch : orig);
    else if (mt_patch_apply((const uint8_t *)p, n, size, read_at, f, out, &why, &refused)) fprintf(stderr, "modtopia: %s\n", why);
    else printf("%s: patched\n", out), rc = 0;
    if (f) fclose(f);
    free(p), free(why);
    return rc;
}
typedef struct { const char *root; int n, bad; } patch_count;
static void check_patch(void *u, const char *rel) {
    patch_count *c = u;
    if (!mt_ends_with(rel, ".mtpatch")) return;
    char *p = mt_path_join(c->root, rel), *why = NULL;
    size_t n = 0;
    char *d = mt_read_file(p, &n);
    c->n++;
    if (!d || mt_patch_check((const uint8_t *)d, n, &why)) printf("  PROBLEM: %s: %s\n", rel, why ? why : "cannot read it"), c->bad++;
    free(d), free(p), free(why);
}
/* the patches/ in a mod folder (an unpacked package: the folder that has mod.toml, at its top or one level down) */
static int check_patches(const char *dir) {
    char *pd = mt_path_join(dir, "patches");
    patch_count c = {pd, 0, 0};
    if (mt_is_dir(pd)) mt_walk_files(pd, check_patch, &c);
    if (c.n) printf("  %d patch%s for the player's own game files%s\n", c.n, c.n == 1 ? "" : "es", c.bad ? "" : ", all well formed");
    free(pd);
    return c.bad;
}
static int find_unpacked(void *u, const char *name, int is_dir) {
    char **found = u;
    if (is_dir && !*found && strcmp(name, "patched")) *found = mt_strdup(name);
    return 0;
}

static int cmd_check(const char *path) {
    char tmp[600];
    snprintf(tmp, sizeof tmp, "%s.modtopia-check", path);
    mt_remove_tree(tmp);
    mt_mkdirs(tmp);
    char *mods = mt_path_join(tmp, "mods");
    mt_mkdirs(mods);
    int rc = 1;
    MtLoader *L = NULL;
    if (mt_is_dir(path)) {
        char *mt = mt_path_join(path, "mod.toml");
        char *text = mt_read_file(mt, NULL);
        free(mt);
        MtManifest m;
        char err[400];
        if (!text) printf("%s: no mod.toml: a host treats it as a folder of game files (LayeredFS)\n", path), rc = 0;
        else if (mt_manifest_parse(text, &m, err, sizeof err)) printf("%s: %s\n", path, err);
        else {
            printf("%s %s (%s): mod.toml is valid; affects %s; scope %s; %d dependencies, %d settings, hook points for %d game versions\n", m.id, m.version, m.name,
                   m.host_only ? "host only" : m.gameplay ? "gameplay" : m.local ? "local (only for the player who has it)" : "visuals only",
                   scope_name(m.scope), m.ndeps, m.nsettings, m.nhooks);
            if (m.tags.n) {
                printf("  tags:");
                for (int i = 0; i < m.tags.n; i++) printf("%s %s", i ? "," : "", m.tags.v[i]);
                putchar('\n');
            }
            for (int i = 0; i < m.unknown_tags.n; i++) printf("  warning: unknown tag '%s' (kept; update Modtopia for newer tags)\n", m.unknown_tags.v[i]);
            if (m.default_off) puts("  off until the player switches it on (enabled = false)");
            for (int i = 0; i < m.nsettings; i++)
                if (m.settings[i].info.hidden) printf("  setting %s is hidden from menus\n", m.settings[i].info.key);
            for (int i = 0; i < m.nhooks; i++) printf("  %s: %d hook points\n", m.hooks[i].game, m.hooks[i].n);
            for (int i = 0; i < m.network.n; i++) printf("  may reach %s\n", m.network.v[i]);
            for (int i = 0; i < m.conflicts.n; i++) printf("  cannot run with %s\n", m.conflicts.v[i]);
            mt_manifest_free(&m);
            rc = check_patches(path) ? 1 : 0;
        }
        free(text);
    } else {
        MtOptions o = {mods, NULL, NULL, NULL, 1, 0};
        char *copy = mt_path_join(mods, mt_path_base(path));
        size_t n;
        char *d = mt_read_file(path, &n);
        if (!d || mt_write_file(copy, d, n)) printf("%s: cannot read it\n", path);
        else {
            L = mt_loader_new(&o, NULL);
            mt_loader_scan(L);
            const MtModInfo *m = mt_loader_count(L) ? mt_loader_info(L, 0) : NULL;
            if (!m) printf("%s: not a mod package\n", path);
            else {
                printf("%s %s (%s): %s%s%s\n  sha256 %s\n", m->id, m->version, m->name, m->state == MT_STATE_ERROR ? "PROBLEM: " : "valid",
                       m->state == MT_STATE_ERROR ? m->message : "", m->flags & MT_MOD_LAYEREDFS ? " (a LayeredFS data package)" : "", m->sha256);
                rc = m->state == MT_STATE_ERROR;
                if (m->patches) {   /* the unpacked copy in mods/.modtopia */
                    char *cache = mt_path_join(mods, ".modtopia"), *name = NULL;
                    mt_list_dir(cache, find_unpacked, &name);
                    if (name) {
                        char *top = mt_path_join(cache, name), *toml = mt_path_join(top, "mod.toml");
                        char *inner = NULL;
                        if (!mt_is_file(toml)) mt_list_dir(top, find_unpacked, &inner);
                        char *dir = inner ? mt_path_join(top, inner) : mt_strdup(top);
                        rc |= check_patches(dir);
                        free(top), free(toml), free(inner), free(dir);
                    }
                    free(cache), free(name);
                }
            }
        }
        free(d);
        free(copy);
    }
    mt_loader_free(L);
    free(mods);
    mt_remove_tree(tmp);
    return rc;
}

int main(int argc, char **argv) {
    /* "modtopia version": the loader's version on one line, for a program that must know what this tool can do before it calls it
       (a tool from before 0.6.1 answers with its usage and exit code 2, and has no "trust --only") */
    if (argc == 2 && !strcmp(argv[1], "version")) { printf("modtopia %s\n", MT_CORE_VERSION); return 0; }
    if (argc < 3) { usage(); return 2; }
    const char *cmd = argv[1];
    if (!strcmp(cmd, "pack")) {
        if (argc != 4) { usage(); return 2; }
        return cmd_pack(argv[2], argv[3]);
    }
    if (!strcmp(cmd, "check")) return cmd_check(argv[2]);
    if (!strcmp(cmd, "diff") || !strcmp(cmd, "patch")) {
        if (argc != 5) { usage(); return 2; }
        return !strcmp(cmd, "diff") ? cmd_diff(argv[2], argv[3], argv[4]) : cmd_patch(argv[2], argv[3], argv[4]);
    }
    const char *mods = argv[2], *game = NULL, *build = NULL, *maps = NULL, *out = NULL, *json = NULL, *id = NULL, *dir = NULL;
    int as_json = 0, held_only = 0, instead = 0;
    const char *only = NULL;
    for (int i = 3; i < argc; i++) {
        const char *a = argv[i];
        if (!strcmp(a, "--game") && i + 1 < argc) game = argv[++i];
        else if (!strcmp(a, "--build-id") && i + 1 < argc) build = argv[++i];
        else if (!strcmp(a, "--mappings") && i + 1 < argc) maps = argv[++i];
        else if (!strcmp(a, "--out") && i + 1 < argc) out = argv[++i];
        else if (!strcmp(a, "--json") && !strcmp(cmd, "list")) as_json = 1;
        else if (!strcmp(a, "--allowed-code-only") && !strcmp(cmd, "list")) held_only = 1;
        else if (!strcmp(a, "--json") && i + 1 < argc) json = argv[++i];
        else if (!strcmp(a, "--only") && i + 1 < argc && !strcmp(cmd, "trust")) only = argv[++i];
        else if (!strcmp(a, "--instead") && !strcmp(cmd, "enable")) instead = 1;
        else if (!id) id = a;
        else if (!dir) dir = a;
        else { usage(); return 2; }
    }
    MtBackend be = {.size = sizeof be};
    be.host_name = "modtopia (command line)";
    be.game_version = game;
    be.game_build_id = build;
    MtOptions o = {mods, NULL, NULL, maps, 1, held_only};
    MtLoader *L = mt_loader_new(&o, &be);
    int rc = 0;
    if (mt_loader_scan(L) && strcmp(cmd, "list") && strcmp(cmd, "plan")) { fprintf(stderr, "modtopia: no mods folder at %s\n", mods); mt_loader_free(L); return 1; }
    if (!strcmp(cmd, "list")) {
        if (as_json) { char *j = plan_json(L, game); fputs(j, stdout); free(j); }
        else print_list(L);
    } else if (!strcmp(cmd, "plan")) {
        if (!game) { fputs("modtopia plan: --game is needed (the hook points are per game version)\n", stderr); mt_loader_free(L); return 2; }
        if (out && mt_plan_write(L, out)) { fprintf(stderr, "modtopia: cannot write %s\n", out); rc = 1; }
        if (json) {
            char *j = plan_json(L, game);
            if (mt_write_file(json, j, strlen(j))) { fprintf(stderr, "modtopia: cannot write %s\n", json); rc = 1; }
            free(j);
        }
        printf("hash %s\npoints %d\n", mt_plan_hash(L), mt_plan_count(L));
        for (int i = 0; i < mt_loader_count(L); i++) {
            const MtModInfo *m = mt_loader_info(L, i);
            if (m->state == MT_STATE_ERROR) printf("problem %s: %s\n", m->id, m->message);
        }
    } else if (!strcmp(cmd, "enable") || !strcmp(cmd, "disable")) {
        if (!id) { usage(); rc = 2; }
        else if (mt_loader_find(L, id) < 0) { fprintf(stderr, "modtopia: no mod %s in %s\n", id, mods); rc = 1; }
        else if (!strcmp(cmd, "enable") && !instead && mt_loader_blocker(L, id) >= 0) {
            const MtModInfo *b = mt_loader_info(L, mt_loader_blocker(L, id));
            fprintf(stderr, "modtopia: %s is incompatible with %s (%s), which is on; enable %s --instead switches %s off first\n", id, b->name, b->id, id, b->id);
            rc = 1;
        } else rc = (instead ? mt_loader_enable_instead(L, id) : mt_loader_set_enabled(L, id, !strcmp(cmd, "enable"))) ? 1 : 0;
    } else if (!strcmp(cmd, "move")) {
        if (!id || !dir || (strcmp(dir, "up") && strcmp(dir, "down"))) { usage(); rc = 2; }
        else rc = mt_loader_move(L, id, !strcmp(dir, "up") ? -1 : 1) ? 1 : 0;
    } else if (!strcmp(cmd, "affects")) {
        if (!id || !dir || (strcmp(dir, "all") && strcmp(dir, "host") && strcmp(dir, "client") && strcmp(dir, "gameplay") && strcmp(dir, "visual") && strcmp(dir, "auto"))) { usage(); rc = 2; }
        else rc = mt_loader_set_affects(L, id, strcmp(dir, "auto") ? dir : NULL) ? 1 : 0;
    } else if (!strcmp(cmd, "trust")) {
        int r = only ? mt_loader_trust_mod(L, only) : mt_loader_trust_code(L);
        if (r == MT_ERR_UNKNOWN) fprintf(stderr, "modtopia: no mod %s with code in %s\n", only, mods);
        rc = r ? 1 : 0;
    } else {
        usage();
        rc = 2;
    }
    mt_loader_free(L);
    return rc;
}
