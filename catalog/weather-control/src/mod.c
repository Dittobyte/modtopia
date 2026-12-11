/* Weather Control: the game draws its weather by lot per area (and its story sets it by script) through Weather::Set. While a weather is
   chosen, this mod calls the game's own function with it whenever the save's current weather is another one (checked once a second),
   without the game's lock, so nothing of it stays in the save when the mod is gone. The game itself shows no weather where it has
   none (indoors). Rain takes a few seconds to start and about ten more to reach its full strength. MIT. */
#include <modtopia/modtopia.h>

#include <stdlib.h>
#include <string.h>

MT_DECLARE_MOD()

static const MtHost *H;
static uint64_t g_env, g_save, g_set, g_mgr;
static uint64_t g_permissions_offset, g_weather_offset;
static int g_said;

/* the weather's id in the game's table, from the choice's text ("<name> (<id>)"); 0: the game decides */
static int chosen_id(MtMod *mod) {
    const char *s = H->config_string(mod, "weather"), *p = strrchr(s, '(');
    return p ? atoi(p + 1) : 0;
}
static int on_frame(MtMod *mod, const MtEvent *ev, void *user) {
    const MtFrameData *f = ev->data;
    int want = chosen_id(mod);
    if (f->frame % 60 || !want) return MT_EVENT_CONTINUE;
    uint64_t mgr = 0, env = 0, save = 0;
    uint32_t perms = 0;
    uint8_t cur = 0;
    if (H->mem_read(g_mgr, &mgr, 8) != MT_OK || !mgr || H->mem_read(mgr + g_permissions_offset, &perms, 4) != MT_OK || !perms) return MT_EVENT_CONTINUE;   /* the world is not up */
    if (H->mem_read(g_env, &env, 8) != MT_OK || !env || H->mem_read(g_save, &save, 8) != MT_OK || !save) return MT_EVENT_CONTINUE;
    if (H->mem_read(save + g_weather_offset, &cur, 1) != MT_OK || cur == want) return MT_EVENT_CONTINUE;
    MtCall c;
    float delay = 0, fade = (float)H->config_number(mod, "fade");
    memset(&c, 0, sizeof c);
    c.x[0] = env + 0x10, c.x[1] = (uint64_t)want, c.x[2] = 0;
    memcpy(c.v[0], &delay, 4), memcpy(c.v[1], &fade, 4);
    int r = H->call_guest(g_set, &c);
    if (!g_said || r != MT_OK) mt_logf(H, mod, r == MT_OK ? MT_LOG_INFO : MT_LOG_WARN, "the weather was %u; set to %s%s", cur, H->config_string(mod, "weather"), r == MT_OK ? "" : ": the game's function could not be called");
    g_said = 1;
    return MT_EVENT_CONTINUE;
}
static void on_config(MtMod *mod, const char *key, void *user) {
    g_said = 0;
    mt_logf(H, mod, MT_LOG_INFO, "weather: %s", H->config_string(mod, "weather"));
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host;
    if (!strcmp(host->game_version, "2.0.1")) g_permissions_offset = 0x8c, g_weather_offset = 0x13d3a56;
    else if (!strcmp(host->game_version, "3.0.0")) g_permissions_offset = 0xac, g_weather_offset = 0x1400f1e;
    else return MT_ERR;
    g_env = host->resolve(mod, "EnvMgr"), g_save = host->resolve(mod, "SaveRoot"), g_set = host->resolve(mod, "Weather::Set"), g_mgr = host->resolve(mod, "GameMgr");
    if (!g_env || !g_save || !g_set || !g_mgr) { mt_logf(host, mod, MT_LOG_WARN, "this game version's weather is not in the mappings"); return MT_ERR; }
    host->subscribe(mod, "FrameStart", MT_PRIORITY_NORMAL, on_frame, NULL);
    host->on_config_changed(mod, on_config, NULL);
    on_config(mod, "weather", NULL);
    return MT_OK;
}
