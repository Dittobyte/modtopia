/* Hello Events: the core events and the settings. MIT. */
#include <modtopia/modtopia.h>

MT_DECLARE_MOD()

static const MtHost *H;

static int on_frame(MtMod *mod, const MtEvent *ev, void *user) {
    const MtFrameData *f = ev->data;
    uint64_t every = (uint64_t)H->config_number(mod, "every");
    if (every && f->frame % every == 0) mt_logf(H, mod, MT_LOG_INFO, "frame %llu: %s, %s!", (unsigned long long)f->frame, H->config_string(mod, "greeting"), H->config_string(mod, "name"));
    return MT_EVENT_CONTINUE;
}
static int on_save(MtMod *mod, const MtEvent *ev, void *user) {
    mt_logf(H, mod, MT_LOG_INFO, "%s, %s! Your save is loaded (frame %llu).", H->config_string(mod, "greeting"), H->config_string(mod, "name"), (unsigned long long)ev->frame);
    return MT_EVENT_CONTINUE;
}
static int on_area(MtMod *mod, const MtEvent *ev, void *user) {
    const MtAreaData *a = ev->data;
    if (H->config_bool(mod, "areas"))
        mt_logf(H, mod, MT_LOG_INFO, "you entered area %d%s%s%s (you were in %d)", a->area, a->name ? " (" : "", a->name ? a->name : "", a->name ? ")" : "", a->previous);
    return MT_EVENT_CONTINUE;
}
static int on_written(MtMod *mod, const MtEvent *ev, void *user) {
    const MtSaveData *s = ev->data;
    mt_logf(H, mod, MT_LOG_INFO, "the game saved (%u time%s this run)", s->count, s->count == 1 ? "" : "s");
    return MT_EVENT_CONTINUE;
}
static void on_config(MtMod *mod, const char *key, void *user) {
    mt_logf(H, mod, MT_LOG_INFO, "setting %s changed: greeting \"%s\", name \"%s\", every %g frames, areas %s", key, H->config_string(mod, "greeting"),
            H->config_string(mod, "name"), H->config_number(mod, "every"), H->config_bool(mod, "areas") ? "on" : "off");
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host;
    mt_logf(host, mod, MT_LOG_INFO, "hello from %s %s on %s (game %s, %s)", host->mod_id(mod), host->mod_version(mod), host->host_name, host->game_version, host->platform);
    host->subscribe(mod, "FrameStart", MT_PRIORITY_NORMAL, on_frame, NULL);
    host->subscribe(mod, "SaveLoaded", MT_PRIORITY_NORMAL, on_save, NULL);
    host->subscribe(mod, "AreaEntered", MT_PRIORITY_NORMAL, on_area, NULL);
    host->subscribe(mod, "SaveWritten", MT_PRIORITY_NORMAL, on_written, NULL);
    host->on_config_changed(mod, on_config, NULL);
    return MT_OK;
}
