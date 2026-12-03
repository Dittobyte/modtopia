/* Hook Kinds: observe and replace (Field of View shows take_over), and reading game memory by a mapped name. MIT. */
#include <modtopia/modtopia.h>

#include <stdatomic.h>

MT_DECLARE_MOD()

static const MtHost *H;
static _Atomic uint64_t g_updates, g_online_calls, g_online_true;
static uint64_t g_game_mgr;

static int story_update(MtHookCtx *ctx, void *user) {
    atomic_fetch_add(&g_updates, 1);
    if (H->reg_set(ctx, MT_REG_X0, 0) != MT_ERR_STATE) H->log(user, MT_LOG_ERROR, "an observe hook could change a register");
    return MT_CONTINUE;
}
static int is_online(MtHookCtx *ctx, void *user) {
    if (H->call_original(ctx) != MT_OK) return MT_CONTINUE;   /* the game's own answer is in x0 now */
    atomic_fetch_add(&g_online_calls, 1);
    if (H->reg_get(ctx, MT_REG_X0) & 1) atomic_fetch_add(&g_online_true, 1);
    return MT_HANDLED;
}
static int on_frame(MtMod *mod, const MtEvent *ev, void *user) {
    const MtFrameData *f = ev->data;
    uint64_t every = (uint64_t)H->config_number(mod, "every");
    if (!every || f->frame % every) return MT_EVENT_CONTINUE;
    uint64_t mgr = 0;
    uint8_t stage = 0;
    if (g_game_mgr && H->mem_read(g_game_mgr, &mgr, 8) == MT_OK && mgr) H->mem_read(mgr + 0x18, &stage, 1);
    mt_logf(H, mod, MT_LOG_INFO, "frame %llu: the story updated %llu times, the online check ran %llu times (%llu online); area %u",
            (unsigned long long)f->frame, (unsigned long long)atomic_exchange(&g_updates, 0), (unsigned long long)atomic_exchange(&g_online_calls, 0),
            (unsigned long long)atomic_exchange(&g_online_true, 0), stage);
    return MT_EVENT_CONTINUE;
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host;
    if (host->hook(mod, "story_update", story_update, mod) != MT_OK || host->hook(mod, "is_online", is_online, mod) != MT_OK) return MT_ERR;
    g_game_mgr = host->resolve(mod, "GameMgr");
    mt_logf(host, mod, MT_LOG_INFO, "GameMgr is at %#llx", (unsigned long long)g_game_mgr);
    host->subscribe(mod, "FrameStart", MT_PRIORITY_LOW, on_frame, NULL);
    return MT_OK;
}
