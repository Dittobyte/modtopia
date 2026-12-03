/* Run Speed: the game's movement code (Player::MoveSpeed) asks the character for two speeds and blends them by how far the stick is
   pushed: a walking speed up to a threshold, a running speed with the stick pushed all the way. These two stops sit right after each of
   those answers, with the speed in s0: it is multiplied by the player's setting. At the second stop the game's mode (x26) says which of
   the two speeds was asked for. MIT. */
#include <modtopia/modtopia.h>

MT_DECLARE_MOD()

static const MtHost *H;

static void scale(MtHookCtx *ctx, MtMod *mod, const char *key, int slot) {
    static int said[2];
    float s = mt_vreg_f32(H, ctx, 0), k = (float)H->config_number(mod, key);
    if (!said[slot] && s > 0) said[slot] = 1, mt_logf(H, mod, MT_LOG_INFO, "the game's own %s speed is %.1f", slot ? "running" : "walking", s);
    if (k != 1.0f) mt_vreg_set_f32(H, ctx, 0, s * k);
}
/* the lower speed of the blend when the stick is past the walking range: the walking speed */
static int speed_low(MtHookCtx *ctx, void *user) {
    scale(ctx, user, "walk", 0);
    return MT_CONTINUE;
}
/* the upper speed: the running speed in mode 2 (the stick past the walking range), the walking speed in mode 1 */
static int speed_high(MtHookCtx *ctx, void *user) {
    int run = (H->reg_get(ctx, 26) & 0xffffffffu) == 2;
    scale(ctx, user, run ? "run" : "walk", run);
    return MT_CONTINUE;
}
static void on_config(MtMod *mod, const char *key, void *user) {
    mt_logf(H, mod, MT_LOG_INFO, "walking x%.1f, running x%.1f", H->config_number(mod, "walk"), H->config_number(mod, "run"));
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host;
    if (host->hook(mod, "speed_low", speed_low, mod) != MT_OK || host->hook(mod, "speed_high", speed_high, mod) != MT_OK) return MT_ERR;
    host->on_config_changed(mod, on_config, NULL);
    on_config(mod, "walk", NULL);
    return MT_OK;
}
