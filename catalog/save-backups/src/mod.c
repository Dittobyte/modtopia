/* Save Backups: after the game commits its save (SaveWritten), the save folder (save_dir, only read) is copied into this mod's own folder
   (data_dir/backups/<date>_<time>/) on a thread of its own, and the oldest copies beyond the setting are removed. MIT. */
#include <modtopia/modtopia.h>

#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#include <pthread.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

MT_DECLARE_MOD()

static const MtHost *H;
static MtMod *M;
static _Atomic int g_busy;
static time_t g_last;

/* ---------------------------------------------------------------- a few file calls, UTF-8 paths on both systems */
typedef void (*EntryFn)(void *user, const char *name, int is_dir);
#ifdef _WIN32
static wchar_t *wide(const char *s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    wchar_t *w = malloc(sizeof *w * (size_t)(n > 0 ? n : 1));
    if (w) MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n > 0 ? n : 1);
    return w;
}
static void list_dir(const char *dir, EntryFn fn, void *user) {
    char pat[2048];
    snprintf(pat, sizeof pat, "%s\\*", dir);
    wchar_t *w = wide(pat);
    WIN32_FIND_DATAW d;
    HANDLE h = w ? FindFirstFileW(w, &d) : INVALID_HANDLE_VALUE;
    free(w);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        char name[1024];
        WideCharToMultiByte(CP_UTF8, 0, d.cFileName, -1, name, sizeof name, NULL, NULL);
        if (strcmp(name, ".") && strcmp(name, "..")) fn(user, name, !!(d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY));
    } while (FindNextFileW(h, &d));
    FindClose(h);
}
static int make_dir(const char *p) { wchar_t *w = wide(p); int ok = w && (CreateDirectoryW(w, NULL) || GetLastError() == ERROR_ALREADY_EXISTS); free(w); return ok ? 0 : -1; }
static int copy_file(const char *from, const char *to) { wchar_t *a = wide(from), *b = wide(to); int ok = a && b && CopyFileW(a, b, FALSE); free(a), free(b); return ok ? 0 : -1; }
static void remove_file(const char *p) { wchar_t *w = wide(p); if (w) DeleteFileW(w); free(w); }
static void remove_empty_dir(const char *p) { wchar_t *w = wide(p); if (w) RemoveDirectoryW(w); free(w); }
#define SEP "\\"
#else
static void list_dir(const char *dir, EntryFn fn, void *user) {
    DIR *d = opendir(dir);
    if (!d) return;
    for (struct dirent *e; (e = readdir(d));) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        char p[2048];
        struct stat st;
        snprintf(p, sizeof p, "%s/%s", dir, e->d_name);
        fn(user, e->d_name, !stat(p, &st) && S_ISDIR(st.st_mode));
    }
    closedir(d);
}
static int make_dir(const char *p) { return mkdir(p, 0755) && access(p, F_OK) ? -1 : 0; }
static int copy_file(const char *from, const char *to) {
    FILE *a = fopen(from, "rb"), *b = a ? fopen(to, "wb") : NULL;
    char buf[65536];
    size_t n;
    int bad = !a || !b;
    while (!bad && (n = fread(buf, 1, sizeof buf, a)) > 0) bad |= fwrite(buf, 1, n, b) != n;
    if (a) fclose(a);
    if (b && fclose(b)) bad = 1;
    return bad ? -1 : 0;
}
static void remove_file(const char *p) { remove(p); }
static void remove_empty_dir(const char *p) { rmdir(p); }
#define SEP "/"
#endif

typedef struct { const char *from, *to; int files, bad; } CopyJob;
static void copy_entry(void *u, const char *name, int is_dir);
static void copy_tree(CopyJob *j) { make_dir(j->to); list_dir(j->from, copy_entry, j); }
static void copy_entry(void *u, const char *name, int is_dir) {
    CopyJob *j = u;
    char a[2048], b[2048];
    snprintf(a, sizeof a, "%s" SEP "%s", j->from, name), snprintf(b, sizeof b, "%s" SEP "%s", j->to, name);
    if (is_dir) {
        CopyJob sub = {a, b, 0, 0};
        copy_tree(&sub);
        j->files += sub.files, j->bad += sub.bad;
    } else {
        j->bad += copy_file(a, b) != 0, j->files++;
    }
}
static void remove_entry(void *u, const char *name, int is_dir);
static void remove_tree(const char *dir) { list_dir(dir, remove_entry, (void *)dir); remove_empty_dir(dir); }
static void remove_entry(void *u, const char *name, int is_dir) {
    char p[2048];
    snprintf(p, sizeof p, "%s" SEP "%s", (const char *)u, name);
    if (is_dir) remove_tree(p);
    else remove_file(p);
}
typedef struct { char names[512][32]; int n; } Backups;
static void list_backup(void *u, const char *name, int is_dir) {
    Backups *b = u;
    if (is_dir && strlen(name) == 19 && b->n < 512) snprintf(b->names[b->n++], 32, "%s", name);   /* 2026-11-10_01-23-45 */
}
static int by_name(const void *a, const void *b) { return strcmp(a, b); }

/* ---------------------------------------------------------------- the copy, on its own thread */
static void backup(void) {
    const char *save = H->save_dir(M);
    char root[2048], dst[2100], stamp[32];
    time_t now = time(NULL);
    struct tm t;
#ifdef _WIN32
    localtime_s(&t, &now);
#else
    localtime_r(&now, &t);
#endif
    strftime(stamp, sizeof stamp, "%Y-%m-%d_%H-%M-%S", &t);
    snprintf(root, sizeof root, "%s" SEP "backups", H->data_dir(M));
    snprintf(dst, sizeof dst, "%s" SEP "%s", root, stamp);
    make_dir(root);
    CopyJob j = {save, dst, 0, 0};
    copy_tree(&j);
    Backups b = {.n = 0};
    list_dir(root, list_backup, &b);
    qsort(b.names, (size_t)b.n, sizeof b.names[0], by_name);
    int keep = (int)H->config_number(M, "keep"), removed = 0;
    for (int i = 0; i < b.n - keep; i++) {
        char old[2100];
        snprintf(old, sizeof old, "%s" SEP "%s", root, b.names[i]);
        remove_tree(old), removed++;
    }
    if (j.bad) mt_logf(H, M, MT_LOG_WARN, "backup %s: %d of %d files could not be copied", stamp, j.bad, j.files);
    else mt_logf(H, M, MT_LOG_INFO, "backup %s: %d files in %s (%d older removed)", stamp, j.files, dst, removed);
    if (H->config_bool(M, "notify") && !j.bad) {
        char msg[96];
        snprintf(msg, sizeof msg, "Save backed up (%d kept)", b.n - removed);
        H->notify(M, msg, 3);
    }
    atomic_store(&g_busy, 0);
}
#ifdef _WIN32
static DWORD WINAPI backup_thread(LPVOID u) { backup(); return 0; }
#else
static void *backup_thread(void *u) { backup(); return NULL; }
#endif

static int on_save(MtMod *mod, const MtEvent *ev, void *user) {
    time_t now = time(NULL);
    double every = H->config_number(mod, "every") * 60;
    if (!H->save_dir(mod)) return MT_EVENT_CONTINUE;
    if (every > 0 && g_last && difftime(now, g_last) < every) return MT_EVENT_CONTINUE;
    if (atomic_exchange(&g_busy, 1)) return MT_EVENT_CONTINUE;   /* the last copy is still running */
    g_last = now;
#ifdef _WIN32
    HANDLE h = CreateThread(NULL, 0, backup_thread, NULL, 0, NULL);
    if (h) CloseHandle(h); else atomic_store(&g_busy, 0);
#else
    pthread_t th;
    if (!pthread_create(&th, NULL, backup_thread, NULL)) pthread_detach(th); else atomic_store(&g_busy, 0);
#endif
    return MT_EVENT_CONTINUE;
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host, M = mod;
    if (!MT_HOST_HAS(host, save_dir) || !host->save_dir || !host->save_dir(mod)) {
        mt_logf(host, mod, MT_LOG_WARN, "this game build does not say where its save is (it needs Modtopia API 0.2)");
        return MT_ERR;
    }
    host->subscribe(mod, "SaveWritten", MT_PRIORITY_LOW, on_save, NULL);
    mt_logf(host, mod, MT_LOG_INFO, "copies of %s go to %s" SEP "backups", host->save_dir(mod), host->data_dir(mod));
    return MT_OK;
}
