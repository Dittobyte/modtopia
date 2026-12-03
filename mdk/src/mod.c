/* My First Mod: the template's hello world. Replace it with your own; the Modtopia examples show hooks, settings and data. */
#include <modtopia/modtopia.h>

MT_DECLARE_MOD()

static const MtHost *H;

static int on_frame(MtMod *mod, const MtEvent *ev, void *user) {
    const MtFrameData *f = ev->data;
    uint64_t every = (uint64_t)H->config_number(mod, "every");
    if (every && f->frame % every == 0) mt_logf(H, mod, MT_LOG_INFO, "hello at frame %llu", (unsigned long long)f->frame);
    return MT_EVENT_CONTINUE;
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host;
    mt_logf(host, mod, MT_LOG_INFO, "loaded on %s, game %s", host->host_name, host->game_version);
    host->subscribe(mod, "FrameStart", MT_PRIORITY_NORMAL, on_frame, NULL);
    return MT_OK;
}
