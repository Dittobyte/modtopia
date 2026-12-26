/* Recompia Events: what happens in the game. The events come from feed.c (GitHub's events/ folder); this file hands the running ones to the
   game's own Mystery Gifts (PC > Get Items > Mystery Gifts > Get via Internet).
   That menu asks for a delivery: it files a request, signs in to Nintendo's online system, and a worker loads the gift files. Here the mod
   answers the request at the start of the next frame, before the game acts on it: it puts the gifts where the worker would, lets the game's
   own code read them, and marks the request as done. From there on everything is the game's: the list, "received before", a full bag, the
   past gifts, the save. Nothing is hooked and no server is asked.
   Who got what is a bit for each gift number in the game's own save, so the mod keeps no list.
   A gift names its title by a number in the game's text table. That table has 239 empty places: an event's title goes into one of them, in
   memory only. The past gifts show it too, so the titles are kept in a file (titles.tsv) for when an event is over. MIT. */
#include "events.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

MT_DECLARE_MOD()

/* What differs between the game's versions. The places in main are written here, not looked up by name: a host's mappings are as old as
   the host, and this mod is for every player. word: the instruction at the function's start + off, checked before it is ever called */
typedef struct { uint32_t at, off, word; } Fn;
typedef struct {
    const char *version;
    uint32_t net, save_root, game_mgr;          /* pointers to the three */
    Fn clear, parse, alloc, busy;               /* empties the delivery, reads its files into gifts, malloc, Event::IsGlobalEventBusy */
    uint32_t delivery, kind, step;              /* in net */
    uint32_t received, play_time;               /* in the save: 2048 bits; the seconds played (a double) */
    uint32_t online, top_item;                  /* in game_mgr: bit 0 = in Link Play; the highest item id */
    uint32_t texts, tables, titles;             /* pointer to the text tables' place; in them: how many are loaded, the gift titles */
    uint32_t loaded;                            /* the titles are there once more tables than this are loaded */
} Game;
static const Game k_games[] = {
    {"2.0.1", 0x3561a20, 0x3561930, 0x3561710, {0x545ec0, 0x18, 0x5288e508}, {0x583580, 4, 0xd101c3ff}, {0x11445a0, 0xc, 0xf0012c28}, {0x1176a4, 0, 0xd001a248},
      0xade58, 0xb33c4, 0xb3afc, 0x740fc0, 0x4a5418, 0x90, 0x11f7, 0x3483ab8, 0x2b70, 0x1e88, 0x3cf},
    {"3.0.0", 0x36e3f68, 0x36e3e78, 0x36e3c50, {0x5aa740, 0x18, 0x5288e508}, {0x5ea720, 4, 0xd101c3ff}, {0x128a830, 0xc, 0xd0012e48}, {0x127630, 0, 0x9001ade8},
      0xb1110, 0xb667c, 0xb6db8, 0x75ed08, 0x4b1d38, 0xb0, 0x176f, 0x35fa4c0, 0x2e50, 0x20f0, 0x41c},
};
#define KIND_INTERNET 0x10u     /* the request "Get via Internet"; codes are 0x11 and 0x12 and are left alone */
#define STEP_NEW 0u
#define STEP_DONE 3u
#define FILES 0x260u            /* in the delivery: {address, size} of each file, and how many */
#define NFILES 0x8a0u
#define GIFT 0x38u              /* one gift, as the game's files have it */
#define ONCE 1                  /* a gift's repeat rule: once for each save */
#define ITEMS 1                 /* a gift's kind */
#define TITLE_SET 4             /* the game's own title "Item Set Gift", when an event's cannot be set */
#define TITLE_FIRST 0x11        /* the empty places in the titles: to 0xff */
#define TITLES (0x100 - TITLE_FIRST)
#define TITLE_ROOM 104          /* a title in game memory: how far to its text (4), the text */
#define SETTLE 900              /* frames from the save's load to the first message: the world is up, the first scenes are queued */
#define PLAYED 900.0            /* seconds played before the titles are set and the first message: SaveLoaded also comes on a new game's language screen */
#define SPACING 720             /* frames between two messages, so that each can be read */

static const MtHost *H;
static const Game *G;
static uint64_t g_net, g_save, g_game_mgr, g_clear, g_parse, g_alloc, g_busy;
_Static_assert(EV_MAX_NUMBER - EV_MIN_NUMBER + 1 == TITLES, "a title for each gift number");

static uint64_t g_files;                        /* game memory for one gift of each event, kept */
static uint64_t g_texts, g_title_memory;
static char g_titles[TITLES][96];
static int g_titles_new;                        /* a title is not in the game's table or in the file yet */
static uint64_t g_ready_at;                     /* the frame messages may start from; 0: no save is loaded */
static char g_told[EV_MAX_EVENTS][48];          /* events the player was told about since the load */
static int g_ntold;

#define CAN(field) (MT_HOST_HAS(H, field) && H->field)

static int today(void) {
    time_t t = time(NULL);
    struct tm *d = localtime(&t);
    return d ? (d->tm_year + 1900) * 10000 + (d->tm_mon + 1) * 100 + d->tm_mday : 0;
}
static int runs(const Event *e, int day) {
    if (day < e->starts || day > e->ends) return 0;
    for (int i = 0; i < e->ngifts; i++) if (e->gifts[i].item > G->top_item) return 0;   /* an item of a newer game version */
    return 1;
}
static uint64_t pointer_at(uint64_t at) {
    uint64_t p = 0;
    return H->mem_read(at, &p, 8) == MT_OK ? p : 0;
}
static int call2(uint64_t fn, uint64_t a, uint64_t b, uint64_t *out) {
    MtCall c;
    memset(&c, 0, sizeof c);
    c.x[0] = a, c.x[1] = b;
    if (H->call_guest(fn, &c) != MT_OK) return 0;
    if (out) *out = c.x[0];
    return 1;
}
static int call(uint64_t fn, uint64_t arg, uint64_t *out) { return call2(fn, arg, 0, out); }

/* ---- the titles */
static int title_of(const Event *e) { return e->number - EV_MIN_NUMBER; }
static void titles_path(MtMod *mod, char *out, size_t n, const char *end) { snprintf(out, n, "%s/titles.tsv%s", H->data_dir(mod), end); }
static void load_titles(MtMod *mod) {
    char path[1100], line[160];
    titles_path(mod, path, sizeof path, "");
    FILE *f = fopen(path, "rb");
    if (!f) return;
    while (fgets(line, sizeof line, f)) {
        char *tab = strchr(line, '\t');
        int i = atoi(line);
        if (!tab || i < 0 || i >= TITLES) continue;
        tab[1 + strcspn(tab + 1, "\r\n")] = 0;
        snprintf(g_titles[i], sizeof g_titles[i], "%s", tab + 1);
    }
    fclose(f);
}
static void store_titles(MtMod *mod) {
    char path[1100], fresh[1110];
    titles_path(mod, path, sizeof path, ""), titles_path(mod, fresh, sizeof fresh, ".new");
    FILE *f = fopen(fresh, "wb");
    if (!f) return;
    for (int i = 0; i < TITLES; i++) if (g_titles[i][0]) fprintf(f, "%d\t%s\n", i, g_titles[i]);
    int ok = !ferror(f);
    if (fclose(f) || !ok) return;
#ifdef _WIN32
    remove(path);   /* rename does not replace a file here */
#endif
    rename(fresh, path);
}
/* the titles' table in the game's language, or 0: not loaded */
static uint64_t title_table(void) {
    uint64_t place = pointer_at(g_texts), tables = place ? pointer_at(place) : 0, titles, table = 0;
    uint32_t loaded = 0;
    if (!tables || H->mem_read(tables + G->tables, &loaded, 4) != MT_OK || loaded <= G->loaded) return 0;
    titles = pointer_at(tables + G->titles);
    return titles && call2(pointer_at(pointer_at(titles) + 0x38), titles, 0, &table) ? table : 0;
}
static uint64_t title_row(uint64_t table, int i) {
    uint64_t row = 0;
    return call2(pointer_at(pointer_at(table) + 0x30), table, (uint64_t)(TITLE_FIRST + i), &row) ? row : 0;
}
/* Once a second and before a delivery. The game loads its texts again for another language: the first place tells whether ours are in. */
static int put_titles(MtMod *mod) {
    const Event *list = NULL;
    int n = feed_events(&list);
    for (int i = 0; i < n; i++) {
        char *t = g_titles[title_of(&list[i])];
        if (strcmp(t, list[i].title)) snprintf(t, sizeof g_titles[0], "%s", list[i].title), g_titles_new = 1;
    }
    if (!g_title_memory && (!call(g_alloc, TITLES * TITLE_ROOM, &g_title_memory) || (g_title_memory & 7))) g_title_memory = 0;
    uint64_t table = g_title_memory ? title_table() : 0, first = table ? title_row(table, 0) : 0;
    if (!first) return 0;
    if (!g_titles_new && pointer_at(first + 8) == g_title_memory) return 1;
    for (int i = 0; i < TITLES; i++) {
        uint8_t text[TITLE_ROOM] = {4};
        uint64_t at = g_title_memory + (uint64_t)i * TITLE_ROOM, row = title_row(table, i);
        snprintf((char *)text + 4, sizeof text - 4, "%s", g_titles[i][0] ? g_titles[i] : "Recompia");
        if (!row || H->mem_write(at, text, sizeof text) != MT_OK || H->mem_write(row + 8, &at, 8) != MT_OK) return 0;
    }
    if (g_titles_new) store_titles(mod), g_titles_new = 0;
    return 1;
}

/* ---- the delivery */
static void put16(uint8_t *p, unsigned v) { p[0] = (uint8_t)v, p[1] = (uint8_t)(v >> 8); }
static void write_gift(const Event *e, int titled, uint8_t out[GIFT]) {
    memset(out, 0, GIFT);
    put16(out, e->number);
    out[2] = ONCE, out[3] = ITEMS, out[6] = 1, out[7] = (uint8_t)(titled ? TITLE_FIRST + title_of(e) : TITLE_SET);
    for (int i = 0; i < e->ngifts; i++) put16(out + 0xc + 6 * i, e->gifts[i].item), out[0xc + 6 * i + 2] = e->gifts[i].count;
}
/* The running events' gifts, one file each, read by the game's own code. The files are the mod's memory: taken out again before the game
   could free them. */
static int deliver(MtMod *mod, uint64_t delivery) {
    const Event *list = NULL;
    uint8_t gift[GIFT];
    uint32_t files = 0, none = 0;
    int n = feed_events(&list), day = today(), titled = put_titles(mod), ok;
    if (!g_files && (!call(g_alloc, (uint64_t)EV_MAX_EVENTS * GIFT, &g_files) || (g_files & 7))) g_files = 0;
    if (!g_files || !call(g_clear, delivery, NULL)) return -1;
    for (int i = 0; i < n && files < EV_MAX_EVENTS; i++) {
        if (!runs(&list[i], day)) continue;
        uint64_t file[2] = {g_files + (uint64_t)files * GIFT, GIFT};
        write_gift(&list[i], titled, gift);
        if (H->mem_write(file[0], gift, GIFT) != MT_OK || H->mem_write(delivery + FILES + 16 * files, file, 16) != MT_OK) return -1;
        files++;
    }
    ok = H->mem_write(delivery + NFILES, &files, 4) == MT_OK && call(g_parse, delivery, NULL);
    if (H->mem_write(delivery + NFILES, &none, 4) != MT_OK) ok = 0;
    for (uint32_t i = 0; i < files; i++) {
        const uint64_t empty[2] = {0, 0};
        H->mem_write(delivery + FILES + 16 * i, empty, 16);
    }
    return ok ? (int)files : -1;
}
static void answer(MtMod *mod) {
    uint64_t net = pointer_at(g_net);
    uint32_t kind = 0, step = 0, done = STEP_DONE;
    if (!net || H->mem_read(net + G->kind, &kind, 4) != MT_OK || kind != KIND_INTERNET) return;
    if (H->mem_read(net + G->step, &step, 4) != MT_OK || step != STEP_NEW) return;
    int n = deliver(mod, net + G->delivery);
    if (n < 0) { mt_logf(H, mod, MT_LOG_ERROR, "the gifts could not be handed to the game; it asks its own server"); return; }
    H->mem_write(net + G->step, &done, 4);
    mt_logf(H, mod, MT_LOG_INFO, "Mystery Gifts: %d handed to the game", n);
}

/* ---- telling the player */
static int received(uint64_t save, const Event *e) {
    uint8_t b = 0;
    return H->mem_read(save + G->received + (e->number >> 3), &b, 1) != MT_OK || (b >> (e->number & 7) & 1);
}
static int told(const char *id) {
    for (int i = 0; i < g_ntold; i++) if (!strcmp(g_told[i], id)) return 1;
    return 0;
}
/* not a new game: its first screens still load texts, and its opening is no place for a message */
static int played(void) {
    uint64_t save = pointer_at(g_save);
    double seconds = 0;
    return save && H->mem_read(save + G->play_time, &seconds, 8) == MT_OK && seconds >= PLAYED;
}
/* the player's own world is up: not in Link Play, no scene */
static int calm(void) {
    uint64_t gm = pointer_at(g_game_mgr), busy = 1;
    uint8_t online = 1;
    if (!gm || H->mem_read(gm + G->online, &online, 1) != MT_OK || (online & 1)) return 0;
    return call(g_busy, 0, &busy) && !(busy & 1);
}
static void tell(MtMod *mod, uint64_t frame) {
    const Event *list = NULL;
    uint64_t save = pointer_at(g_save);
    int n = feed_events(&list), day = today();
    if (!save) return;
    for (int i = 0; i < n && g_ntold < EV_MAX_EVENTS; i++) {
        if (!runs(&list[i], day) || told(list[i].id) || received(save, &list[i])) continue;
        if (!calm()) return;
        snprintf(g_told[g_ntold++], sizeof g_told[0], "%s", list[i].id);
        mt_logf(H, mod, MT_LOG_INFO, "%s: gift %u waits at a PC", list[i].id, list[i].number);
        if (CAN(notify)) {
            char text[sizeof list[i].title + sizeof list[i].text + 96];
            snprintf(text, sizeof text, "%s\n%s\nAt a PC: Get Items > Mystery Gifts > Get via Internet", list[i].title, list[i].text);
            H->notify(mod, text, 12);
        }
        g_ready_at = frame + SPACING;
        return;
    }
}

/* ---- the host's events */
static int on_loaded(MtMod *mod, const MtEvent *ev, void *user) {
    (void)mod, (void)user;
    g_ntold = 0, g_ready_at = ev->frame + SETTLE;
    return MT_EVENT_CONTINUE;
}
static int on_frame(MtMod *mod, const MtEvent *ev, void *user) {
    const MtFrameData *f = ev->data;
    (void)user;
    answer(mod);   /* every frame: the game acts on a request in the frame after it was made */
    if (f->frame % 60) return MT_EVENT_CONTINUE;
    feed_tick(H->time_ns() / 1000000000u);
    if (!g_ready_at || !played()) return MT_EVENT_CONTINUE;
    put_titles(mod);
    if (f->frame >= g_ready_at) tell(mod, f->frame);
    return MT_EVENT_CONTINUE;
}

static uint64_t function_at(uint64_t base, Fn f) {
    uint32_t word = 0;
    return H->mem_read(base + f.at + f.off, &word, 4) == MT_OK && word == f.word ? base + f.at : 0;
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host;
    for (size_t i = 0; i < sizeof k_games / sizeof k_games[0]; i++) if (!strcmp(host->game_version, k_games[i].version)) G = &k_games[i];
    if (!G) { mt_logf(host, mod, MT_LOG_WARN, "game version %s is not known to this mod", host->game_version); return MT_ERR; }
    if (!CAN(data_dir) || !CAN(time_ns)) { mt_logf(host, mod, MT_LOG_WARN, "this game build is too old for events (Modtopia API 0.11)"); return MT_ERR; }
    uint64_t base = host->module_base("main");
    if (!base || !(g_clear = function_at(base, G->clear)) || !(g_parse = function_at(base, G->parse)) || !(g_alloc = function_at(base, G->alloc)) ||
        !(g_busy = function_at(base, G->busy))) {
        mt_logf(host, mod, MT_LOG_WARN, "this build of the game is not the %s this mod knows", G->version);
        return MT_ERR;
    }
    g_net = base + G->net, g_save = base + G->save_root, g_game_mgr = base + G->game_mgr, g_texts = base + G->texts;
    load_titles(mod);
    host->subscribe(mod, "SaveLoaded", MT_PRIORITY_NORMAL, on_loaded, NULL);
    host->subscribe(mod, "FrameStart", MT_PRIORITY_NORMAL, on_frame, NULL);
    feed_start(host, mod);
    return MT_OK;
}
