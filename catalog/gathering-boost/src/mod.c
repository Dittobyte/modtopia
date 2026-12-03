/* Gathering Boost: the game rolls what a gathered or broken thing drops in one function (Drops::Roll: up to four stacks of 16 bytes, the
   count a byte at +0xc of each). This stop sits at its exit, with the stacks in x20 and how many were filled at [x19]: each count is
   multiplied, up to 255. The item a block itself gives (always one) does not come through here. MIT. */
#include <modtopia/modtopia.h>

MT_DECLARE_MOD()

static const MtHost *H;

static int drops_rolled(MtHookCtx *ctx, void *user) {
    MtMod *mod = user;
    double k = H->config_number(mod, "factor");
    uint64_t stacks = H->reg_get(ctx, 20), filled_at = H->reg_get(ctx, 19);
    uint32_t n = 0;
    static int said;
    if (said < 5 && stacks && H->mem_read(filled_at, &n, 4) == MT_OK && n && n <= 4) {   /* the first few rolls in the log */
        uint8_t c0 = 0;
        H->mem_read(stacks + 0xc, &c0, 1);
        said++, mt_logf(H, mod, MT_LOG_INFO, "a roll of %u stack%s, the first of %u", n, n == 1 ? "" : "s", c0);
    }
    if (k == 1.0 || !stacks || H->mem_read(filled_at, &n, 4) != MT_OK || n > 4) return MT_CONTINUE;
    for (uint32_t i = 0; i < n; i++) {
        uint8_t c = 0;
        if (H->mem_read(stacks + i * 0x10 + 0xc, &c, 1) != MT_OK || !c) continue;
        double v = c * k + 0.5;
        uint8_t out = v > 255 ? 255 : v < 1 ? 1 : (uint8_t)v;
        H->mem_write(stacks + i * 0x10 + 0xc, &out, 1);
    }
    return MT_CONTINUE;
}
static void on_config(MtMod *mod, const char *key, void *user) { mt_logf(H, mod, MT_LOG_INFO, "drops x%.1f", H->config_number(mod, "factor")); }

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host;
    if (host->hook(mod, "drops_rolled", drops_rolled, mod) != MT_OK) return MT_ERR;
    host->on_config_changed(mod, on_config, NULL);
    on_config(mod, "factor", NULL);
    return MT_OK;
}
