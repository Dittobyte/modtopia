/* Recompia Events: what happens in the game. The events come from feed.c (GitHub's events/ folder); this file gives a running event's gifts
   to the player, once for each save's owner, through the game's own "give an item" action (what does not fit in the bag falls at the
   player's feet).
   A gift is written down as received (claimed.tsv, "id<TAB>unix time", a folder for each account) only once the game has saved after it: leaving
   without saving, or a crash, brings the older save back without the gift, and it is then given again.
   Only in the player's own world and offline: in Link Play the bag also has a copy at the other players. MIT. */
#include "events.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <direct.h>
#define SEP "\\"
#define MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define SEP "/"
#define MKDIR(p) mkdir(p, 0755)
#endif

MT_DECLARE_MOD()

/* What differs between the game's versions. The places in main are written here, not looked up by name: a host's mappings are as old as
   the host, and this mod is for every player. word: the instruction at the function's start + off, checked before it is ever called.
   player: the local player's place in the player manager, read in the give action itself; top_item: the highest item id that action
   takes; play_time: in the save, the seconds played (a double) */
typedef struct { uint32_t at, off, word; } Fn;
typedef struct {
    const char *version;
    uint32_t game_mgr, player_mgr, save_root;   /* pointers to the three */
    Fn give, busy, alloc;                       /* Contents::ActGiveItemBEA, Event::IsGlobalEventBusy, malloc */
    uint32_t area, permissions, online, autosave, player, top_item, play_time;
} Game;
static const Game k_games[] = {
    {"2.0.1", 0x3561710, 0x3561928, 0x3561930, {0x12c734, 0, 0x79400808}, {0x1176a4, 0, 0xd001a248}, {0x11445a0, 0xc, 0xf0012c28},
      0x18, 0x8c, 0x90, 0x3bb5e0, 0x30, 0x11f7, 0x4a5418},
    {"3.0.0", 0x36e3c50, 0x36e3e70, 0x36e3e78, {0x13ea14, 0, 0x79400808}, {0x127630, 0, 0x9001ade8}, {0x128a830, 0xc, 0xd0012e48},
      0x30, 0xac, 0xb0, 0x43c3c0, 0x38, 0x176f, 0x4b1d38},
};
#define ACT_GIVE_ITEM 0xbeau    /* the action's record: u32 this, u16 item at +4, u8 count at +8 */
#define SETTLE 900              /* frames from the save's load to the first gift: the world is up, the first scenes are queued */
#define PLAYED 900.0            /* seconds played before the first gift: SaveLoaded also comes on a new game's language screen, and the opening
                                   scenes are no place for one */
#define SPACING 720             /* frames between two events' gifts, so that each message can be read */
#define MAX_CLAIMS 512

typedef struct { char id[48]; long long when; int saved; } Claim;

static const MtHost *H;
static const Game *G;
static uint64_t g_game_mgr, g_player_mgr, g_save, g_give, g_busy, g_alloc, g_action;
static uint64_t g_ready_at;                     /* the frame gifts may start from; 0: no save is loaded */
static char g_dir[1024];                        /* the player's folder; empty: not known yet, nothing is given */
static Claim g_claims[MAX_CLAIMS];
static int g_nclaims, g_broken;                 /* g_broken: the player's file or the give action failed; no more gifts until the next load */
static char g_said[EV_MAX_EVENTS][48];          /* events already logged as not for this game version */
static int g_nsaid, g_explained;
static const char *g_wait;                      /* the last reason logged */

#define CAN(field) (MT_HOST_HAS(H, field) && H->field)

static int today(void) {
    time_t t = time(NULL);
    struct tm *d = localtime(&t);
    return d ? (d->tm_year + 1900) * 10000 + (d->tm_mon + 1) * 100 + d->tm_mday : 0;
}

/* ---- what the player already got */
static int claimed(const char *id) {
    for (int i = 0; i < g_nclaims; i++) if (!strcmp(g_claims[i].id, id)) return 1;
    return 0;
}
static int load_claims(void) {
    char p[1100], line[128];
    snprintf(p, sizeof p, "%s" SEP "claimed.tsv", g_dir);
    g_nclaims = 0;
    FILE *f = fopen(p, "rb");
    if (!f) return 1;   /* nothing received yet */
    while (g_nclaims < MAX_CLAIMS && fgets(line, sizeof line, f)) {
        char *tab = strchr(line, '\t');
        if (!tab || tab == line || tab - line >= (int)sizeof g_claims[0].id) continue;
        Claim *c = &g_claims[g_nclaims++];
        *tab = 0;
        snprintf(c->id, sizeof c->id, "%s", line);
        c->when = strtoll(tab + 1, NULL, 10), c->saved = 1;
    }
    int ok = !ferror(f);
    fclose(f);
    return ok;
}
/* the whole list to a new file, then in the old one's place: a crash leaves one or the other */
static int store_claims(void) {
    char p[1100], tmp[1110];
    snprintf(p, sizeof p, "%s" SEP "claimed.tsv", g_dir), snprintf(tmp, sizeof tmp, "%s.new", p);
    FILE *f = fopen(tmp, "wb");
    if (!f) return 0;
    for (int i = 0; i < g_nclaims; i++) fprintf(f, "%s\t%lld\n", g_claims[i].id, g_claims[i].when);
    int ok = !ferror(f);
    if (fclose(f)) ok = 0;
    if (!ok) return 0;
#ifdef _WIN32
    remove(p);   /* rename does not replace a file here */
#endif
    return !rename(tmp, p);
}
/* the folder of the save's owner: one account's gifts are not another's */
static int bind(MtMod *mod) {
    MtSaveIdentity id;
    const char *root = H->data_dir(mod);
    int r = CAN(save_identity) ? H->save_identity(mod, &id) : MT_ERR_VERSION;
    g_dir[0] = 0;
    if (!root || (r != MT_OK && r != MT_ERR_VERSION)) return 0;
    if (r == MT_ERR_VERSION) snprintf(g_dir, sizeof g_dir, "%s", root);
    else {
        char key[33];
        for (int i = 0; i < 16; i++) snprintf(key + 2 * i, 3, "%02x", id.account_id[i]);
        snprintf(g_dir, sizeof g_dir, "%s" SEP "accounts", root);
        MKDIR(g_dir);
        snprintf(g_dir, sizeof g_dir, "%s" SEP "accounts" SEP "%s", root, key);
        MKDIR(g_dir);
    }
    if (load_claims()) return 1;
    g_dir[0] = 0;   /* a list that cannot be read must not look like an empty one */
    return 0;
}

/* ---- the game */
/* The player's own world is up and calm: not in Link Play, no save on its way (it could have been taken before the gift), no story scene: NULL,
   or what a gift waits for */
static const char *wait_for(void) {
    uint64_t gm = 0, pm = 0, player = 0, save = 0;
    double played = 0;
    uint32_t permissions = 0, autosave = 0;
    uint8_t area = 0, online = 0;
    MtCall c;
    if (H->mem_read(g_game_mgr, &gm, 8) != MT_OK || !gm || H->mem_read(g_player_mgr, &pm, 8) != MT_OK || !pm) return "the game to be up";
    if (H->mem_read(gm + G->area, &area, 1) != MT_OK || !area) return "an area";
    if (H->mem_read(gm + G->permissions, &permissions, 4) != MT_OK || !permissions) return "the world";
    if (H->mem_read(gm + G->online, &online, 1) != MT_OK || (online & 1)) return "the end of Link Play";
    if (H->mem_read(gm + G->autosave, &autosave, 4) != MT_OK || (autosave >= 1 && autosave <= 5)) return "a save to finish";
    if (H->mem_read(pm + G->player, &player, 8) != MT_OK || !player) return "the player";
    if (H->mem_read(g_save, &save, 8) != MT_OK || !save || H->mem_read(save + G->play_time, &played, 8) != MT_OK || !(played >= PLAYED)) return "15 minutes of play";
    memset(&c, 0, sizeof c);
    if (H->call_guest(g_busy, &c) != MT_OK) return "the game's answer about its scenes";
    return c.x[0] & 1 ? "the end of a scene" : NULL;
}
/* why nothing comes yet, once for each load: the first thing to look at when a player asks */
static void explain(MtMod *mod) {
    uint64_t save = 0;
    double played = 0;
    if (H->mem_read(g_save, &save, 8) != MT_OK || !save || H->mem_read(save + G->play_time, &played, 8) != MT_OK) return;
    const Event *list = NULL;
    int n = feed_events(&list), day = today(), runs = 0;
    for (int i = 0; i < n; i++) runs += day >= list[i].starts && day <= list[i].ends;
    mt_logf(H, mod, MT_LOG_INFO, "%d events known, %d run on %d; played %.0f s%s", n, runs, day, played, played >= PLAYED ? "" : " (gifts start after 900 s)");
}
/* Game memory for the action's record, asked of the game itself once and kept: Recompia's host has no guest_alloc (it answers 0) */
static int have_action(MtMod *mod) {
    MtCall c;
    if (g_action) return 1;
    memset(&c, 0, sizeof c);
    c.x[0] = 16;
    if (H->call_guest(g_alloc, &c) == MT_OK && c.x[0] && !(c.x[0] & 7)) { g_action = c.x[0]; return 1; }
    mt_logf(H, mod, MT_LOG_ERROR, "the game gave no memory for a gift: no gifts until the next load");
    g_broken = 1;
    return 0;
}
static int give(const EvGift *g) {
    uint32_t action[4] = {ACT_GIVE_ITEM, g->item, g->count, 0};
    MtCall c;
    memset(&c, 0, sizeof c);
    c.x[0] = g_action;
    return H->mem_write(g_action, action, sizeof action) == MT_OK && H->call_guest(g_give, &c) == MT_OK;
}
/* This game version has all of the event's items (a newer one may have more) */
static int fits(MtMod *mod, const Event *e) {
    for (int i = 0; i < e->ngifts; i++) {
        if (e->gifts[i].item <= G->top_item) continue;
        for (int k = 0; k < g_nsaid; k++) if (!strcmp(g_said[k], e->id)) return 0;
        if (g_nsaid < EV_MAX_EVENTS) snprintf(g_said[g_nsaid++], sizeof g_said[0], "%s", e->id);
        mt_logf(H, mod, MT_LOG_INFO, "%s: item %u is not in game version %s", e->id, e->gifts[i].item, G->version);
        return 0;
    }
    return 1;
}
static void run(MtMod *mod, const Event *e) {
    /* noted before the first item: whatever goes wrong below, an event is never given twice into the same save */
    Claim *c = &g_claims[g_nclaims++];
    memset(c, 0, sizeof *c);
    snprintf(c->id, sizeof c->id, "%s", e->id);
    c->when = (long long)time(NULL);
    for (int i = 0; i < e->ngifts; i++) {
        if (give(&e->gifts[i])) { mt_logf(H, mod, MT_LOG_INFO, "%s: gave item %u x%u", e->id, e->gifts[i].item, e->gifts[i].count); continue; }
        mt_logf(H, mod, MT_LOG_ERROR, "%s: the game's give action could not be called for item %u", e->id, e->gifts[i].item);
        g_broken = 1;
        return;
    }
    if (!CAN(notify)) return;
    char text[sizeof e->title + sizeof e->text + 4];
    snprintf(text, sizeof text, "%s%s%s", e->title, e->text[0] ? "\n" : "", e->text);
    H->notify(mod, text, 10);
}

/* ---- the host's events */
static int on_loaded(MtMod *mod, const MtEvent *ev, void *user) {
    (void)user;
    g_broken = 0, g_explained = 0, g_wait = NULL;
    g_ready_at = ev->frame + SETTLE;
    if (bind(mod)) mt_logf(H, mod, MT_LOG_INFO, "%d event gifts received before", g_nclaims);   /* what was given and not saved is forgotten here */
    else mt_logf(H, mod, MT_LOG_WARN, "this player's list of received gifts cannot be read: no gifts now");
    return MT_EVENT_CONTINUE;
}
static int on_saved(MtMod *mod, const MtEvent *ev, void *user) {
    (void)ev, (void)user;
    int fresh = 0;
    for (int i = 0; i < g_nclaims; i++) fresh += !g_claims[i].saved;
    if (!fresh || !g_dir[0]) return MT_EVENT_CONTINUE;
    if (!store_claims()) { mt_logf(H, mod, MT_LOG_WARN, "the list of received gifts could not be written; trying again at the next save"); return MT_EVENT_CONTINUE; }
    for (int i = 0; i < g_nclaims; i++) g_claims[i].saved = 1;
    return MT_EVENT_CONTINUE;
}
static int on_frame(MtMod *mod, const MtEvent *ev, void *user) {
    const MtFrameData *f = ev->data;
    const Event *list = NULL;
    (void)user;
    if (f->frame % 60) return MT_EVENT_CONTINUE;
    feed_tick(H->time_ns() / 1000000000u);
    if (!g_ready_at || f->frame < g_ready_at || g_broken || !g_dir[0]) return MT_EVENT_CONTINUE;
    if (!g_explained) g_explained = 1, explain(mod);
    int n = feed_events(&list), day = today();
    for (int i = 0; i < n && g_nclaims < MAX_CLAIMS; i++) {
        if (day < list[i].starts || day > list[i].ends || claimed(list[i].id) || !fits(mod, &list[i])) continue;
        const char *wait = wait_for();
        if (wait != g_wait && wait) mt_logf(H, mod, MT_LOG_INFO, "%s waits for %s", list[i].id, wait);
        g_wait = wait;
        if (wait || !have_action(mod)) break;
        run(mod, &list[i]);
        g_ready_at = f->frame + SPACING;
        break;
    }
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
    if (!base || !(g_give = function_at(base, G->give)) || !(g_busy = function_at(base, G->busy)) || !(g_alloc = function_at(base, G->alloc))) {
        mt_logf(host, mod, MT_LOG_WARN, "this build of the game is not the %s this mod knows", G->version);
        return MT_ERR;
    }
    g_game_mgr = base + G->game_mgr, g_player_mgr = base + G->player_mgr, g_save = base + G->save_root;
    host->subscribe(mod, "SaveLoaded", MT_PRIORITY_NORMAL, on_loaded, NULL);
    host->subscribe(mod, "SaveWritten", MT_PRIORITY_NORMAL, on_saved, NULL);
    host->subscribe(mod, "FrameStart", MT_PRIORITY_NORMAL, on_frame, NULL);
    feed_start(host, mod);
    return MT_OK;
}
