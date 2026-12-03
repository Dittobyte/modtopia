/* Build Camera: while it is on, the world's view is built with the camera's eye above its target, tilted back a little along the direction
   it already looks from (common/catalog_camera.h). Movement stays relative to the game's own camera, as the game has it. MIT. */
#include "catalog_camera.h"

#include <string.h>

MT_DECLARE_MOD()

static const MtHost *H;
static _Atomic int g_on;
static int g_key_was, g_btn_was;

static int cam_before(MtHookCtx *ctx, void *user) {
    MtMod *mod = user;
    uint64_t cam;
    V3 eye, target, up;
    if (!cam_match(H, ctx, &cam, &eye, &target, &up) || !atomic_load(&g_on)) return MT_CONTINUE;
    V3 back = v_sub(eye, target);
    float d = v_len(back) * (float)H->config_number(mod, "height"), tilt = (float)H->config_number(mod, "tilt") * 0.01745329f;
    V3 flat = v_norm(v3(back.x, 0, back.z));   /* the way the camera stands from the target, on the ground */
    cam_apply(H, cam, eye, target, up, v_add(target, v_add(v3(0, d * cosf(tilt), 0), v_mul(flat, d * sinf(tilt)))), target, v3(0, 1, 0));
    return MT_CONTINUE;
}
static int on_frame(MtMod *mod, const MtEvent *ev, void *user) {
    MtPad pad = {0};
    const char *b = H->config_string(mod, "button");
    uint32_t btn = !strncmp(b, "Left", 4) ? MT_PAD_LSTICK : !strncmp(b, "Right", 5) ? MT_PAD_RSTICK : 0;
    int key = MT_HOST_HAS(H, key_down) && H->key_down(mod, H->config_string(mod, "key"));
    int held = btn && MT_HOST_HAS(H, pad_read) && H->pad_read(mod, 0, &pad) == MT_OK && (pad.buttons & btn);
    if ((key && !g_key_was) || (held && !g_btn_was)) {
        int on = !atomic_load(&g_on);
        atomic_store(&g_on, on);
        if (MT_HOST_HAS(H, notify)) H->notify(mod, on ? "Build camera on" : "Build camera off", 2);
    }
    g_key_was = key, g_btn_was = held;
    return MT_EVENT_CONTINUE;
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host;
    if (cam_init(host, mod) != MT_OK || host->hook(mod, "cam_before", cam_before, mod) != MT_OK || host->hook(mod, "cam_after", cam_after, (void *)host) != MT_OK) return MT_ERR;
    host->subscribe(mod, "FrameStart", MT_PRIORITY_NORMAL, on_frame, NULL);
    return MT_OK;
}
