/* Hide HUD: a key (or a controller button) hides and shows everything the game draws over its 3D picture (API 0.3 ui_visible). MIT. */
#include <modtopia/modtopia.h>

#include <string.h>

MT_DECLARE_MOD()

static const MtHost *H;
static int g_hidden, g_key_was, g_btn_was;

static uint32_t chosen_button(MtMod *mod) {
    const char *b = H->config_string(mod, "button");
    return !strncmp(b, "Left", 4) ? MT_PAD_LSTICK : !strncmp(b, "Right", 5) ? MT_PAD_RSTICK : 0;
}
static int on_frame(MtMod *mod, const MtEvent *ev, void *user) {
    MtPad pad = {0};
    uint32_t btn = chosen_button(mod);
    int key = H->key_down(mod, H->config_string(mod, "key"));
    int held = btn && H->pad_read(mod, 0, &pad) == MT_OK && (pad.buttons & btn);
    if ((key && !g_key_was) || (held && !g_btn_was)) {
        g_hidden = !g_hidden;
        H->ui_visible(mod, !g_hidden);
        mt_logf(H, mod, MT_LOG_INFO, "the game's HUD, menus and text are %s", g_hidden ? "hidden" : "shown");
    }
    g_key_was = key, g_btn_was = held;
    return MT_EVENT_CONTINUE;
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host;
    if (!MT_HOST_HAS(host, ui_visible) || !host->ui_visible) {
        mt_logf(host, mod, MT_LOG_WARN, "this game build cannot hide the game's HUD (it needs Modtopia API 0.3)");
        return MT_ERR;
    }
    host->subscribe(mod, "FrameStart", MT_PRIORITY_NORMAL, on_frame, NULL);
    return MT_OK;
}
