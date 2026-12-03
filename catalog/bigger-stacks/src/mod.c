/* Bigger Stacks: the game has one number for how many of an item fit in one slot, a 16-bit value in a row of its data that Item::MaxStack
   returns and ten other places read directly. This stop sits before the getter's read, with the row's address in x8: the mod writes the
   player's number into the row itself, so every reader sees it. A slot's count is one byte in the save, so 255 is the most there can be.
   The game's own number is put back when the mod is switched to it. The game itself seldom calls the getter, so the mod calls it
   (it takes nothing and only reads) ten seconds after a save is loaded and whenever the setting changes: that runs the stop. MIT. */
#include <modtopia/modtopia.h>

#include <string.h>

MT_DECLARE_MOD()

static const MtHost *H;
static int g_own = -1, g_set = -1;
static uint64_t g_getter, g_ask_at;   /* the frame to call the getter at, 0: not waiting */

static int max_stack(MtHookCtx *ctx, void *user) {
    MtMod *mod = user;
    uint64_t row = H->reg_get(ctx, 8);
    uint16_t now = 0;
    if (!row || H->mem_read(row, &now, 2) != MT_OK) return MT_CONTINUE;
    if (g_own < 0 || (now != g_set && now != g_own)) {   /* the first time, or the game loaded its data again */
        g_own = now;
        mt_logf(H, mod, MT_LOG_INFO, "the game's own stack size is %d", g_own);
    }
    int want = (int)H->config_number(mod, "size");
    if (want < g_own) want = g_own;   /* never smaller than the game's: stacks the player has must still fit */
    if (want > 255) want = 255;
    if (now != want) {
        uint16_t v = (uint16_t)want;
        if (H->mem_write(row, &v, 2) == MT_OK) g_set = want, mt_logf(H, mod, MT_LOG_INFO, "a slot now holds up to %d", want);
        else if (g_set != -2) g_set = -2, mt_logf(H, mod, MT_LOG_WARN, "the game's item data cannot be changed here: stacks stay at %d", g_own);
    }
    return MT_CONTINUE;
}

static int on_loaded(MtMod *mod, const MtEvent *ev, void *user) {
    g_ask_at = ev->frame + 600;
    return MT_EVENT_CONTINUE;
}
static void on_config(MtMod *mod, const char *key, void *user) {
    if (g_own >= 0) g_ask_at = H->frame() + 1;   /* in the world already: at the next frame, on the game's thread */
}
static int on_frame(MtMod *mod, const MtEvent *ev, void *user) {
    if (!g_ask_at || ev->frame < g_ask_at) return MT_EVENT_CONTINUE;
    MtCall c;
    memset(&c, 0, sizeof c);
    g_ask_at = 0;
    if (H->call_guest(g_getter, &c) != MT_OK) mt_logf(H, mod, MT_LOG_WARN, "the game's stack size could not be asked for");
    return MT_EVENT_CONTINUE;
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host;
    if (host->hook(mod, "max_stack", max_stack, mod) != MT_OK || !(g_getter = host->resolve(mod, "Item::MaxStack"))) return MT_ERR;
    host->subscribe(mod, "SaveLoaded", MT_PRIORITY_NORMAL, on_loaded, NULL);
    host->subscribe(mod, "FrameStart", MT_PRIORITY_NORMAL, on_frame, NULL);
    host->on_config_changed(mod, on_config, NULL);
    return MT_OK;
}
