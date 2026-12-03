/* Instant Text: each frame the game works out how many characters of a message to reveal (Message::UpdateSpeed: the language's factor, the
   text speed setting's and the fast-forward's) and stores it in the message object. This stop sits before that store, with the value in
   s0: it is made very large (the whole line at once) or multiplied. 0 means the text is paused, and stays 0. MIT. */
#include <modtopia/modtopia.h>

#include <string.h>

MT_DECLARE_MOD()

static const MtHost *H;

static int text_speed(MtHookCtx *ctx, void *user) {
    MtMod *mod = user;
    float s = mt_vreg_f32(H, ctx, 0);
    static int said;
    if (said < 3 && s > 0) said++, mt_logf(H, mod, MT_LOG_INFO, "a message at the game's %.3f characters a frame", s);
    if (!(s > 0)) return MT_CONTINUE;
    if (!strncmp(H->config_string(mod, "mode"), "At once", 7)) mt_vreg_set_f32(H, ctx, 0, 1000.0f);
    else mt_vreg_set_f32(H, ctx, 0, s * (float)H->config_number(mod, "factor"));
    return MT_CONTINUE;
}
static void on_config(MtMod *mod, const char *key, void *user) {
    mt_logf(H, mod, MT_LOG_INFO, "%s (x%.1f when faster)", H->config_string(mod, "mode"), H->config_number(mod, "factor"));
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host;
    if (host->hook(mod, "text_speed", text_speed, mod) != MT_OK) return MT_ERR;
    host->on_config_changed(mod, on_config, NULL);
    on_config(mod, "mode", NULL);
    return MT_OK;
}
