/* Photo Mode: a free camera. While it is on, the player's input no longer reaches the game (pad_block) and flies the camera instead:
   left stick moves, right stick looks, ZR / ZL up and down, A saves a picture (screenshot), X shows or hides the HUD (ui_visible), B or the
   start buttons end it. The world's view is built from the mod's camera (common/catalog_camera.h), starting from where the game's own was. MIT. */
#include "catalog_camera.h"

#include <stdio.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
static double now_s(void) { return GetTickCount64() / 1000.0; }
#else
static double now_s(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
#endif

MT_DECLARE_MOD()

static const MtHost *H;
static _Atomic int g_on, g_capture, g_have;
static V3 g_eye, g_dir, g_up, g_hint;   /* written by the frame handler and read at the stop; g_up: the world's up, g_hint: the view's up hint */
static float g_reach;           /* the game camera's distance when it started: the measure for speeds and the target's distance */
static int g_key_was, g_btn_was, g_hud_hidden;
static uint32_t g_was;
static double g_last;

static void leave(MtMod *mod) {
    atomic_store(&g_on, 0), atomic_store(&g_have, 0);
    H->pad_block(mod, 0, NULL);
    H->ui_visible(mod, 1);
    g_hud_hidden = 0;
    H->notify(mod, "Photo mode off", 2);
}
static void enter(MtMod *mod) {
    MtPad all = {0xffff, 1, 1, 1, 1};
    atomic_store(&g_capture, 1), atomic_store(&g_on, 1);
    H->pad_block(mod, 0, &all);
    g_hud_hidden = H->config_bool(mod, "hide");
    H->ui_visible(mod, !g_hud_hidden);
    g_last = now_s();
    H->notify(mod, "Photo mode: sticks fly, ZL / ZR down and up, A saves, X HUD, B ends", 5);
}
static int cam_before(MtHookCtx *ctx, void *user) {
    uint64_t cam;
    V3 eye, target, up;
    if (!cam_match(H, ctx, &cam, &eye, &target, &up) || !atomic_load(&g_on)) return MT_CONTINUE;
    if (atomic_exchange(&g_capture, 0)) {   /* it starts from the game's own view */
        g_eye = eye, g_up = v3(0, 1, 0), g_hint = v3(0, 1, 0);
        g_reach = v_len(v_sub(target, eye)), g_dir = v_norm(v_sub(target, eye));
        if (g_reach < 0.01f) g_reach = 1;
        atomic_store(&g_have, 1);
        return MT_CONTINUE;
    }
    if (atomic_load(&g_have)) cam_apply(H, cam, eye, target, up, g_eye, v_add(g_eye, v_mul(g_dir, g_reach)), g_hint);
    return MT_CONTINUE;
}
static float axis(int v) { float f = v / 32767.0f; return fabsf(f) < 0.15f ? 0 : f; }
static int on_frame(MtMod *mod, const MtEvent *ev, void *user) {
    MtPad pad = {0};
    if (H->pad_read(mod, 0, &pad) != MT_OK) return MT_EVENT_CONTINUE;
    const char *b = H->config_string(mod, "button");
    uint32_t combo = !strncmp(b, "L +", 3) ? MT_PAD_L | MT_PAD_R | MT_PAD_RSTICK : !strncmp(b, "Right", 5) ? MT_PAD_RSTICK : 0;
    int key = H->key_down(mod, H->config_string(mod, "key")), held = combo && (pad.buttons & combo) == combo;
    int toggle = (key && !g_key_was) || (held && !g_btn_was);
    g_key_was = key, g_btn_was = held;
    if (!atomic_load(&g_on)) {
        if (toggle && atomic_load(&cam_in_world)) enter(mod);
        g_was = pad.buttons;
        return MT_EVENT_CONTINUE;
    }
    uint32_t pressed = pad.buttons & ~g_was;
    g_was = pad.buttons;
    if (toggle || (pressed & MT_PAD_B) || !atomic_load(&cam_in_world)) { leave(mod); return MT_EVENT_CONTINUE; }
    if (pressed & MT_PAD_X) g_hud_hidden = !g_hud_hidden, H->ui_visible(mod, !g_hud_hidden);
    if (pressed & MT_PAD_A) {
        char name[96], full[1024] = "";
        time_t now = time(NULL);
        struct tm t;
#ifdef _WIN32
        localtime_s(&t, &now);
#else
        localtime_r(&now, &t);
#endif
        strftime(name, sizeof name, "photos/pokopia-%Y%m%d-%H%M%S.png", &t);
        if (H->screenshot(mod, name, full, sizeof full) == MT_OK) {
            mt_logf(H, mod, MT_LOG_INFO, "photo: %s", full);
            H->notify(mod, "Photo saved in the screenshots folder", 3);
        }
    }
    double now = now_s(), dt = now - g_last;
    g_last = now;
    if (!atomic_load(&g_have) || dt <= 0 || dt > 0.25) return MT_EVENT_CONTINUE;
    float sp = (float)H->config_number(mod, "speed"), turn = 1.6f * (float)dt, move = g_reach * 0.9f * sp * (float)dt;
    V3 right = v_norm(v_cross(g_dir, g_up));
    V3 dir = v_rot(g_dir, g_up, -axis(pad.rx) * turn);
    dir = v_rot(dir, right, axis(pad.ry) * turn);
    if (fabsf(v_dot(dir, g_up)) < 0.97f) g_dir = v_norm(dir);   /* not straight up or down */
    float rise = ((pad.buttons & MT_PAD_ZR) ? 1.0f : 0.0f) - ((pad.buttons & MT_PAD_ZL) ? 1.0f : 0.0f);
    g_eye = v_add(g_eye, v_add(v_add(v_mul(g_dir, axis(pad.ly) * move), v_mul(right, axis(pad.lx) * move)), v_mul(g_up, rise * move)));
    return MT_EVENT_CONTINUE;
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host;
    if (!MT_HOST_HAS(host, ui_visible) || !host->pad_block || !host->pad_read) {
        mt_logf(host, mod, MT_LOG_WARN, "this game build lacks what Photo Mode needs (Modtopia API 0.3)");
        return MT_ERR;
    }
    if (cam_init(host, mod) != MT_OK || host->hook(mod, "cam_before", cam_before, mod) != MT_OK || host->hook(mod, "cam_after", cam_after, (void *)host) != MT_OK) return MT_ERR;
    host->subscribe(mod, "FrameStart", MT_PRIORITY_NORMAL, on_frame, NULL);
    return MT_OK;
}
