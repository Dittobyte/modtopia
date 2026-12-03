/* Your Own Music: plays the player's own songs while they play, under the game's sound (Modtopia API 0.5).
   Songs go in the mod's folder, data_dir/music: .wav everywhere; on Windows also .mp3, .m4a, .aac, .wma and .flac, decoded by Windows
   itself (Media Foundation). A folder music/area-<number> is played instead while the player is in that area. A thread of the mod's own
   decodes a song a little ahead, brings it to 48000 Hz stereo, applies the volume, and hands it to the host; the game's thread only
   passes it what the player chose. The game's own music keeps playing: the player turns it down in the game's options. MIT. */
#include <modtopia/modtopia.h>

#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#define COBJMACROS
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#define SEP "\\"
static void nap(int ms) { Sleep((DWORD)ms); }
#else
#include <dirent.h>
#include <pthread.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#define SEP "/"
static void nap(int ms) { usleep((useconds_t)ms * 1000); }
#endif

MT_DECLARE_MOD()

static const MtHost *H;
static MtMod *M;

/* ---------------------------------------------------------------- a song being decoded: frames of 16-bit stereo at its own rate */
typedef struct Song {
    int rate;
    FILE *wav;            /* a .wav read here */
    int wav_ch, wav_bits, wav_float;
    long wav_left;        /* bytes of sound left */
#ifdef _WIN32
    IMFSourceReader *mf;  /* anything else, through Media Foundation */
    IMFMediaBuffer *buf;
    BYTE *data;
    DWORD data_n, data_at;
    int mf_ch;
#endif
} Song;

static int ends_with(const char *s, const char *e) {
    size_t n = strlen(s), k = strlen(e);
    if (n < k) return 0;
    for (size_t i = 0; i < k; i++) {
        int a = s[n - k + i], b = e[i];
        if (a >= 'A' && a <= 'Z') a += 32;
        if (a != b) return 0;
    }
    return 1;
}
static int is_song(const char *name) {
    if (ends_with(name, ".wav")) return 1;
#ifdef _WIN32
    return ends_with(name, ".mp3") || ends_with(name, ".m4a") || ends_with(name, ".aac") || ends_with(name, ".wma") || ends_with(name, ".flac");
#else
    return 0;
#endif
}
#ifdef _WIN32
static FILE *open_utf8(const char *path, const wchar_t *mode) {
    wchar_t w[2048];
    return MultiByteToWideChar(CP_UTF8, 0, path, -1, w, 2048) ? _wfopen(w, mode) : NULL;
}
#else
static FILE *open_utf8(const char *path, const char *mode) { return fopen(path, mode); }
#endif

static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static int wav_open(Song *s, const char *path) {
    uint8_t h[12], c[8], fmt[40];
#ifdef _WIN32
    FILE *f = open_utf8(path, L"rb");
#else
    FILE *f = open_utf8(path, "rb");
#endif
    if (!f) return 0;
    if (fread(h, 1, 12, f) != 12 || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4)) { fclose(f); return 0; }
    int have_fmt = 0;
    while (fread(c, 1, 8, f) == 8) {
        uint32_t n = rd32(c + 4);
        if (!memcmp(c, "fmt ", 4)) {
            if (n < 16 || fread(fmt, 1, n < 40 ? n : 40, f) != (n < 40 ? n : 40)) break;
            if (n > 40) fseek(f, (long)(n - 40), SEEK_CUR);
            int tag = fmt[0] | fmt[1] << 8;
            if (tag == 0xfffe && n >= 26) tag = fmt[24] | fmt[25] << 8;   /* the extensible form: the real kind is further in */
            s->wav_ch = fmt[2] | fmt[3] << 8, s->rate = (int)rd32(fmt + 4), s->wav_bits = fmt[14] | fmt[15] << 8, s->wav_float = tag == 3;
            have_fmt = (tag == 1 || tag == 3) && s->wav_ch >= 1 && s->wav_ch <= 8 && s->rate >= 4000 && s->rate <= 384000 &&
                       (s->wav_float ? s->wav_bits == 32 : s->wav_bits == 8 || s->wav_bits == 16 || s->wav_bits == 24 || s->wav_bits == 32);
        } else if (!memcmp(c, "data", 4)) {
            if (!have_fmt) break;
            s->wav = f, s->wav_left = (long)n;
            return 1;
        } else fseek(f, (long)(n + (n & 1)), SEEK_CUR);
    }
    fclose(f);
    return 0;
}
static int wav_read(Song *s, int16_t *out, int max) {
    int bytes = s->wav_bits / 8, fb = bytes * s->wav_ch, n = 0;
    uint8_t raw[8 * 4];
    while (n < max && s->wav_left >= fb && fread(raw, 1, (size_t)fb, s->wav) == (size_t)fb) {
        int v[2];
        s->wav_left -= fb;
        for (int k = 0; k < 2; k++) {
            const uint8_t *p = raw + bytes * (s->wav_ch > 1 ? k : 0);
            if (s->wav_float) { float x; memcpy(&x, p, 4); v[k] = (int)(x * 32767.0f); }
            else if (bytes == 1) v[k] = (p[0] - 128) << 8;
            else if (bytes == 2) v[k] = (int16_t)(p[0] | p[1] << 8);
            else if (bytes == 3) v[k] = (int16_t)(p[1] | p[2] << 8);
            else v[k] = (int16_t)(p[2] | p[3] << 8);
            v[k] = v[k] > 32767 ? 32767 : v[k] < -32768 ? -32768 : v[k];
        }
        out[2 * n] = (int16_t)v[0], out[2 * n + 1] = (int16_t)v[1], n++;
    }
    return n;
}

#ifdef _WIN32
static int mf_open(Song *s, const char *path) {
    wchar_t w[2048];
    IMFMediaType *t = NULL;
    UINT32 rate = 0, ch = 0, bits = 0;
    if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, w, 2048) || FAILED(MFCreateSourceReaderFromURL(w, NULL, &s->mf))) return 0;
    IMFSourceReader_SetStreamSelection(s->mf, (DWORD)MF_SOURCE_READER_ALL_STREAMS, FALSE);
    IMFSourceReader_SetStreamSelection(s->mf, (DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, TRUE);
    int ok = SUCCEEDED(MFCreateMediaType(&t));
    if (ok) {
        IMFMediaType_SetGUID(t, &MF_MT_MAJOR_TYPE, &MFMediaType_Audio);
        IMFMediaType_SetGUID(t, &MF_MT_SUBTYPE, &MFAudioFormat_PCM);
        IMFMediaType_SetUINT32(t, &MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
        ok = SUCCEEDED(IMFSourceReader_SetCurrentMediaType(s->mf, (DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, NULL, t));
        IMFMediaType_Release(t), t = NULL;
    }
    if (ok && SUCCEEDED(IMFSourceReader_GetCurrentMediaType(s->mf, (DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, &t))) {
        IMFMediaType_GetUINT32(t, &MF_MT_AUDIO_SAMPLES_PER_SECOND, &rate);
        IMFMediaType_GetUINT32(t, &MF_MT_AUDIO_NUM_CHANNELS, &ch);
        IMFMediaType_GetUINT32(t, &MF_MT_AUDIO_BITS_PER_SAMPLE, &bits);
        IMFMediaType_Release(t);
    }
    if (!ok || bits != 16 || ch < 1 || ch > 8 || rate < 4000 || rate > 384000) { IMFSourceReader_Release(s->mf); s->mf = NULL; return 0; }
    s->rate = (int)rate, s->mf_ch = (int)ch;
    return 1;
}
static void mf_drop(Song *s) {
    if (s->buf) IMFMediaBuffer_Unlock(s->buf), IMFMediaBuffer_Release(s->buf), s->buf = NULL;
    s->data = NULL, s->data_n = s->data_at = 0;
}
static int mf_read(Song *s, int16_t *out, int max) {
    int n = 0, fb = 2 * s->mf_ch;
    while (n < max) {
        if (s->data_at + (DWORD)fb > s->data_n) {
            IMFSample *smp = NULL;
            DWORD flags = 0;
            mf_drop(s);
            if (FAILED(IMFSourceReader_ReadSample(s->mf, (DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, NULL, &flags, NULL, &smp))) break;
            if (flags & MF_SOURCE_READERF_ENDOFSTREAM) { if (smp) IMFSample_Release(smp); break; }
            if (!smp) continue;
            HRESULT hr = IMFSample_ConvertToContiguousBuffer(smp, &s->buf);
            IMFSample_Release(smp);
            if (FAILED(hr) || FAILED(IMFMediaBuffer_Lock(s->buf, &s->data, NULL, &s->data_n))) { if (s->buf) IMFMediaBuffer_Release(s->buf), s->buf = NULL; break; }
            s->data_at = 0;
            continue;
        }
        const int16_t *p = (const int16_t *)(s->data + s->data_at);
        out[2 * n] = p[0], out[2 * n + 1] = p[s->mf_ch > 1 ? 1 : 0], n++;
        s->data_at += (DWORD)fb;
    }
    return n;
}
#endif

static int song_open(Song *s, const char *path) {
    memset(s, 0, sizeof *s);
    if (ends_with(path, ".wav") && wav_open(s, path)) return 1;
#ifdef _WIN32
    return mf_open(s, path);   /* a .wav of a kind not read above goes this way too */
#else
    return 0;
#endif
}
static int song_read(Song *s, int16_t *out, int max) {
    if (s->wav) return wav_read(s, out, max);
#ifdef _WIN32
    if (s->mf) return mf_read(s, out, max);
#endif
    return 0;
}
static void song_close(Song *s) {
    if (s->wav) fclose(s->wav);
#ifdef _WIN32
    if (s->mf) mf_drop(s), IMFSourceReader_Release(s->mf);
#endif
    memset(s, 0, sizeof *s);
}

/* ---------------------------------------------------------------- the songs of a folder */
#define MAX_SONGS 512
typedef struct List { char *path[MAX_SONGS]; int n; } List;

static void list_free(List *l) {
    for (int i = 0; i < l->n; i++) free(l->path[i]);
    l->n = 0;
}
static int by_name(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }
static void list_dir(List *l, const char *dir) {
    list_free(l);
#ifdef _WIN32
    wchar_t w[2048];
    char pat[2048], name[1024];
    WIN32_FIND_DATAW fd;
    snprintf(pat, sizeof pat, "%s\\*", dir);
    if (!MultiByteToWideChar(CP_UTF8, 0, pat, -1, w, 2048)) return;
    HANDLE h = FindFirstFileW(w, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !WideCharToMultiByte(CP_UTF8, 0, fd.cFileName, -1, name, sizeof name, NULL, NULL)) continue;
#else
    DIR *d = opendir(dir);
    struct dirent *e;
    if (!d) return;
    while ((e = readdir(d))) {
        const char *name = e->d_name;
#endif
        if (is_song(name) && l->n < MAX_SONGS) {
            size_t n = strlen(dir) + strlen(name) + 2;
            if ((l->path[l->n] = malloc(n))) snprintf(l->path[l->n], n, "%s" SEP "%s", dir, name), l->n++;
        }
#ifdef _WIN32
    } while (FindNextFileW(h, &fd));
    FindClose(h);
#else
    }
    closedir(d);
#endif
    qsort(l->path, (size_t)l->n, sizeof l->path[0], by_name);
}
static void make_dir(const char *p) {
#ifdef _WIN32
    wchar_t w[2048];
    if (MultiByteToWideChar(CP_UTF8, 0, p, -1, w, 2048)) CreateDirectoryW(w, NULL);
#else
    mkdir(p, 0755);
#endif
}

/* ---------------------------------------------------------------- the player: one thread */
static atomic_int g_run, g_playing, g_volume, g_shuffle, g_area, g_skip, g_announce;
static char g_root[2048];        /* data_dir/music */
static char g_now[256];          /* the song's file name, for the message (written by the thread, read after g_now_new) */
static atomic_int g_now_new;

static const char *file_name(const char *path) {
    const char *a = strrchr(path, '/'), *b = strrchr(path, '\\');
    return a > b ? a + 1 : b ? b + 1 : path;
}
static void play_thread(void) {
    static int16_t in[4096 * 2 + 2], out[(4096 * 12 + 16) * 2];
    List list = {0};
    Song song;
    int have = 0, area = -2, at = -1, fade = 0;
    double pos = 0;
    int16_t prev[2] = {0, 0};
    unsigned seed = (unsigned)time(NULL);
    memset(&song, 0, sizeof song);
#ifdef _WIN32
    CoInitializeEx(NULL, COINIT_MULTITHREADED);
    MFStartup(MF_VERSION, MFSTARTUP_LITE);
#endif
    while (atomic_load(&g_run)) {
        if (!atomic_load(&g_playing)) {
            if (have) song_close(&song), have = 0, H->audio_clear(M);
            area = -2;
            nap(100);
            continue;
        }
        /* the folder for where the player is: music/area-<number> when it has songs, else music */
        int now = atomic_load(&g_area);
        if (now != area) {
            char dir[2200];
            List l = {0};
            area = now;
            snprintf(dir, sizeof dir, "%s" SEP "area-%d", g_root, now);
            list_dir(&l, dir);
            if (!l.n) list_dir(&l, g_root);
            int same = l.n == list.n;
            for (int i = 0; same && i < l.n; i++) same = !strcmp(l.path[i], list.path[i]);
            if (same) list_free(&l);
            else {
                list_free(&list);
                list = l, at = -1;
                if (have) song_close(&song), have = 0, H->audio_clear(M);
            }
        }
        if (atomic_exchange(&g_skip, 0) && have) song_close(&song), have = 0, H->audio_clear(M);
        if (!list.n) { nap(500); area = -2; continue; }   /* no songs yet: look again */
        if (!have) {
            int tries = 0;
            while (!have && tries++ < list.n) {
                if (atomic_load(&g_shuffle) && list.n > 1) { int k; do k = (int)((seed = seed * 1103515245u + 12345u) >> 16) % list.n; while (k == at); at = k; }
                else at = (at + 1) % list.n;
                have = song_open(&song, list.path[at]);
                if (!have) mt_logf(H, M, MT_LOG_WARN, "cannot play %s", file_name(list.path[at]));
            }
            if (!have) { nap(2000); continue; }
            pos = 0, prev[0] = prev[1] = 0, fade = 0;
            if (strcmp(g_now, file_name(list.path[at]))) {   /* the same song again (a folder of one) is not said again */
                snprintf(g_now, sizeof g_now, "%s", file_name(list.path[at]));
                atomic_store(&g_now_new, 1);
            }
        }
        if (H->audio_queued(M) > 24000) { nap(10); continue; }   /* half a second ahead is enough */
        int n = song_read(&song, in + 2, 4096);
        if (n <= 0) { song_close(&song), have = 0; continue; }
        /* to 48000 Hz: straight lines between the song's own frames; prev is the last frame of the block before */
        in[0] = prev[0], in[1] = prev[1];
        double step = song.rate / 48000.0;
        int made = 0, vol = atomic_load(&g_volume);
        while (pos < n) {
            int i = (int)pos;
            double f = pos - i;
            for (int c = 0; c < 2; c++) {
                double v = in[2 * i + c] * (1 - f) + in[2 * i + 2 + c] * f;
                v = v * vol / 100.0 * (fade < 24000 ? fade / 24000.0 : 1.0);   /* half a second up to the volume at a song's start */
                out[2 * made + c] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
            }
            made++, fade++, pos += step;
        }
        pos -= n, prev[0] = in[2 * n], prev[1] = in[2 * n + 1];
        for (int done = 0; done < made && atomic_load(&g_run) && atomic_load(&g_playing);) {
            int k = H->audio_write(M, out + 2 * done, made - done);
            if (k < 0) { atomic_store(&g_playing, 0); break; }   /* this host has no sound for mods after all */
            done += k;
            if (done < made) nap(10);
        }
    }
    if (have) song_close(&song);
    list_free(&list);
#ifdef _WIN32
    MFShutdown();
    CoUninitialize();
#endif
}
#ifdef _WIN32
static DWORD WINAPI thread_main(void *p) { (void)p; play_thread(); return 0; }
#else
static void *thread_main(void *p) { (void)p; play_thread(); return NULL; }
#endif

/* ---------------------------------------------------------------- the game's side */
static int g_key_was, g_world, g_told_empty;

static void settings(MtMod *mod) {
    atomic_store(&g_volume, (int)H->config_number(mod, "volume"));
    atomic_store(&g_shuffle, H->config_bool(mod, "shuffle"));
    atomic_store(&g_announce, H->config_bool(mod, "announce"));
    atomic_store(&g_playing, g_world && H->config_bool(mod, "on"));
}
static void on_config(MtMod *mod, const char *key, void *user) { settings(mod); }
static int on_loaded(MtMod *mod, const MtEvent *ev, void *user) {
    g_world = 1;
    settings(mod);
    if (!g_told_empty && MT_HOST_HAS(H, notify)) {   /* an empty folder: say where the songs go, once */
        List l = {0};
        list_dir(&l, g_root);
        if (!l.n) H->notify(mod, "Your Own Music: put songs in the mod's music folder (its path is in the log)", 7);
        list_free(&l);
        g_told_empty = 1;
    }
    return MT_EVENT_CONTINUE;
}
static int on_area(MtMod *mod, const MtEvent *ev, void *user) {
    atomic_store(&g_area, ((const MtAreaData *)ev->data)->area);
    return MT_EVENT_CONTINUE;
}
static int on_frame(MtMod *mod, const MtEvent *ev, void *user) {
    int key = MT_HOST_HAS(H, key_down) && H->key_down(mod, H->config_string(mod, "next"));
    if (key && !g_key_was) atomic_store(&g_skip, 1);
    g_key_was = key;
    if (atomic_exchange(&g_now_new, 0) && atomic_load(&g_announce) && MT_HOST_HAS(H, notify)) {
        char msg[320];
        snprintf(msg, sizeof msg, "Now playing: %s", g_now);
        H->notify(mod, msg, 3);
    }
    return MT_EVENT_CONTINUE;
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host, M = mod;
    if (!MT_HOST_HAS(host, audio_clear)) { mt_logf(host, mod, MT_LOG_WARN, "this game build cannot play a mod's sound (Modtopia API 0.5)"); return MT_ERR; }
    int16_t none[2] = {0, 0};
    if (host->audio_write(mod, none, 0) < 0) { mt_logf(host, mod, MT_LOG_WARN, "this game build has no sound for mods on this system yet"); return MT_ERR; }
    snprintf(g_root, sizeof g_root, "%s" SEP "music", host->data_dir(mod));
    make_dir(g_root);
    mt_logf(host, mod, MT_LOG_INFO, "songs go in %s", g_root);
    atomic_store(&g_area, -1);
    settings(mod);
    host->on_config_changed(mod, on_config, NULL);
    host->subscribe(mod, "SaveLoaded", MT_PRIORITY_LOW, on_loaded, NULL);
    host->subscribe(mod, "AreaEntered", MT_PRIORITY_LOW, on_area, NULL);
    host->subscribe(mod, "FrameStart", MT_PRIORITY_LOW, on_frame, NULL);
    atomic_store(&g_run, 1);
#ifdef _WIN32
    HANDLE t = CreateThread(NULL, 0, thread_main, NULL, 0, NULL);
    if (!t) return MT_ERR;
    CloseHandle(t);
#else
    pthread_t t;
    if (pthread_create(&t, NULL, thread_main, NULL)) return MT_ERR;
    pthread_detach(t);
#endif
    return MT_OK;
}
