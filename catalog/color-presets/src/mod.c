/* Color Presets: a 3x4 colour matrix over the final picture (API 0.2 color_matrix), made from a saturation, a contrast, a warmth and a
   brightness per look, then blended with the picture as it is by the strength setting. MIT. */
#include <modtopia/modtopia.h>

#include <string.h>

MT_DECLARE_MOD()

static const MtHost *H;

/* 3x4 affine colour transforms: out = m * (r, g, b, 1) */
typedef struct { float m[12]; } Mat;
static Mat identity(void) { Mat a = {{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}}; return a; }
static Mat then(Mat a, Mat b) {   /* a, then b */
    Mat r;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) r.m[i * 4 + j] = b.m[i * 4] * a.m[j] + b.m[i * 4 + 1] * a.m[4 + j] + b.m[i * 4 + 2] * a.m[8 + j];
        r.m[i * 4 + 3] = b.m[i * 4] * a.m[3] + b.m[i * 4 + 1] * a.m[7] + b.m[i * 4 + 2] * a.m[11] + b.m[i * 4 + 3];
    }
    return r;
}
static Mat saturation(float s) {   /* 0 grey, 1 as is, above 1 more colourful (Rec. 709 luma) */
    const float l[3] = {0.2126f, 0.7152f, 0.0722f};
    Mat a = identity();
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) a.m[i * 4 + j] = (1 - s) * l[j] + (i == j ? s : 0);
    return a;
}
static Mat contrast(float k) {   /* around mid grey */
    Mat a = identity();
    for (int i = 0; i < 3; i++) a.m[i * 4 + i] = k, a.m[i * 4 + 3] = 0.5f * (1 - k);
    return a;
}
static Mat warmth(float w) {   /* above 0 warmer (more red, less blue), below 0 cooler */
    Mat a = identity();
    a.m[0] = 1 + w, a.m[10] = 1 - w;
    return a;
}
static Mat brightness(float b) {
    Mat a = identity();
    a.m[3] = a.m[7] = a.m[11] = b;
    return a;
}
static Mat look(const char *name) {
    if (!strcmp(name, "Vivid")) return then(saturation(1.35f), contrast(1.10f));
    if (!strcmp(name, "Film")) return then(then(saturation(0.80f), contrast(1.08f)), then(warmth(0.05f), brightness(0.02f)));
    if (!strcmp(name, "Night")) return then(then(saturation(0.65f), contrast(1.05f)), then(warmth(-0.12f), brightness(-0.08f)));
    if (!strcmp(name, "Black and white")) return then(saturation(0), contrast(1.05f));
    if (!strcmp(name, "Sepia")) {
        Mat a = {{0.393f, 0.769f, 0.189f, 0, 0.349f, 0.686f, 0.168f, 0, 0.272f, 0.534f, 0.131f, 0}};
        return a;
    }
    return then(then(saturation(1.10f), contrast(0.95f)), then(warmth(0.08f), brightness(0.02f)));   /* Cozy */
}

static void apply(MtMod *mod) {
    if (!H->config_bool(mod, "on")) { H->color_matrix(mod, NULL); return; }
    Mat a = look(H->config_string(mod, "preset")), id = identity();
    float s = (float)H->config_number(mod, "strength");
    for (int i = 0; i < 12; i++) a.m[i] = id.m[i] + s * (a.m[i] - id.m[i]);
    H->color_matrix(mod, a.m);
}
static void on_config(MtMod *mod, const char *key, void *user) {
    apply(mod);
    mt_logf(H, mod, MT_LOG_INFO, "%s, strength %.2f", H->config_bool(mod, "on") ? H->config_string(mod, "preset") : "off", H->config_number(mod, "strength"));
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host;
    if (!MT_HOST_HAS(host, color_matrix) || !host->color_matrix) {
        mt_logf(host, mod, MT_LOG_WARN, "this game build cannot change the picture's colours (it needs Modtopia API 0.2)");
        return MT_ERR;
    }
    host->on_config_changed(mod, on_config, NULL);
    on_config(mod, "preset", NULL);
    return MT_OK;
}
