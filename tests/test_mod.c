/* A code mod for the core's tests: every kind of hook, events, settings and guest calls, against the test's stand-in host. MIT. */
#include <modtopia/modtopia.h>

#include <stdint.h>
#include <string.h>

MT_DECLARE_MOD()

static const MtHost *H;
static MtMod *M;
static int g_frames, g_areas, g_last_area, g_saves, g_config_calls, g_custom;

static int take_over(MtHookCtx *c, void *u) {   /* x0 doubled; handled when x1 is 7 */
    H->reg_set(c, MT_REG_X0, H->reg_get(c, MT_REG_X0) * 2);
    return H->reg_get(c, 1) == 7 ? MT_HANDLED : MT_CONTINUE;
}
static int observe(MtHookCtx *c, void *u) {   /* writes are refused; the result is ignored */
    return H->reg_set(c, MT_REG_X0, 99) == MT_ERR_STATE ? MT_HANDLED : MT_CONTINUE;
}
static int replace(MtHookCtx *c, void *u) {   /* the original's answer + 1 */
    if (H->call_original(c) != MT_OK) return MT_CONTINUE;
    H->reg_set(c, MT_REG_X0, H->reg_get(c, MT_REG_X0) + 1);
    return MT_HANDLED;
}
static int on_frame(MtMod *m, const MtEvent *e, void *u) { g_frames++; return MT_EVENT_CONTINUE; }
static int on_area(MtMod *m, const MtEvent *e, void *u) { g_areas++; g_last_area = ((const MtAreaData *)e->data)->area; return MT_EVENT_CONTINUE; }
static int on_save(MtMod *m, const MtEvent *e, void *u) { g_saves++; return MT_EVENT_CONTINUE; }
static int on_custom(MtMod *m, const MtEvent *e, void *u) { g_custom += *(const int *)e->data; return MT_CANCEL; }
static void on_config(MtMod *m, const char *key, void *u) { g_config_calls++; }

static int g_net_status = -1, g_net_len = -1, g_net_calls;
static void on_net(MtMod *m, int status, const char *body, size_t n, void *u) { g_net_status = status, g_net_len = (int)n + (body[n] == 0 ? 0 : 1000), g_net_calls++; }

static int g_clicks, g_click_x;
static int on_pointer(MtMod *m, const MtEvent *e, void *u) {   /* a left press in the left 100 pixels is this mod's */
    const MtPointerData *d = e->data;
    g_clicks++, g_click_x = (int)d->x;
    return d->button == MT_POINTER_LEFT && d->down && d->x < 100 ? MT_CANCEL : MT_EVENT_CONTINUE;
}

static int g_link_on, g_link_off, g_deferred, g_answers, g_answer_ok = -1;
static char g_answer[64];
static const int g_service = 77;
static int on_link(MtMod *m, const MtEvent *e, void *u) { if (u) g_link_on++; else g_link_off++; return MT_EVENT_CONTINUE; }
static void later(MtMod *m, void *u) { g_deferred += (int)(intptr_t)u; }
static void on_answer(MtMod *m, int ok, const char *text, void *u) { g_answers++, g_answer_ok = ok, snprintf(g_answer, sizeof g_answer, "%s", text); }

static char g_png_path[1024];
MT_EXPORT void test_png_path(const char *p) { snprintf(g_png_path, sizeof g_png_path, "%s", p); }

MT_EXPORT int test_counts(int what) {
    switch (what) {
    case 0: return g_frames;
    case 1: return g_areas;
    case 2: return g_last_area;
    case 3: return g_saves;
    case 4: return g_config_calls;
    case 5: return g_custom;
    case 6: { int v = 21; return H->post(M, "test_mod:ping", &v, sizeof v, 1); }
    case 7: { int v = 1; return H->post(M, "Elsewhere", &v, sizeof v, 0); }
    case 8: return (int)H->config_number(M, "speed") * 10;
    case 9: { uint32_t w = 0; return H->mem_read(H->resolve(M, "main+0x100"), &w, 4) == MT_OK ? (int)w : -1; }
    case 10: { MtCall c = {.x = {5, 6}}; return H->call_guest(0x7100000200, &c) == MT_OK ? (int)c.x[0] : -1; }
    /* API 0.2 */
    case 20: return MT_HOST_HAS(H, color_matrix) ? H->notify(M, "hello player", 2) : -1;
    case 21: { MtPad p = {MT_PAD_A, 1000, 0, 0, 0}; return H->pad_hold(M, 0, &p); }
    case 22: return H->pad_hold(M, 0, NULL);
    case 23: { float m[12] = {0.5f, 0, 0, 0, 0, 0.5f, 0, 0, 0, 0, 0.5f, 0.1f}; return H->color_matrix(M, m); }
    case 24: return H->color_matrix(M, NULL);
    case 25: { char out[600]; return H->screenshot(M, "photos/a.png", out, sizeof out) == MT_OK && strstr(out, "screenshots") ? 1 : 0; }
    case 26: return H->data_dir(M) && strstr(H->data_dir(M), "test_mod") ? 1 : 0;
    case 27: return H->key_down(M, "F2");
    case 28: { MtPad p; return H->pad_read(M, 1, &p) == MT_OK ? (int)p.buttons : -1; }
    /* API 0.3 */
    case 30: { MtPad p = {MT_PAD_LSTICK, 0, 1, 0, 0}; return MT_HOST_HAS(H, ui_visible) ? H->pad_block(M, 0, &p) : -1; }
    case 31: return H->pad_block(M, 0, NULL);
    case 32: return H->ui_visible(M, 0);
    case 33: return H->ui_visible(M, 1);
    /* API 0.4 */
    case 40: return MT_HOST_HAS(H, net_request) ? H->net_request(M, "POST", "https://stats.example.org/api/report", "{\"a\":1}", on_net, NULL) : -1;
    case 41: return H->net_request(M, "GET", "https://elsewhere.example.org/", NULL, on_net, NULL);
    case 42: return H->net_request(M, "GET", "http://stats.example.org/plain", NULL, on_net, NULL);
    case 43: return g_net_status;
    case 44: return g_net_len;
    case 45: return g_net_calls;
    /* API 0.5 */
    case 50: { int16_t pcm[8] = {1, 2, 3, 4, 5, 6, 7, 8}; return MT_HOST_HAS(H, audio_clear) ? H->audio_write(M, pcm, 4) : -1; }
    case 51: return H->audio_queued(M);
    case 52: return H->audio_clear(M);
    /* API 0.6 */
    case 60: return MT_HOST_HAS(H, notify_image) ? H->notify_image(M, "with a picture", 2, g_png_path) : -1;
    case 61: return H->notify_image(M, "no such file", 2, "nowhere/none.png");
    /* API 0.9 */
    case 70: {   /* game memory of its own: zeroed, written and read back; the answer is its place in "main" */
        uint64_t a = MT_HOST_HAS(H, request_quit) ? H->guest_alloc(M, 24) : 0;
        char in[24] = "a text for the game", out[24] = "";
        uint64_t first = 1;
        if (!a || H->mem_read(a, &first, 8) != MT_OK || first) return -1;
        return H->mem_write(a, in, sizeof in) == MT_OK && H->mem_read(a, out, sizeof out) == MT_OK && !strcmp(in, out) ? (int)(a & 0xfff) : -2;
    }
    case 71: return H->guest_alloc(M, (1u << 20) + 1) == 0 && H->guest_alloc(M, 0) == 0;
    case 72: return H->guest_alloc(M, 1) ? 1 : 0;
    case 73: return H->request_quit(M, 1);
    case 74: return g_clicks;
    case 75: return g_click_x;
    /* API 0.10 */
    case 80: return MT_HOST_HAS(H, draw_text) ? H->config_set(M, "speed", "9") : -1;   /* clamped to 5; this mod's callback stays quiet */
    case 81: return H->config_set(M, "nope", "1") == MT_ERR_UNKNOWN && H->config_set(M, "speed", "fast") == MT_ERR_UNKNOWN && H->config_set(M, "go", "1") == MT_ERR_STATE;
    case 82: { const char *names[] = {"Apple", "Berry", "Leaf"}; return H->config_set_choices(M, "item", names, 3); }
    case 83: return H->config_set(M, "item", "Leaf") == MT_OK && !strcmp(H->config_string(M, "item"), "Leaf");
    case 84: { const char *names[] = {"Leaf", "Stone"}; return H->config_set_choices(M, "item", names, 2) == MT_OK && !strcmp(H->config_string(M, "item"), "Leaf"); }
    case 85: { const char *twice[] = {"a", "a"}; return H->config_set_choices(M, "item", twice, 2) == MT_ERR && H->config_set_choices(M, "item", twice, 0) == MT_ERR
                                                     && H->config_set_choices(M, "speed", twice, 1) == MT_ERR_UNKNOWN; }
    case 86: return H->draw_line(M, 0, 0, 100, 100, 2, 0xff0000ffu) == MT_OK && H->draw_rect(M, 10, 20, 30, 40, 0x00ff0080u) == MT_OK
                    && H->draw_text(M, 5, 6, 24, 0xffffffffu, "42 m") == MT_OK;
    case 87: return H->draw_rect(M, 0, 0, 0, 5, 1) == MT_ERR && H->draw_line(M, 0, 0, 1, 1, 0, 1) == MT_ERR && H->draw_text(M, 0, 0, 24, 1, NULL) == MT_ERR;
    case 88: { int ok = 0; for (int i = 0; i < 2100; i++) ok += H->draw_rect(M, 0, 0, 1, 1, 1) == MT_OK; return ok; }
    /* API 0.11 */
    case 90: return MT_HOST_HAS(H, ask_confirm) ? H->provide(M, "calc", &g_service) : -1;
    case 91: { const int *p = H->find(M, "test_mod:calc"); return p ? *p : -1; }
    case 92: return H->provide(M, "calc", &g_service) == MT_ERR_STATE && H->provide(M, "a:b", &g_service) == MT_ERR && !H->find(M, "test_mod:nope") && !H->find(M, "other:calc");
    case 93: return H->defer(M, later, (void *)(intptr_t)5) == MT_OK && H->defer(M, later, (void *)(intptr_t)20) == MT_OK;
    case 94: return g_deferred;
    case 95: { uint64_t a = H->time_ns(), b = H->time_ns(); return a > 0 && b >= a; }
    case 96: { MtPointer p; return H->pointer_read(M, &p) == MT_OK && p.x == 100 && p.y == 200 && p.buttons == 1u << MT_POINTER_RIGHT && p.inside ? (int)p.wheel : -1; }
    case 97: return H->ask_text(M, "Search", "ber", 32, on_answer, 0);
    case 98: return H->ask_confirm(M, "Set the stack to 99?", on_answer, 0);
    case 99: return g_answers * 10 + g_answer_ok;
    case 100: return !strcmp(g_answer, "berry");
    case 101: return H->ask_text(M, "", NULL, 32, on_answer, 0) == MT_ERR && H->ask_text(M, "Search", NULL, 5000, on_answer, 0) == MT_ERR;
    case 102: return g_link_on * 10 + g_link_off;
    /* API 0.12 */
    case 103: {
        MtSaveIdentity id;
        memset(&id, 0xaa, sizeof id);
        int ok = MT_HOST_HAS(H, save_identity) && H->save_identity(M, NULL) == MT_ERR && H->save_identity(M, &id) == MT_OK;
        return ok && id.title_id == 0x0100123456789abcull && id.account_id[0] == 0xde && id.account_id[15] == 0xef;
    }
    case 104: {
        MtSaveIdentity id;
        memset(&id, 0x55, sizeof id);
        int r = H->save_identity(M, &id);
        int zero = id.title_id == 0;
        for (int k = 0; k < 16; k++) zero &= id.account_id[k] == 0;
        return r == MT_ERR_STATE && zero;
    }
    default: return -1;
    }
}

/* the entry of the hold tests' mods: one observe handler at the point called "pt" */
MT_EXPORT int quiet_start(const MtHost *host, MtMod *mod) {
    return host->hook(mod, "pt", observe, 0);
}
MT_EXPORT int start_here(const MtHost *host, MtMod *mod) {
    H = host;
    M = mod;
    if (host->hook(mod, "take", take_over, 0) || host->hook(mod, "watch", observe, 0) || host->hook(mod, "swap", replace, 0)) return 5;
    if (host->hook(mod, "nope", observe, 0) != MT_ERR_UNKNOWN) return 6;
    host->subscribe(mod, "FrameStart", MT_PRIORITY_NORMAL, on_frame, 0);
    host->subscribe(mod, "AreaEntered", MT_PRIORITY_NORMAL, on_area, 0);
    host->subscribe(mod, "SaveLoaded", MT_PRIORITY_NORMAL, on_save, 0);
    host->subscribe(mod, "test_mod:ping", MT_PRIORITY_HIGH, on_custom, 0);
    host->subscribe(mod, "PointerClick", MT_PRIORITY_NORMAL, on_pointer, 0);
    host->subscribe(mod, "LinkPlayStarted", MT_PRIORITY_NORMAL, on_link, (void *)1);
    host->subscribe(mod, "LinkPlayEnded", MT_PRIORITY_NORMAL, on_link, 0);
    host->on_config_changed(mod, on_config, 0);
    return MT_OK;
}
