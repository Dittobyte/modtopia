/* Community Achievements: achievements earned from what the game itself keeps count of in the loaded save, and how many players have
   each. Each row of the table below names a counter (a number in the save, or how many entries of one of its history lists are filled)
   and the amount that earns the achievement. The mod only reads the save. What is earned is kept in data_dir/earned.tsv
   ("id<TAB>unix time") and shown in data_dir/achievements.html; a message appears when one is earned.
   Each achievement has a picture (images/<id>.png in the mod's folder, from Microsoft's Fluent Emoji, MIT: images/LICENSE.txt): it is
   shown beside the message (API 0.6; the text alone on a host without pictures) and on the page (copied to data_dir/img once).
   Sharing (the "share" setting, on unless the player turns it off): the ids of the earned achievements are sent to the counting service
   (service/) under a random id made here (data_dir/player.id), and its answer says how many players have each (kept in
   data_dir/shared.tsv for the next start). Nothing else is sent.
   MIT. */
#define _CRT_RAND_S
#include <modtopia/modtopia.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <direct.h>
#define SEP "\\"
#else
#include <sys/stat.h>
#define SEP "/"
#endif

MT_DECLARE_MOD()

static const MtHost *H;
static uint64_t g_save;

/* how a counter is read from the save */
enum { K_U8, K_U16, K_U32, K_COUNT, K_MAX8 };
typedef struct {
    const char *key, *what;
    int kind;
    uint32_t off;             /* from the save's root */
    uint32_t len, stride;     /* K_COUNT: how many records of stride bytes in len bytes have a byte with a bit of mask; K_MAX8: the largest byte */
    uint8_t mask;
} Counter;
/* 2.0.1. The save's own serializers name each field and where it is in its record; in the game the player record was seen at the save
   root + 0x108, the story record at + 0x4a26a0, the play time record at + 0x4a5410. */
#define PLAYER(o) ((o) + 0x108u)
static const Counter k_counters[] = {
    {"pokedex", "Pokemon in the Pokedex", K_COUNT, PLAYER(0x6fa09c), 1024, 1, 0x01},          /* m_pokemonDexHistory: a byte of flags a species */
    {"habitats", "habitats found", K_COUNT, PLAYER(0x6f889c), 6144, 12, 0xff},                /* m_habitatHistory: 12 bytes a habitat */
    {"items", "different items found", K_COUNT, PLAYER(0x6d6071), 4600, 1, 0xff},             /* m_itemHistory: a byte of flags an item */
    {"recipes", "recipes learned", K_COUNT, PLAYER(0x6cfce4), 9000, 6, 0xff},                 /* m_recipeHistory: 6 bytes a recipe */
    {"emotes", "emotes learned", K_COUNT, PLAYER(0x6d83ec), 128, 1, 0xff},                    /* m_emoteHistory */
    {"town", "highest town level", K_MAX8, PLAYER(0x74138c), 32, 1, 0xff},                    /* m_developmentLevel: a byte a town */
    {"streak", "days played in a row", K_U8, PLAYER(0x7415d8), 0, 0, 0},                      /* m_ConsecutiveLoginDays */
    /* empty in the save these were checked with, so only "the first one" is asked of them */
    {"dishes", "dishes cooked", K_COUNT, PLAYER(0x6d200c), 101, 1, 0xff},                     /* m_cookHistory */
    {"relics", "relics found", K_COUNT, PLAYER(0x73a576), 300, 1, 0xff},                      /* m_relicHistory */
    {"photos", "photo subjects taken", K_COUNT, PLAYER(0x6faa01), 128, 1, 0xff},              /* m_photoDoneHistory */
    {"buildings", "kinds of buildings built", K_COUNT, PLAYER(0x73b0cc), 128, 1, 0xff},       /* m_buildingHistory */
    /* logged only, until their meaning is checked */
    {"crafts", "crafting counter", K_U16, PLAYER(0x7415a8), 0, 0, 0},                         /* m_craftCount */
    {"points", "challenge points", K_U32, PLAYER(0x7415a4), 0, 0, 0},                         /* m_challengePoint */
    {"trainer", "trainer level", K_U8, 0x4a26a0 + 0x1d60, 0, 0, 0},                           /* m_trainerLevel */
    {"time", "play time counter", K_U32, 0x4a5410 + 8, 0, 0, 0},                              /* m_totalTime (the low half) */
};
#define NCOUNT ((int)(sizeof k_counters / sizeof k_counters[0]))

typedef struct { const char *id, *name, *text, *counter; uint32_t need; } Achievement;
static const Achievement k_list[] = {
    {"dex_5", "New Neighbors", "Have 5 Pokemon in your Pokedex.", "pokedex", 5},
    {"dex_25", "Busy Street", "Have 25 Pokemon in your Pokedex.", "pokedex", 25},
    {"dex_50", "Full Town", "Have 50 Pokemon in your Pokedex.", "pokedex", 50},
    {"dex_100", "A Hundred Friends", "Have 100 Pokemon in your Pokedex.", "pokedex", 100},
    {"dex_200", "Professor's Pride", "Have 200 Pokemon in your Pokedex.", "pokedex", 200},
    {"habitat_5", "Home Maker", "Find 5 habitats.", "habitats", 5},
    {"habitat_25", "Landscaper", "Find 25 habitats.", "habitats", 25},
    {"habitat_50", "Habitat Expert", "Find 50 habitats.", "habitats", 50},
    {"habitat_100", "Every Kind of Home", "Find 100 habitats.", "habitats", 100},
    {"item_25", "Pockets Full", "Find 25 different items.", "items", 25},
    {"item_100", "Collector", "Find 100 different items.", "items", 100},
    {"item_250", "Hoarder", "Find 250 different items.", "items", 250},
    {"item_500", "Walking Warehouse", "Find 500 different items.", "items", 500},
    {"recipe_10", "Recipe Collector", "Learn 10 recipes.", "recipes", 10},
    {"recipe_50", "Handy", "Learn 50 recipes.", "recipes", 50},
    {"recipe_100", "Thick Recipe Book", "Learn 100 recipes.", "recipes", 100},
    {"recipe_250", "Master Crafter", "Learn 250 recipes.", "recipes", 250},
    {"emote_5", "Expressive", "Learn 5 emotes.", "emotes", 5},
    {"emote_15", "Life of the Party", "Learn 15 emotes.", "emotes", 15},
    {"town_2", "Growing Town", "Bring a town to level 2.", "town", 2},
    {"town_3", "Lively Town", "Bring a town to level 3.", "town", 3},
    {"town_5", "Thriving Town", "Bring a town to level 5.", "town", 5},
    {"streak_3", "Back Again", "Play 3 days in a row.", "streak", 3},
    {"streak_7", "A Full Week", "Play 7 days in a row.", "streak", 7},
    {"streak_30", "Part of the Routine", "Play 30 days in a row.", "streak", 30},
    {"dish_1", "Home Cooking", "Cook your first dish.", "dishes", 1},
    {"relic_1", "Treasure Hunter", "Find your first relic.", "relics", 1},
    {"photo_1", "Say Cheese", "Take your first photo of a subject.", "photos", 1},
    {"building_1", "Builder", "Build your first building.", "buildings", 1},
};
#define NLIST ((int)(sizeof k_list / sizeof k_list[0]))

static long long g_earned[NLIST];   /* unix time, 0: not yet */
static uint32_t g_value[NCOUNT];
static int g_first = 1, g_have, g_logged;
static uint64_t g_loaded;

/* the shared half */
#define SERVICE "https://achievements.pokopia-native.workers.dev"   /* COMMUNITY_ACHIEVEMENTS_URL names another for a test (a host of mod.toml's list) */
static char g_player[33];                     /* this player's random id, "" until made */
static uint32_t g_players, g_count[NLIST];    /* the service's last answer: players in all, and how many have each; 0 players: none yet */
static int g_dirty = 1, g_waiting, g_sent, g_said_shared, g_share_on;
static time_t g_last_send;
static void write_all(MtMod *mod);

static void path_of(MtMod *mod, const char *name, char *out, size_t n) { snprintf(out, n, "%s" SEP "%s", H->data_dir(mod), name); }
static int read_counter(const Counter *c, uint64_t root, uint32_t *out) {
    static uint8_t buf[9000];
    uint32_t v = 0;
    size_t n = c->kind == K_U8 ? 1 : c->kind == K_U16 ? 2 : c->kind == K_U32 ? 4 : c->len;
    if (n > sizeof buf || H->mem_read(root + c->off, buf, n) != MT_OK) return 0;
    if (c->kind == K_U8) v = buf[0];
    else if (c->kind == K_U16) v = (uint32_t)buf[0] | (uint32_t)buf[1] << 8;
    else if (c->kind == K_U32) memcpy(&v, buf, 4);
    else if (c->kind == K_MAX8) {
        for (size_t i = 0; i < n; i++)
            if (buf[i] > v) v = buf[i];
    } else
        for (size_t i = 0; i + c->stride <= n; i += c->stride) {
            int hit = 0;
            for (uint32_t k = 0; k < c->stride && !hit; k++) hit = (buf[i + k] & c->mask) != 0;
            v += (uint32_t)hit;
        }
    *out = v;
    return 1;
}
static int counter_index(const char *key) {
    for (int i = 0; i < NCOUNT; i++)
        if (!strcmp(k_counters[i].key, key)) return i;
    return -1;
}
/* an achievement's picture in the mod's own folder ("trophy" for several at once) */
static void picture_path(MtMod *mod, const char *id, char *out, size_t n) { snprintf(out, n, "%s" SEP "images" SEP "%s.png", H->mod_dir(mod), id); }
/* a message, with the picture where the host can show one */
static void say(MtMod *mod, const char *text, const char *id) {
    char p[2048];
    picture_path(mod, id, p, sizeof p);
    if (MT_HOST_HAS(H, notify_image)) H->notify_image(mod, text, 5, p);
    else H->notify(mod, text, 5);
}
/* the pictures beside the page, copied once (the page is in data_dir, the pictures came with the mod) */
static void copy_pictures(MtMod *mod) {
    char dir[2048], from[2048], to[2200];
    static char buf[1 << 16];
    path_of(mod, "img", dir, sizeof dir);
#ifdef _WIN32
    _mkdir(dir);
#else
    mkdir(dir, 0755);
#endif
    for (int i = 0; i < NLIST; i++) {
        picture_path(mod, k_list[i].id, from, sizeof from);
        snprintf(to, sizeof to, "%s" SEP "%s.png", dir, k_list[i].id);
        FILE *have = fopen(to, "rb");
        if (have) { fclose(have); continue; }
        FILE *in = fopen(from, "rb"), *out = in ? fopen(to, "wb") : NULL;
        size_t n;
        while (out && (n = fread(buf, 1, sizeof buf, in)) > 0) fwrite(buf, 1, n, out);
        if (in) fclose(in);
        if (out) fclose(out);
    }
}
static int sharing(MtMod *mod) { return g_share_on = MT_HOST_HAS(H, net_request) && H->config_bool(mod, "share"); }
/* the share of the players who have achievement i, for a sentence: "12%", "under 1%"; 0 when it is not known */
static int share_text(int i, char *out, size_t n) {
    if (!g_players || !g_share_on) return 0;
    uint32_t pct = (uint32_t)(((uint64_t)g_count[i] * 100 + g_players / 2) / g_players);
    if (pct > 100) pct = 100;
    if (!pct && g_count[i]) snprintf(out, n, "under 1%%");
    else snprintf(out, n, "%u%%", pct);
    return 1;
}
/* this player's id: read, or made from the system's random numbers the first time (1: just made) */
static int player_id(MtMod *mod) {
    char p[2048];
    unsigned char b[16];
    int ok = 0;
    if (g_player[0]) return 0;
    path_of(mod, "player.id", p, sizeof p);
    FILE *f = fopen(p, "r");
    if (f) {
        char line[64] = "";
        if (fgets(line, sizeof line, f) && strspn(line, "0123456789abcdef") == 32) memcpy(g_player, line, 32), g_player[32] = 0;
        fclose(f);
        if (g_player[0]) return 0;
    }
#ifdef _WIN32
    for (int i = 0; i < 4; i++) {
        unsigned int v = 0;
        ok = rand_s(&v) == 0;
        memcpy(b + 4 * i, &v, 4);
        if (!ok) break;
    }
#else
    if ((f = fopen("/dev/urandom", "rb"))) ok = fread(b, 1, 16, f) == 16, fclose(f);
#endif
    if (!ok) return 0;   /* no id, no sharing */
    for (int i = 0; i < 16; i++) snprintf(g_player + 2 * i, 3, "%02x", b[i]);
    if ((f = fopen(p, "w"))) fprintf(f, "%s\n", g_player), fclose(f);
    return 1;
}
/* the service's answer: { "players": n, "earned": { "<id>": n, ... } } */
static void on_answer(MtMod *mod, int status, const char *body, size_t n, void *user) {
    int have = 0;
    for (int i = 0; i < NLIST; i++) have += g_earned[i] != 0;
    g_waiting = 0;
    if (status == 200 && have == g_sent) g_dirty = 0;   /* 429 (too soon) and failures: again later */
    const char *pl = strstr(body, "\"players\":");
    if (!pl) {
        if (status != 200) mt_logf(H, mod, MT_LOG_INFO, "the counting service did not answer (%d): your own achievements work as before", status);
        return;
    }
    g_players = (uint32_t)strtoul(pl + 10, NULL, 10);
    for (int i = 0; i < NLIST; i++) {
        char key[80];
        snprintf(key, sizeof key, "\"%s\":", k_list[i].id);
        const char *at = strstr(body, key);
        g_count[i] = at ? (uint32_t)strtoul(at + strlen(key), NULL, 10) : 0;
    }
    if (!g_said_shared) g_said_shared = 1, mt_logf(H, mod, MT_LOG_INFO, "shared: %u players counted", g_players);
    char path[2048];
    path_of(mod, "shared.tsv", path, sizeof path);
    FILE *f = fopen(path, "w");
    if (f) {
        fprintf(f, "players\t%u\n", g_players);
        for (int i = 0; i < NLIST; i++) fprintf(f, "%s\t%u\n", k_list[i].id, g_count[i]);
        fclose(f);
    }
    write_all(mod);
}
/* reports what is earned when there is something new (and once a session, for the counts): at most one a minute */
static void report(MtMod *mod) {
    static char body[2048];
    char url[512];
    const char *base = getenv("COMMUNITY_ACHIEVEMENTS_URL");
    time_t now = time(NULL);
    if (!sharing(mod) || !g_player[0] || g_waiting || !g_dirty || now - g_last_send < 60) return;
    size_t at = (size_t)snprintf(body, sizeof body, "{\"player\":\"%s\",\"game\":\"%s\",\"earned\":[", g_player, H->game_version ? H->game_version : "");
    int have = 0;
    for (int i = 0; i < NLIST && at < sizeof body - 80; i++)
        if (g_earned[i]) at += (size_t)snprintf(body + at, sizeof body - at, "%s\"%s\"", have++ ? "," : "", k_list[i].id);
    snprintf(body + at, sizeof body - at, "]}");
    snprintf(url, sizeof url, "%s/api/report", base && base[0] ? base : SERVICE);
    g_last_send = now;
    if (H->net_request(mod, "POST", url, body, on_answer, NULL) == MT_OK) g_waiting = 1, g_sent = have;
}
static void load(MtMod *mod) {
    char p[2048], line[256];
    path_of(mod, "earned.tsv", p, sizeof p);
    FILE *f = fopen(p, "r");
    if (!f) return;
    g_first = 0;
    while (fgets(line, sizeof line, f)) {
        char *tab = strchr(line, '\t');
        if (!tab) continue;
        *tab = 0;
        for (int i = 0; i < NLIST; i++)
            if (!strcmp(k_list[i].id, line)) g_earned[i] = atoll(tab + 1);
    }
    fclose(f);
    /* the counts the service last gave */
    path_of(mod, "shared.tsv", p, sizeof p);
    if (!(f = fopen(p, "r"))) return;
    while (fgets(line, sizeof line, f)) {
        char *tab = strchr(line, '\t');
        if (!tab) continue;
        *tab = 0;
        if (!strcmp(line, "players")) g_players = (uint32_t)strtoul(tab + 1, NULL, 10);
        for (int i = 0; i < NLIST; i++)
            if (!strcmp(k_list[i].id, line)) g_count[i] = (uint32_t)strtoul(tab + 1, NULL, 10);
    }
    fclose(f);
}
static void write_all(MtMod *mod) {
    char p[2048], tmp[2100];
    int got = 0;
    path_of(mod, "earned.tsv", p, sizeof p);
    snprintf(tmp, sizeof tmp, "%s.new", p);
    FILE *f = fopen(tmp, "w");
    if (f) {
        for (int i = 0; i < NLIST; i++)
            if (g_earned[i]) fprintf(f, "%s\t%lld\n", k_list[i].id, g_earned[i]), got++;
        if (!fclose(f)) remove(p), rename(tmp, p);
    }
    path_of(mod, "achievements.html", p, sizeof p);
    snprintf(tmp, sizeof tmp, "%s.new", p);
    if (!(f = fopen(tmp, "w"))) return;
    fprintf(f, "<!doctype html><meta charset=\"utf-8\"><title>Pokopia: achievements</title>\n"
               "<style>body{font:16px system-ui,sans-serif;max-width:680px;margin:40px auto;padding:0 16px}li{margin:10px 0;list-style:none}"
               "ul{padding:0}li{display:flex;gap:14px;align-items:center}li img{flex:none}.no{opacity:.55}.no img{filter:grayscale(1)}"
               "small{display:block}progress{width:160px}</style>\n<h1>Achievements</h1>\n<p>%d of %d earned.</p>\n", got, NLIST);
    if (g_players) fprintf(f, "<p>Compared with %u players who share theirs.</p>\n", g_players);
    fprintf(f, "<ul>\n");
    for (int pass = 0; pass < 2; pass++)   /* the earned ones first */
        for (int i = 0; i < NLIST; i++) {
            if ((g_earned[i] != 0) == pass) continue;
            int c = counter_index(k_list[i].counter);
            uint32_t v = c >= 0 ? g_value[c] : 0;
            char pct[24], who[64] = "";
            if (share_text(i, pct, sizeof pct)) snprintf(who, sizeof who, " %s of players have it.", pct);
            if (g_earned[i]) {
                char day[32] = "";
                time_t t = (time_t)g_earned[i];
                struct tm *tm = localtime(&t);
                if (tm) strftime(day, sizeof day, "%Y-%m-%d", tm);
                fprintf(f, "<li><img src=\"img/%s.png\" width=\"56\" height=\"56\" alt=\"\"><div><b>%s</b><small>%s Earned %s.%s</small></div></li>\n", k_list[i].id,
                        k_list[i].name, k_list[i].text, day, who);
            } else
                fprintf(f, "<li class=\"no\"><img src=\"img/%s.png\" width=\"56\" height=\"56\" alt=\"\"><div><b>%s</b><small>%s%s</small>"
                           "<progress max=\"%u\" value=\"%u\"></progress> %u / %u</div></li>\n", k_list[i].id, k_list[i].name, k_list[i].text,
                        who, k_list[i].need, v < k_list[i].need ? v : k_list[i].need, v, k_list[i].need);
        }
    fprintf(f, "</ul>\n<p><small>Written by the Community Achievements mod for Modtopia. Pictures: Microsoft Fluent Emoji (MIT licence).</small></p>\n");
    if (!fclose(f)) remove(p), rename(tmp, p);
}
static void check(MtMod *mod) {
    uint64_t root = 0;
    int fresh = 0, last = -1;
    sharing(mod);
    if (H->mem_read(g_save, &root, 8) != MT_OK || !root) return;
    for (int i = 0; i < NCOUNT; i++)
        if (!read_counter(&k_counters[i], root, &g_value[i])) return;
    if (!g_logged) {
        g_logged = 1;
        for (int i = 0; i < NCOUNT; i++) mt_logf(H, mod, MT_LOG_INFO, "%s: %u", k_counters[i].what, g_value[i]);
    }
    for (int i = 0; i < NLIST; i++) {
        int c = counter_index(k_list[i].counter);
        if (g_earned[i] || c < 0 || g_value[c] < k_list[i].need) continue;
        g_earned[i] = (long long)time(NULL);
        fresh++, last = i;
        mt_logf(H, mod, MT_LOG_INFO, "earned: %s (%s)", k_list[i].name, k_list[i].id);
    }
    if (fresh && H->config_bool(mod, "messages") && MT_HOST_HAS(H, notify)) {
        char msg[200], pct[24];
        /* a save that was played before the mod came: one message for all of it */
        if (g_first || fresh > 1) snprintf(msg, sizeof msg, "%d achievements earned so far", fresh);
        else if (share_text(last, pct, sizeof pct)) snprintf(msg, sizeof msg, "Achievement: %s (%s of players have it)", k_list[last].name, pct);
        else snprintf(msg, sizeof msg, "Achievement: %s", k_list[last].name);
        say(mod, msg, g_first || fresh > 1 ? "trophy" : k_list[last].id);
    }
    if (fresh || !g_have) write_all(mod);
    if (fresh) g_dirty = 1;
    g_first = 0, g_have = 1;
    report(mod);
}
static int on_loaded(MtMod *mod, const MtEvent *ev, void *user) {
    g_loaded = ev->frame, g_logged = 0;
    return MT_EVENT_CONTINUE;
}
static int on_saved(MtMod *mod, const MtEvent *ev, void *user) {
    if (g_loaded) check(mod);
    return MT_EVENT_CONTINUE;
}
static int on_frame(MtMod *mod, const MtEvent *ev, void *user) {
    const MtFrameData *f = ev->data;
    if (!g_loaded) return MT_EVENT_CONTINUE;
    /* the first time sharing is on: the player's id is made, and a message says what is shared (5 s after the save is loaded, before
       anything is sent) */
    if (f->frame >= g_loaded + 300 && f->frame % 60 == 0 && !g_player[0] && sharing(mod) && player_id(mod) && MT_HOST_HAS(H, notify))
        H->notify(mod, "Your achievements are shared with other players, without your name. F1 > Mods turns it off.", 8);
    /* from 15 s after the save is loaded (the world is up by then), every 10 s */
    if (f->frame >= g_loaded + 900 && (f->frame - g_loaded) % 600 == 300) check(mod);
    return MT_EVENT_CONTINUE;
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host;
    if (!MT_HOST_HAS(host, data_dir)) { mt_logf(host, mod, MT_LOG_WARN, "this game build has no folder for mods' own files (Modtopia API 0.2)"); return MT_ERR; }
    if (!(g_save = host->resolve(mod, "SaveRoot"))) { mt_logf(host, mod, MT_LOG_WARN, "this game version's save is not in the mappings"); return MT_ERR; }
    load(mod);
    copy_pictures(mod);
    host->subscribe(mod, "SaveLoaded", MT_PRIORITY_LOW, on_loaded, NULL);
    host->subscribe(mod, "SaveWritten", MT_PRIORITY_LOW, on_saved, NULL);
    host->subscribe(mod, "FrameStart", MT_PRIORITY_LOW, on_frame, NULL);
    return MT_OK;
}
