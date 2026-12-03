/* Auto-Run: a tap on a button or a key holds the left stick forward (and B, to run) for player 1 until the next tap, a pull back on the
   stick, or X / Plus (a menu). The player's own stick still steers: held input is added to it (API 0.2 pad_hold, 0.3 pad_block). MIT. */
#include <modtopia/modtopia.h>

#include <string.h>

MT_DECLARE_MOD()

static const MtHost *H;
static int g_on, g_key_was, g_btn_was;
static uint32_t g_blocked;

static uint32_t chosen_button(MtMod *mod) {
    const char *b = H->config_string(mod, "button");
    return !strncmp(b, "Left", 4) ? MT_PAD_LSTICK : !strncmp(b, "Right", 5) ? MT_PAD_RSTICK : 0;
}
static void set(MtMod *mod, int on, const char *why) {
    if (on == g_on) return;
    g_on = on;
    if (on) {
        MtPad hold = {H->config_bool(mod, "run") ? MT_PAD_B : 0, 0, 32767, 0, 0};
        H->pad_hold(mod, 0, &hold);
    } else {
        H->pad_hold(mod, 0, NULL);
    }
    mt_logf(H, mod, MT_LOG_INFO, "auto-run %s%s%s", on ? "on" : "off", why ? ": " : "", why ? why : "");
    if (H->config_bool(mod, "notify")) H->notify(mod, on ? "Auto-run on" : "Auto-run off", 2);
}
static int on_frame(MtMod *mod, const MtEvent *ev, void *user) {
    MtPad pad = {0};
    uint32_t btn = chosen_button(mod);
    if (btn != g_blocked) {   /* the mod's button is taken from the game */
        MtPad mask = {btn, 0, 0, 0, 0};
        H->pad_block(mod, 0, btn ? &mask : NULL);
        g_blocked = btn;
    }
    if (H->pad_read(mod, 0, &pad) != MT_OK) return MT_EVENT_CONTINUE;
    int key = H->key_down(mod, H->config_string(mod, "key")), held = btn && (pad.buttons & btn);
    if ((key && !g_key_was) || (held && !g_btn_was)) set(mod, !g_on, NULL);
    else if (g_on && pad.ly < -16000) set(mod, 0, "the stick was pulled back");
    else if (g_on && (pad.buttons & (MT_PAD_X | MT_PAD_PLUS))) set(mod, 0, "a menu was opened");
    g_key_was = key, g_btn_was = held;
    return MT_EVENT_CONTINUE;
}
static int on_area(MtMod *mod, const MtEvent *ev, void *user) { set(mod, 0, "another area"); return MT_EVENT_CONTINUE; }
static void on_config(MtMod *mod, const char *key, void *user) {
    if (g_on && !strcmp(key, "run")) { g_on = 0; set(mod, 1, NULL); }   /* held again with or without B */
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host;
    if (!MT_HOST_HAS(host, pad_block) || !host->pad_hold || !host->pad_read) {
        mt_logf(host, mod, MT_LOG_WARN, "this game build does not let mods hold the player's input (it needs Modtopia API 0.3)");
        return MT_ERR;
    }
    host->subscribe(mod, "FrameStart", MT_PRIORITY_NORMAL, on_frame, NULL);
    host->subscribe(mod, "AreaEntered", MT_PRIORITY_NORMAL, on_area, NULL);
    host->on_config_changed(mod, on_config, NULL);
    return MT_OK;
}
