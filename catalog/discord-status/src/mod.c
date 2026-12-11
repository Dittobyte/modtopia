/* Discord Status: the player's activity through Discord's local RPC connection (the desktop app's own pipe or socket; nothing goes over the
   network from here). A thread of its own connects (retrying every 15 s), sends the handshake with the application ID, then SET_ACTIVITY
   when the area or Link Play state changes, at most every 15 s. Frames are an opcode and a length (u32 little-endian each) and JSON. MIT. */
#include <modtopia/modtopia.h>

#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#endif

MT_DECLARE_MOD()

static const MtHost *H;
static MtMod *M;
static char g_area[96] = "At the title";
static _Atomic int g_dirty = 1, g_online;
static time_t g_start;
static uint64_t g_mgr, g_online_offset;

/* ---------------------------------------------------------------- the connection */
#ifdef _WIN32
static HANDLE g_pipe = INVALID_HANDLE_VALUE;
static int ipc_open(void) {
    for (int i = 0; i < 10; i++) {
        char name[64];
        snprintf(name, sizeof name, "\\\\.\\pipe\\discord-ipc-%d", i);
        g_pipe = CreateFileA(name, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        if (g_pipe != INVALID_HANDLE_VALUE) return 0;
    }
    return -1;
}
static void ipc_close(void) { if (g_pipe != INVALID_HANDLE_VALUE) CloseHandle(g_pipe); g_pipe = INVALID_HANDLE_VALUE; }
static int ipc_write(const void *p, size_t n) { DWORD w = 0; return WriteFile(g_pipe, p, (DWORD)n, &w, NULL) && w == n ? 0 : -1; }
static void ipc_drain(void) {   /* Discord's answers, read and dropped */
    DWORD avail = 0;
    char buf[4096];
    while (PeekNamedPipe(g_pipe, NULL, 0, NULL, &avail, NULL) && avail) {
        DWORD r = 0;
        if (!ReadFile(g_pipe, buf, avail < sizeof buf ? avail : sizeof buf, &r, NULL) || !r) break;
    }
}
static unsigned long my_pid(void) { return GetCurrentProcessId(); }
static void nap(int s) { Sleep((DWORD)s * 1000); }
#else
static int g_sock = -1;
static int ipc_open(void) {
    const char *dirs[] = {getenv("XDG_RUNTIME_DIR"), getenv("TMPDIR"), "/tmp"};
    const char *subs[] = {"", "/app/com.discordapp.Discord", "/snap.discord"};
    for (int d = 0; d < 3; d++) {
        if (!dirs[d]) continue;
        for (int s = 0; s < 3; s++)
            for (int i = 0; i < 10; i++) {
                struct sockaddr_un a = {.sun_family = AF_UNIX};
                snprintf(a.sun_path, sizeof a.sun_path, "%s%s/discord-ipc-%d", dirs[d], subs[s], i);
                int fd = socket(AF_UNIX, SOCK_STREAM, 0);
                if (fd < 0) return -1;
                if (!connect(fd, (struct sockaddr *)&a, sizeof a)) { g_sock = fd; return 0; }
                close(fd);
            }
    }
    return -1;
}
static void ipc_close(void) { if (g_sock >= 0) close(g_sock); g_sock = -1; }
static int ipc_write(const void *p, size_t n) { return send(g_sock, p, n, MSG_NOSIGNAL) == (ssize_t)n ? 0 : -1; }
static void ipc_drain(void) { char buf[4096]; while (recv(g_sock, buf, sizeof buf, MSG_DONTWAIT) > 0) {} }
static unsigned long my_pid(void) { return (unsigned long)getpid(); }
static void nap(int s) { sleep((unsigned)s); }
#endif

static int frame(uint32_t op, const char *json) {
    size_t n = strlen(json);
    unsigned char head[8];
    for (int i = 0; i < 4; i++) head[i] = (unsigned char)(op >> 8 * i), head[4 + i] = (unsigned char)(n >> 8 * i);
    return ipc_write(head, 8) || ipc_write(json, n) ? -1 : 0;
}
static void json_text(char *out, size_t n, const char *s) {   /* a string's characters for a JSON string */
    size_t k = 0;
    for (; *s && k + 7 < n; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') out[k++] = '\\', out[k++] = (char)c;
        else if (c < 0x20) k += (size_t)snprintf(out + k, n - k, "\\u%04x", c);
        else out[k++] = (char)c;
    }
    out[k] = 0;
}
static int send_activity(int nonce) {
    char details[200], state[64], buf[1024];
    int on = H->config_bool(M, "on");
    if (!on) {
        snprintf(buf, sizeof buf, "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%lu},\"nonce\":\"%d\"}", my_pid(), nonce);
        return frame(1, buf);
    }
    json_text(details, sizeof details, H->config_bool(M, "area") ? g_area : "Playing");
    snprintf(state, sizeof state, "%s", !H->config_bool(M, "linkplay") ? "" : atomic_load(&g_online) ? "In Link Play" : "Playing alone");
    snprintf(buf, sizeof buf,
             "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%lu,\"activity\":{\"details\":\"%s\"%s%s%s,\"timestamps\":{\"start\":%lld},"
             "\"assets\":{\"large_image\":\"pokopia\",\"large_text\":\"Pokopia\"}}},\"nonce\":\"%d\"}",
             my_pid(), details, state[0] ? ",\"state\":\"" : "", state, state[0] ? "\"" : "", (long long)g_start, nonce);
    return frame(1, buf);
}
static void run(void) {
    char hello[160];
    int nonce = 0, connected = 0;
    snprintf(hello, sizeof hello, "{\"v\":1,\"client_id\":\"%s\"}", H->config_string(M, "app_id"));
    for (;;) {
        if (!connected) {
            if (ipc_open() || frame(0, hello)) { ipc_close(); nap(15); continue; }
            connected = 1, atomic_store(&g_dirty, 1);
            mt_logf(H, M, MT_LOG_INFO, "connected to Discord");
        }
        ipc_drain();
        if (atomic_exchange(&g_dirty, 0) && send_activity(++nonce)) {
            mt_logf(H, M, MT_LOG_INFO, "Discord closed the connection; trying again in 15 s");
            ipc_close(), connected = 0;
        }
        nap(15);
    }
}
#ifdef _WIN32
static DWORD WINAPI thread_main(LPVOID u) { run(); return 0; }
#else
static void *thread_main(void *u) { run(); return NULL; }
#endif

/* ---------------------------------------------------------------- the game's side */
static int on_area(MtMod *mod, const MtEvent *ev, void *user) {
    const MtAreaData *a = ev->data;
    if (a->name) snprintf(g_area, sizeof g_area, "In %s", a->name);
    else snprintf(g_area, sizeof g_area, "Exploring");
    atomic_store(&g_dirty, 1);
    return MT_EVENT_CONTINUE;
}
static int on_frame(MtMod *mod, const MtEvent *ev, void *user) {
    const MtFrameData *f = ev->data;
    if (f->frame % 120 || !g_mgr) return MT_EVENT_CONTINUE;
    uint64_t mgr = 0;
    uint8_t online = 0;
    if (H->mem_read(g_mgr, &mgr, 8) == MT_OK && mgr) H->mem_read(mgr + g_online_offset, &online, 1);
    if (atomic_exchange(&g_online, online & 1) != (online & 1)) atomic_store(&g_dirty, 1);
    return MT_EVENT_CONTINUE;
}
static void on_config(MtMod *mod, const char *key, void *user) { atomic_store(&g_dirty, 1); }

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host, M = mod;
    if (!*host->config_string(mod, "app_id")) {   /* it waits: the ID is set in F1 > Mods and used from the next start */
        mt_logf(host, mod, MT_LOG_WARN, "no Discord application ID yet: set one in F1 > Mods > Discord Status, then start the game again");
        return MT_OK;
    }
    g_start = time(NULL);
    if (!strcmp(host->game_version, "2.0.1")) g_mgr = host->resolve(mod, "GameMgr"), g_online_offset = 0x90;
    else if (!strcmp(host->game_version, "3.0.0")) g_mgr = host->resolve(mod, "GameMgr"), g_online_offset = 0xb0;
    host->subscribe(mod, "AreaEntered", MT_PRIORITY_LOW, on_area, NULL);
    host->subscribe(mod, "FrameStart", MT_PRIORITY_LOWEST, on_frame, NULL);
    host->on_config_changed(mod, on_config, NULL);
#ifdef _WIN32
    HANDLE h = CreateThread(NULL, 0, thread_main, NULL, 0, NULL);
    if (h) CloseHandle(h);
#else
    pthread_t th;
    if (!pthread_create(&th, NULL, thread_main, NULL)) pthread_detach(th);
#endif
    return MT_OK;
}
