/* Camera Distance: before the game builds the world's view, the camera's eye is moved along its line to the target (and up or down);
   after, the change is taken out again (common/catalog_camera.h). MIT. */
#include "catalog_camera.h"

MT_DECLARE_MOD()

static const MtHost *H;

static int cam_before(MtHookCtx *ctx, void *user) {
    MtMod *mod = user;
    uint64_t cam;
    V3 eye, target, up;
    if (!cam_match(H, ctx, &cam, &eye, &target, &up) || !H->config_bool(mod, "on")) return MT_CONTINUE;
    float k = (float)H->config_number(mod, "distance"), h = (float)H->config_number(mod, "height");
    V3 back = v_sub(eye, target);
    cam_apply(H, cam, eye, target, up, v_add(v_add(target, v_mul(back, k)), v3(0, h * v_len(back), 0)), target, up);
    return MT_CONTINUE;
}
static void on_config(MtMod *mod, const char *key, void *user) {
    mt_logf(H, mod, MT_LOG_INFO, "%s: distance x%.1f, height %+.1f", H->config_bool(mod, "on") ? "on" : "off", H->config_number(mod, "distance"),
            H->config_number(mod, "height"));
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host;
    if (cam_init(host, mod) != MT_OK || host->hook(mod, "cam_before", cam_before, mod) != MT_OK || host->hook(mod, "cam_after", cam_after, (void *)host) != MT_OK) return MT_ERR;
    host->on_config_changed(mod, on_config, NULL);
    on_config(mod, "on", NULL);
    return MT_OK;
}
