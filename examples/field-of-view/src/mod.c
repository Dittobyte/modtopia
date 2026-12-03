/* Field of View: a take-over hook that changes a register and lets the game carry on. MIT. */
#include <modtopia/modtopia.h>

#include <stdatomic.h>

MT_DECLARE_MOD()

static const MtHost *H;
static uint64_t g_game_mgr;
static _Atomic int g_in_world = 1;   /* stays 1 when the game manager is unknown: then every camera is changed */

/* The title screen draws its picture as a card sized for the game's own field of view, so a wider one would show black around it: only
   the world's cameras are changed. GameMgr.permissions in the mappings (0x8c in 2.0.1 and 1.0.5) is 0 until the world is up. */
static int on_frame(MtMod *mod, const MtEvent *ev, void *user) {
    uint64_t mgr = 0;
    uint32_t perms = 0;
    if (H->mem_read(g_game_mgr, &mgr, 8) == MT_OK && mgr) H->mem_read(mgr + 0x8c, &perms, 4);
    atomic_store(&g_in_world, perms != 0);
    return MT_EVENT_CONTINUE;
}

/* s0 holds the camera's vertical field of view (radians) right before the game halves it */
static int scale_fov(MtHookCtx *ctx, void *user) {
    MtMod *mod = user;
    if (!atomic_load(&g_in_world) || !H->config_bool(mod, "on")) return MT_CONTINUE;
    float fov = mt_vreg_f32(H, ctx, 0), s = (float)H->config_number(mod, "scale");
    float wide = fov * s;
    if (wide > 2.9f) wide = 2.9f;   /* the tangent of half of it stays finite */
    if (wide > 0.05f) mt_vreg_set_f32(H, ctx, 0, wide);
    return MT_CONTINUE;
}
static void on_config(MtMod *mod, const char *key, void *user) {
    mt_logf(H, mod, MT_LOG_INFO, "field of view: %s, x%.2f", H->config_bool(mod, "on") ? "on" : "off", H->config_number(mod, "scale"));
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host;
    int a = host->hook(mod, "fov_perspective", scale_fov, mod), b = host->hook(mod, "fov_distance", scale_fov, mod);
    if (a != MT_OK || b != MT_OK) return MT_ERR;
    host->on_config_changed(mod, on_config, NULL);
    on_config(mod, "scale", NULL);
    g_game_mgr = host->resolve(mod, "GameMgr");
    if (g_game_mgr) {
        atomic_store(&g_in_world, 0);
        host->subscribe(mod, "FrameStart", MT_PRIORITY_NORMAL, on_frame, NULL);
    } else {
        mt_logf(host, mod, MT_LOG_WARN, "no GameMgr in this game's mappings: the title screen's camera is changed too");
    }
    return MT_OK;
}
