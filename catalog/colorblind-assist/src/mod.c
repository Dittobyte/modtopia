/* Colorblind Assist: a 3x3 colour matrix over the final picture (API 0.2 color_matrix).
   - Show: the simulation of dichromatic vision S (Machado, Oliveira and Fernandes 2009, severity 1).
   - Help: daltonization, the colour information a viewer would lose (c - S c) moved into channels they still see:
     M = I + E (I - S), with E sending a red-green loss to green and blue, a blue-yellow loss to red and green.
   The picture's values are sRGB, not linear, so this is an approximation; it is the usual one for a single matrix. MIT. */
#include <modtopia/modtopia.h>

#include <string.h>

MT_DECLARE_MOD()

static const MtHost *H;

static const float SIM[3][9] = {
    {0.367322f, 0.860646f, -0.227968f, 0.280085f, 0.672501f, 0.047413f, -0.011820f, 0.042940f, 0.968881f},   /* deuteranopia */
    {0.152286f, 1.052583f, -0.204868f, 0.114503f, 0.786281f, 0.099216f, -0.003882f, -0.048116f, 1.051998f},   /* protanopia */
    {1.255528f, -0.076749f, -0.178779f, -0.078411f, 0.930809f, 0.147602f, 0.004733f, 0.691367f, 0.303900f},   /* tritanopia */
};
static const float SHIFT_RG[9] = {0, 0, 0, 0.7f, 1, 0, 0.7f, 0, 1};   /* red-green loss into green and blue */
static const float SHIFT_BY[9] = {1, 0, 0.7f, 0, 1, 0.7f, 0, 0, 0};   /* blue-yellow loss into red and green */

static void mul3(const float *a, const float *b, float *out) {
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) out[i * 3 + j] = a[i * 3] * b[j] + a[i * 3 + 1] * b[3 + j] + a[i * 3 + 2] * b[6 + j];
}

static void apply(MtMod *mod) {
    if (!H->config_bool(mod, "on")) { H->color_matrix(mod, NULL); return; }
    const char *kind = H->config_string(mod, "kind");
    int k = strstr(kind, "Red") ? 1 : strstr(kind, "Blue") ? 2 : 0;
    float m[9], loss[9];
    if (strstr(H->config_string(mod, "mode"), "Show")) {
        memcpy(m, SIM[k], sizeof m);
    } else {
        for (int i = 0; i < 9; i++) loss[i] = (i % 4 == 0 ? 1.0f : 0.0f) - SIM[k][i];   /* I - S */
        mul3(k == 2 ? SHIFT_BY : SHIFT_RG, loss, m);
        for (int i = 0; i < 9; i += 4) m[i] += 1;                                       /* I + E (I - S) */
    }
    float s = (float)H->config_number(mod, "strength"), out[12];
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) out[i * 4 + j] = (i == j) + s * (m[i * 3 + j] - (i == j));
        out[i * 4 + 3] = 0;
    }
    H->color_matrix(mod, out);
}
static void on_config(MtMod *mod, const char *key, void *user) {
    apply(mod);
    mt_logf(H, mod, MT_LOG_INFO, "%s: %s, %s, strength %.2f", H->config_bool(mod, "on") ? "on" : "off", H->config_string(mod, "kind"),
            H->config_string(mod, "mode"), H->config_number(mod, "strength"));
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host;
    if (!MT_HOST_HAS(host, color_matrix) || !host->color_matrix) {
        mt_logf(host, mod, MT_LOG_WARN, "this game build cannot change the picture's colours (it needs Modtopia API 0.2)");
        return MT_ERR;
    }
    host->on_config_changed(mod, on_config, NULL);
    on_config(mod, "kind", NULL);
    return MT_OK;
}
