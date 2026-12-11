/* Community Achievements: achievements earned from what the game itself keeps count of in the loaded save, and how many players have
   each. Each row of the table below names a counter (a number in the save, or how many entries of one of its history lists are filled)
   and the amount that earns the achievement. The mod only reads the save.
   Each player's achievements are their own (0.4.2): the player's files are in data_dir/accounts/<key>/, the key being the save identity
   (the selected account, 32 hex digits as the host's account folders name it). On a host without save identities (Modtopia's own SDK
   ends at API 0.6) they stay in data_dir, as before. Until the identity is known no player's file is read or written. The first player
   seen after the update keeps the progress so far: when no accounts/ folder exists yet, the files below are copied from data_dir into
   theirs (0.4.3; data_dir keeps them for an older version).
   The player's files: what is earned in earned.tsv ("id<TAB>unix time"), shown in achievements.html; a message appears when one is
   earned. All of it in one file for other programs is achievements.json: a list with an object an achievement, in the table's order
   ("id", "name", "description", "unlocked", "unlockTime" (unix time), "progress" and "total", "rarity" (the percent of the sharing
   players who have it) and "unlockedIcon" (the picture, from the file's folder); null where a value is not known). What is counted
   while playing is in tracked.tsv, the random id for sharing in player.id.
   Shared by every player, in data_dir: the whole list in list.tsv for other programs (the app's Home): "id<TAB>name<TAB>text<TAB>need<TAB>
   value" a line, in the table's order, the value being the counter at the last check of whoever played last (empty while it was never
   read); a line starting with # is a comment. The service's counts in shared.tsv, and the pictures in img/.
   Each achievement has a picture (images/<id>.png in the mod's folder: our own pixel art, made by images/make_pixel_art.py): it is
   shown beside the message (API 0.6; the text alone on a host without pictures) and on the page (copied to data_dir/img once).
   Sharing (the "share" setting, on unless the player turns it off): the ids of the earned achievements are sent to the counting service
   (service/) under a random id made here (player.id, one for each player), and its answer says how many players have each (kept in
   data_dir/shared.tsv for the next start). Nothing else is sent.
   MIT. */
#define _CRT_RAND_S
#include <modtopia/modtopia.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#ifdef _WIN32
#include <direct.h>
#include <io.h>
#define SEP "\\"
#else
#include <dirent.h>
#include <sys/stat.h>
#define SEP "/"
#endif

MT_DECLARE_MOD()

static const MtHost *H;
/* the host has the call: new enough for the field, and it is not NULL (a host that cannot do it) */
#define CAN(field) (MT_HOST_HAS(H, field) && H->field)
static uint64_t g_save;

/* how a counter is read from the save */
enum { K_U8, K_U16, K_U32, K_COUNT, K_MAX8, K_BITS, K_SCENES, K_SET, K_RECS, K_MIN8, K_MOVESDAY, K_TRACKED, K_FIELDS, K_RECS_BITS };
typedef struct {
    const char *key, *what;
    int kind;
    uint32_t off;             /* from the save's root */
    uint32_t len, stride;     /* K_COUNT: how many records of stride bytes in len bytes have a byte with a bit of mask; K_RECS_BITS: records
                                 whose first byte has a bit of mask; K_MAX8: the largest byte;
                                 K_BITS: the bits set in len bytes; K_SCENES: scene bits for ids 1..len*8-1; K_SET: 1 when any of len bytes is not 0; K_RECS: the records of
                                 stride bytes whose byte at mask (an index here) is not 0; K_MIN8: the smallest of len bytes; K_MOVESDAY: the most moves
                                 used in one day (the computer's date), from the moves' use counts, counted from the mod's install; K_TRACKED: one of the
                                 values counted while playing (stride: which); K_FIELDS: of len records of stride bytes, those whose
                                 field at off (mask: 1 or 2 bytes) is not 0, read field by field (tables too big to read whole) */
    uint8_t mask;
} Counter;
/* 2.0.1. The save's own serializers name each field and where it is in its record (the player record's at main+0x5ca320, the story
   record's at main+0x5d7520); in the game the player record was seen at the save root + 0x108, the story record at + 0x4a26a0, the play
   time record at + 0x4a5410. */
#define PLAYER(o) ((o) + 0x108u)
#define STORY(o) ((o) + 0x4a26a0u)
#define STAGE(o) ((o) + 0x7419b0u)   /* the current place's record (its serializer at main+0x5d2c40; its weather byte is the one Weather::Set writes) */
static const Counter k_counters[] = {
    {"pokedex", "Pokemon in the Pokedex", K_COUNT, PLAYER(0x6fa09c), 1024, 1, 0x01},          /* m_pokemonDexHistory: a byte of flags a species */
    {"habitats", "habitats found", K_COUNT, PLAYER(0x6f889c), 6144, 12, 0xff},                /* m_habitatHistory: 12 bytes a habitat */
    {"recipes", "recipes learned", K_COUNT, PLAYER(0x6cfce4), 9000, 6, 0xff},                 /* m_recipeHistory: 6 bytes a recipe */
    {"town", "highest town level", K_MAX8, PLAYER(0x74138c), 32, 1, 0xff},                    /* m_developmentLevel: a byte a town */
    {"relics", "relics found", K_COUNT, PLAYER(0x73a576), 300, 1, 0xff},                      /* m_relicHistory */
    {"buildings", "kinds of buildings built", K_COUNT, PLAYER(0x73b0cc), 128, 1, 0xff},       /* m_buildingHistory */
    {"dexread", "Pokedex entries read", K_COUNT, PLAYER(0x6fa49c), 1024, 1, 0xff},            /* m_pokemonDexReadHistory */
    {"pickups", "things picked up by hand", K_U8, PLAYER(0x7415aa), 0, 0, 0},                 /* m_pickUpDropItemByHandCount (one byte) */
    {"watergun", "Water Gun uses", K_U32, PLAYER(0x6d81e4 + 3 * 8), 0, 0, 0},                 /* m_pokeSkillHistory: move 3 is Water Gun (seen in the game) */
    {"mud", "mud blocks cleared", K_U8, STORY(0x1d61), 0, 0, 0},                              /* m_removeMudBlockNum (one byte) */
    {"unown", "Unown puzzle pieces", K_BITS, PLAYER(0x7415e6), 4, 0, 0},                      /* m_unownPuzzlePiece: a bit a piece */
    {"cloud", "Cloud Island set up", K_SET, PLAYER(0x741608), 8, 0, 0},                       /* m_MyCloudStageCreateTime */
    {"crops", "kinds of crops grown", K_COUNT, PLAYER(0x6d726c), 1024, 1, 0xff},              /* m_cropHistory */
    /* read for the achievements still to be checked against a save from late in the game (shown with COMMUNITY_ACHIEVEMENTS_ALL=1) */
    {"dishes", "dishes cooked", K_COUNT, PLAYER(0x6d200c), 101, 1, 0xff},                     /* m_cookHistory */
    {"memory", "memory pieces", K_COUNT, PLAYER(0x73a44a), 300, 1, 0xff},                     /* m_memoryPieceHistory_v2 */
    {"gates", "gates", K_COUNT, PLAYER(0x73b0a2), 32, 1, 0xff},                               /* m_gateHistory */
    {"places", "places visited", K_RECS, PLAYER(0x6d766c), 1664, 52, 1},                      /* m_stageHistoryVer2: 52 bytes a place, visited at 1 (the name at 4 is set for unvisited places too) */
    {"moves", "moves learned", K_RECS, PLAYER(0x6d81e4), 512, 8, 4},                          /* m_pokeSkillHistory: a move's uses (32 bits), learned (32) */
    {"wasteland", "Withered Wasteland's level", K_U8, PLAYER(0x74138c + 1), 0, 0, 0},         /* m_developmentLevel: a byte a place, as in the places' list */
    {"beach", "Bleak Beach's level", K_U8, PLAYER(0x74138c + 2), 0, 0, 0},
    {"ridges", "Rocky Ridges' level", K_U8, PLAYER(0x74138c + 3), 0, 0, 0},
    {"skylands", "Sparkling Skylands' level", K_U8, PLAYER(0x74138c + 4), 0, 0, 0},
    {"regions", "the lowest level of the four regions", K_MIN8, PLAYER(0x74138c + 1), 4, 0, 0},
    {"skyvisit", "Sparkling Skylands visited", K_SET, PLAYER(0x6d766c + 52 * 4 + 1), 1, 0, 0},   /* the place's visited byte */
    {"cloudvisit", "a Cloud Island visited", K_SET, PLAYER(0x6d766c + 52 * 17 + 1), 1, 0, 0},
    {"movesday", "most moves used in one day", K_MOVESDAY, PLAYER(0x6d81e4), 512, 8, 0},
    {"night", "regions visited at night", K_TRACKED, 0, 0, 0, 0},
    {"rain", "regions visited in the rain", K_TRACKED, 0, 0, 1, 0},
    {"speedday", "most regions visited in one day", K_TRACKED, 0, 0, 2, 0},
    {"midnight", "Water Gun used between midnight and 1 AM", K_TRACKED, 0, 0, 3, 0},
    {"peace", "most minutes played without a move", K_TRACKED, 0, 0, 4, 0},
    {"outfit", "most outfit changes in one day", K_TRACKED, 0, 0, 5, 0},
    {"walked", "metres walked", K_TRACKED, 0, 0, 6, 0},
    {"peaks", "regions with a 40 m climb", K_TRACKED, 0, 0, 7, 0},
    {"clothes", "different clothes worn", K_TRACKED, 0, 0, 8, 0},
    {"none", "still to be found", K_TRACKED, 0, 0, 99, 0},                                   /* the in-progress rows: always 0 */
    {"visitors", "players who visited your island", K_TRACKED, 0, 0, 9, 0},
    {"islands", "other players' islands visited", K_TRACKED, 0, 0, 10, 0},
    {"party", "most visitors at once", K_TRACKED, 0, 0, 11, 0},
    {"together", "minutes played with other players", K_TRACKED, 0, 0, 12, 0},
    {"thankful", "Pokemon thankful to you", K_FIELDS, 0x120 + 0x2e, 1050, 384, 2},           /* the characters' friend records: m_nThankPoint */
    {"pcroads", "Pokemon Centers with their road", K_FIELDS, 0x754188 + 0x38, 1050, 72, 1},   /* m_isPokemonCenterRoadCheckOk, a record a character */
    {"firstquest", "the first story quest", K_U8, STORY(0x1060 + 2), 0, 0, 0},                 /* m_storyQuestHistoryVer2: 16 bits a quest, 4 when done */
    {"tutorials", "tutorials seen", K_COUNT, PLAYER(0x6d7cec), 1024, 1, 0xff},                /* m_tutorialHistory */
    {"skits", "story scenes seen", K_BITS, STORY(0x64c), 500, 0, 0},                          /* m_playedContentsSkitFlag: a bit a scene */
    {"storyq", "story quests", K_COUNT, STORY(0x1060), 2048, 1, 0xff},                        /* m_storyQuestHistoryVer2 */
    /* logged only, until their meaning is checked */
    {"items", "different items found", K_COUNT, PLAYER(0x6d6071), 4600, 1, 0xff},             /* m_itemHistory: a byte of flags an item (Glowing Collector) */
    {"crafts", "crafting counter", K_U16, PLAYER(0x7415a8), 0, 0, 0},                         /* m_craftCount */
    {"points", "challenge points", K_U32, PLAYER(0x7415a4), 0, 0, 0},                         /* m_challengePoint */
    {"trainer", "trainer level", K_U8, STORY(0x1d60), 0, 0, 0},                               /* m_trainerLevel */
    {"time", "play time counter", K_U32, 0x4a5410 + 8, 0, 0, 0},                              /* m_totalTime (the low half) */
};
#define NCOUNT ((int)(sizeof k_counters / sizeof k_counters[0]))
static int g_is_300;
/* 3.0.0 offsets are the explicitly mapped Save fields in mappings/3.0.0.toml. */
static const Counter k_counters_300[] = {
    {"habitats", "habitats found", K_RECS_BITS, 0x71667c, 6000, 12, 0x01},
    {"recipes", "recipes learned", K_RECS_BITS, 0x6ed4d0, 9000, 6, 0x02},
    {"town", "highest town level", K_MAX8, 0x75f34c, 32, 1, 0xff},
    {"memory", "memory pieces", K_COUNT, 0x75822a, 300, 1, 0x01},
    {"tutorials", "tutorials seen", K_RECS_BITS, 0x6f5a4d, 1004, 2, 0x01},
    {"skits", "story scenes seen", K_SCENES, 0x4a2cec, 375, 0, 0},
};

/* The list (2026-11-12) is the community's 87 from a fan guide, kept where the game has the thing: as written where the save counts it,
   else the closest thing it does count; DESIGN.md has all 87 and which wait for what. WAIT: the field's meaning or the game's total is still
   to be checked against a save from late in the game; such a row is left out (not shown, earned or shared) unless
   COMMUNITY_ACHIEVEMENTS_ALL=1, and a need of 0 is the total still to be found. */
#define WAIT 1     /* still to be checked against a late save: left out unless COMMUNITY_ACHIEVEMENTS_ALL=1 */
#define SOON 2     /* in progress: shown as such, never earned or shared (what it counts is still to be found) */
#define ONLINE 3   /* counted from the Link Play session: live on a host with Link Play for mods (API 0.8), in progress without it */
typedef struct { const char *id, *name, *text, *counter; uint32_t need; int wait; } Achievement;
static const Achievement k_list[] = {
    /* story */
    {"fresh_start", "Fresh Start", "Finish the first story quest.", "firstquest", 4, 0},
    {"first_habitat", "First Habitat", "Make your first habitat.", "habitats", 1, 0},
    {"willows_trust", "Professor's Trust", "See 300 story scenes.", "skits", 300, 0},   /* the guide's Willow is not in the game; a finished save had 667 */
    {"wasteland_restored", "Wasteland Restored", "Restore Withered Wasteland to level 5.", "wasteland", 5, 0},
    {"beach_reclaimed", "Beach Reclaimed", "Restore Bleak Beach to level 5.", "beach", 5, 0},
    {"ridges_conquered", "Ridges Conquered", "Restore Rocky Ridges to level 5.", "ridges", 5, 0},
    {"sky_touched", "Sky Touched", "Restore Sparkling Skylands to level 5.", "skylands", 5, 0},
    {"identity_revealed", "Identity Revealed", "Reach Sparkling Skylands, the last region.", "skyvisit", 1, 0},
    {"world_restored", "World Restored", "Restore all four regions to level 5.", "regions", 5, 0},
    {"the_choice", "The Choice", "Take on the story's final challenge.", "none", 0, SOON},
    {"true_ending", "True Ending", "See the credits.", "none", 0, SOON},
    {"new_beginning", "New Beginning", "Play on after the credits.", "none", 0, SOON},
    {"the_last_shimmer", "The Last Shimmer", "Finish every story quest.", "none", 0, SOON},
    /* exploration */
    {"first_steps", "First Steps", "Visit 2 places.", "places", 2, 0},
    {"wanderer", "Wanderer", "Visit 4 places.", "places", 4, 0},
    {"cartographer", "Cartographer", "Visit 7 places.", "places", 7, 0},
    {"world_walker", "World Walker", "Walk 10 kilometres.", "walked", 10000, 0},   /* counted while playing */
    {"peak_climber", "Peak Climber", "Climb 40 m in one go in each of the four regions.", "peaks", 4, 0},
    {"night_owl", "Night Owl", "Visit all four regions at night.", "night", 4, 0},
    {"storm_chaser", "Storm Chaser", "Visit all four regions in the rain.", "rain", 4, 0},   /* the four regions, Palette Town, a Dream Island, a Cloud Island */
    {"hidden_path", "Hidden Path", "Find your first Mysterious Slate.", "unown", 1, 0},
    {"secret_keeper", "Secret Keeper", "Find all 27 Mysterious Slates.", "unown", 27, 0},   /* the guides: 27 slates for the Unown wall */
    {"glowing_collector", "Glowing Collector", "Find 100 different items.", "items", 100, 0},   /* not "pickups": one byte, 67 on a finished save */
    {"lore_hunter", "Lore Hunter", "Read 30 Pokedex entries.", "dexread", 30, 0},
    {"bridge_builder", "Bridge Builder", "Clear away 50 blocks of mud.", "mud", 50, 0},   /* the save keeps at most 99 */
    {"shortcut_finder", "Shortcut Finder", "Find every gate.", "gates", 0, SOON},
    {"cave_explorer", "Cave Explorer", "Explore a cave.", "none", 0, SOON},
    {"deep_diver", "Deep Diver", "Dive under the water.", "none", 0, SOON},
    /* collection */
    {"first_friend", "First Friend", "Add your first Pokemon to the Pokedex.", "pokedex", 1, 0},
    {"growing_community", "Growing Community", "Have 25 Pokemon in your Pokedex.", "pokedex", 25, 0},
    {"bustling_island", "Bustling Island", "Have 100 Pokemon in your Pokedex.", "pokedex", 100, 0},
    {"full_house", "Full House", "Have 150 Pokemon in your Pokedex.", "pokedex", 150, 0},   /* a finished save had 183 */
    {"dex_complete", "Dex Complete", "Have all 300 Pokemon of the Pokedex.", "pokedex", 300, 0},   /* the main Pokedex numbers 300 */
    {"recipe_collector", "Recipe Collector", "Learn 100 recipes.", "recipes", 100, 0},
    {"master_crafter", "Master Crafter", "Learn 250 recipes.", "recipes", 250, 0},   /* "every": the guides say 714 or 884 */
    {"fossil_hunter", "Fossil Hunter", "Find 8 relics.", "relics", 8, 0},
    {"fashion_forward", "Fashion Forward", "Try on 15 different clothes.", "clothes", 15, 0},   /* counted while playing, from the outfit */
    {"transformation_master", "Transformation Master", "Learn 10 moves.", "moves", 10, 0},   /* the guides: 14; a finished save had 12 */
    {"life_coin_hoarder", "Life Coin Hoarder", "Save up Life Coins.", "none", 0, SOON},
    /* building */
    {"home_sweet_home", "Home Sweet Home", "Put up your first building.", "buildings", 1, 0},
    {"habitat_creator", "Habitat Creator", "Make 5 kinds of habitat.", "habitats", 5, 0},
    {"master_builder", "Master Builder", "Make 15 kinds of habitat.", "habitats", 15, 0},
    {"architect", "Architect", "Make all 209 habitats of the main game.", "habitats", 209, 0},   /* 209 without events and expansions */
    {"island_rating_3", "Island Rating 3", "Bring a town to level 3.", "town", 3, 0},
    {"island_rating_5", "Island Rating 5", "Bring a town to level 5.", "town", 5, 0},
    {"path_network", "Path Network", "Connect the road to the Pokemon Center in 4 towns.", "pcroads", 4, 0},   /* a finished save had 5 */
    {"first_wall", "First Wall", "Place your first block.", "none", 0, SOON},
    {"block_placer", "Block Placer", "Place 100 blocks.", "none", 0, SOON},
    {"mega_builder", "Mega Builder", "Place 1000 blocks.", "none", 0, SOON},
    {"block_artist", "Block Artist", "Place 10 kinds of blocks.", "none", 0, SOON},
    {"furniture_fanatic", "Furniture Fanatic", "Place 50 pieces of furniture.", "none", 0, SOON},
    {"interior_designer", "Interior Designer", "Decorate a room.", "none", 0, SOON},
    {"room_designer", "Room Designer", "Finish a room for a Pokemon.", "none", 0, SOON},
    {"outdoor_artisan", "Outdoor Artisan", "Polish things outdoors.", "none", 0, SOON},
    /* social */
    {"cloud_pioneer", "Cloud Pioneer", "Visit a Cloud Island.", "cloudvisit", 1, 0},   /* its own island's field was 0 on a finished save */
    /* counted while playing, from the Link Play session (Modtopia API 0.8) */
    {"first_visitor", "First Visitor", "Have a visitor on your island.", "visitors", 1, ONLINE},
    {"world_traveler", "World Traveler", "Visit 5 other players' islands.", "islands", 5, ONLINE},
    {"party_host", "Party Host", "Have 3 visitors on your island at once.", "party", 3, ONLINE},
    {"coop_builder", "Co-op Builder", "Play together with other players for an hour.", "together", 60, ONLINE},
    {"trader", "Trader", "Trade with another player.", "none", 0, SOON},
    {"market_maven", "Market Maven", "Buy from another player's shop.", "none", 0, SOON},
    {"gift_giver", "Gift Giver", "Give a gift to another player.", "none", 0, SOON},
    /* farming */
    {"first_harvest", "First Harvest", "Grow your first crop.", "crops", 1, 0},
    {"crop_diversity", "Crop Diversity", "Grow 5 kinds of crops.", "crops", 5, 0},   /* about 5 crops and 6 berries in the game */
    {"seed_saver", "Seed Saver", "Grow 8 kinds of crops.", "crops", 8, 0},   /* a finished save had 8 */
    {"fertilizer_master", "Fertilizer Master", "Use Water Gun 50 times.", "watergun", 50, 0},   /* a finished save had 1018 */
    {"midnight_harvest", "Midnight Harvest", "Use Water Gun between midnight and 1 AM.", "midnight", 1, 0},
    {"perfect_farm", "Perfect Farm", "Fill a whole field with crops.", "none", 0, SOON},
    {"farmers_dozen", "Farmer's Dozen", "Harvest 12 crops.", "none", 0, SOON},
    {"agricultural_expert", "Agricultural Expert", "Harvest 100 crops.", "none", 0, SOON},
    /* hidden */
    {"master_chef", "Master Chef", "Cook 24 different dishes.", "dishes", 24, 0},   /* 24 recipes (34 with smoothies, by one guide) */
    {"dittos_memory", "Ditto's Memory", "Find 10 memory pieces.", "memory", 10, 0},   /* a finished save had 77 */
    {"full_transform", "Full Transform", "Use 6 different moves in one day.", "movesday", 6, 0},   /* counted while playing */
    {"speed_runner", "Speed Runner", "Visit all four regions in one day.", "speedday", 4, 0},
    {"peaceful_day", "Peaceful Day", "Play for 30 minutes without using a move.", "peace", 30, 0},
    {"fashion_show", "Fashion Show", "Change your outfit 10 times in one day.", "outfit", 10, 0},
    {"generous_spirit", "Generous Spirit", "Make 25 Pokemon thankful.", "thankful", 25, 0},   /* a finished save had 29 */
};
#define NLIST ((int)(sizeof k_list / sizeof k_list[0]))
static int g_all;   /* COMMUNITY_ACHIEVEMENTS_ALL=1: the rows still to be checked too */
static int g_online;   /* this host carries Link Play for mods: the ONLINE rows count */
static int achievement_supported(int i);
#define SHOWN(i) (achievement_supported(i) && (g_all || k_list[i].wait != WAIT))
#define LIVE(i) (!k_list[i].wait || (k_list[i].wait == ONLINE && g_online))   /* earned, counted and shared */

static long long g_earned[NLIST];   /* unix time, 0: not yet */
static uint32_t g_value[NCOUNT];
static uint8_t g_known[NCOUNT];     /* the value was read: from the save, or from the last session's list.tsv */
static uint8_t g_used[NCOUNT];      /* an achievement asks for this counter */
static int g_first = 1, g_have, g_logged;
static uint64_t g_loaded;

/* the shared half */
#define SERVICE "https://achievements.pokopia-native.workers.dev"   /* COMMUNITY_ACHIEVEMENTS_URL names another for a test (a host of mod.toml's list) */
static char g_player[33];                     /* this player's random id, "" until made */
static uint32_t g_players, g_count[NLIST];    /* the service's last answer: players in all, and how many have each; 0 players: none yet */
static int g_dirty = 1, g_waiting, g_sent, g_said_shared, g_share_on;
static unsigned g_gen;                        /* counts the players bound this run: an answer for an earlier one does not count */
static time_t g_last_send;
static void write_all(MtMod *mod);

/* a shared file, in data_dir */
static void path_of(MtMod *mod, const char *name, char *out, size_t n) { snprintf(out, n, "%s" SEP "%s", H->data_dir(mod), name); }
/* a file of the player's own, in their folder (bind, below); 0 while the player is not known */
static char g_dir[2048];              /* the player's folder, "" while not known */
static const char *g_img = "img/";    /* data_dir/img, from the player's folder */
static int player_path(const char *name, char *out, size_t n) {
    return g_dir[0] && (size_t)snprintf(out, n, "%s" SEP "%s", g_dir, name) < n;   /* a path too long for out: none */
}
static void make_dir(const char *p) {
#ifdef _WIN32
    _mkdir(p);
#else
    mkdir(p, 0755);
#endif
}
/* what is counted while playing (K_MOVESDAY), kept in data_dir/tracked.tsv between sessions */
#define NMOVES 64
static uint32_t g_md_base[NMOVES], g_md_best;
static int g_md_day, g_md_have, g_md_dirty;
/* the other values counted while playing: regions seen at night and in the rain (bits 1 to 4: the four regions), the regions of
   the current day and the best day, Water Gun at midnight, the longest time without a move (seconds) */
enum { T_NIGHT, T_RAIN, T_SPEED, T_MIDNIGHT, T_PEACE, T_OUTFIT, T_WALK, T_PEAKS, T_CLOTHES, T_VISITORS, T_ISLANDS, T_PARTY, T_TOGETHER, NTRACK };
/* the player's position, once a second (2.0.1, from the battle study): the character manager is the pointer just before SaveRoot's
   (main+0x3561928), the local player at manager + 0x30 (its vtable main+0x322fda8), its x, y, z (floats, about centimetres, y up)
   at player + 0xab0. A jump (a door, a warp, another place) starts a new stretch: nothing is counted across it. */
static float g_pos[3], g_seg_low, g_climb[5];
static double g_walk_cm;
static int g_pos_have, g_pos_place;
static void sample_position(void) {
    uint64_t root = 0, mgr = 0, pl = 0, vt = 0, base = g_save - 0x3561930u;
    uint8_t place = 0;
    float pos[3];
    if (H->mem_read(g_save, &root, 8) != MT_OK || !root || H->mem_read(g_save - 8, &mgr, 8) != MT_OK || !mgr ||
        H->mem_read(mgr + 0x30, &pl, 8) != MT_OK || !pl || H->mem_read(pl, &vt, 8) != MT_OK || vt != base + 0x322fda8u ||
        H->mem_read(pl + 0xab0, pos, sizeof pos) != MT_OK || H->mem_read(root + STAGE(0xc920a0), &place, 1) != MT_OK) { g_pos_have = 0; return; }
    float dx = pos[0] - g_pos[0], dy = pos[1] - g_pos[1], dz = pos[2] - g_pos[2];
    if (!g_pos_have || place != g_pos_place || dx * dx + dy * dy + dz * dz > 1500.0f * 1500.0f) g_seg_low = pos[1];   /* a new stretch */
    else {
        g_walk_cm += sqrt((double)dx * dx + (double)dz * dz);
        if (pos[1] < g_seg_low) g_seg_low = pos[1];
        if (place >= 1 && place <= 4 && pos[1] - g_seg_low > g_climb[place]) g_climb[place] = pos[1] - g_seg_low;
    }
    memcpy(g_pos, pos, sizeof pos), g_pos_place = place, g_pos_have = 1;
}
static uint8_t g_style[12], g_worn[5][32];   /* g_worn: a bit for each piece seen worn, by slot (hat, bag, top, bottom, shoes) */
static uint32_t g_outfit_day, g_outfit_n;
static int g_style_have;
static uint32_t g_tr[NTRACK], g_night, g_rain, g_speed_day, g_speed_mask, g_peace_s, g_peace_best_s, g_wg_last, g_moves_last;
static time_t g_peace_at;
static int g_wg_have;
/* Link Play (API 0.8), once a second: the players who visited this island and the islands visited, told apart by a hash of the name
   the session shows (only the hash is kept, in tracked.tsv; it is never sent), the most visitors at once while hosting, and the time
   played with others */
#if MT_API_VERSION_MINOR >= 8 && MT_API_VERSION_MINOR < 12
#define NSEEN 64
static uint32_t g_seen[2][NSEEN], g_together_s;   /* [0]: visitors here, [1]: the hosts of the islands visited */
static int g_nseen[2];
static time_t g_together_at;
static uint32_t name_hash(MtMod *mod, int player) {
    char name[128];
    uint32_t h = 2166136261u;
    if (!CAN(peer_name) || H->peer_name(mod, player, name, sizeof name) != MT_OK || !name[0]) return 0;
    for (const char *s = name; *s; s++) h = (h ^ (uint8_t)*s) * 16777619u;
    return h ? h : 1;
}
static void remember(int which, uint32_t h) {
    if (!h) return;
    for (int k = 0; k < g_nseen[which]; k++)
        if (g_seen[which][k] == h) return;
    if (g_nseen[which] < NSEEN) g_seen[which][g_nseen[which]++] = h, g_md_dirty = 1;
}
static void sample_session(MtMod *mod) {
    int self = -1, others = 0;
    uint32_t mask = CAN(peers) ? H->peers(mod, &self) : 0;
    for (int k = 0; k < 8; k++) others += k != self && (mask >> k & 1);
    time_t now = time(NULL);
    if (others && g_together_at && now > g_together_at)
        g_together_s += (uint32_t)(now - g_together_at > 30 ? 30 : now - g_together_at), g_md_dirty = 1;   /* a pause counts 30 s at most */
    g_together_at = others ? now : 0;
    if (self == 0) {
        for (int k = 1; k < 8; k++)
            if (mask >> k & 1) remember(0, name_hash(mod, k));
        if ((uint32_t)others > g_tr[T_PARTY]) g_tr[T_PARTY] = (uint32_t)others, g_md_dirty = 1;
    } else if (self > 0 && (mask & 1)) remember(1, name_hash(mod, 0));
    g_tr[T_VISITORS] = (uint32_t)g_nseen[0] > g_tr[T_PARTY] ? (uint32_t)g_nseen[0] : g_tr[T_PARTY];   /* without names: at least the most at once */
    g_tr[T_ISLANDS] = (uint32_t)g_nseen[1];
    g_tr[T_TOGETHER] = g_together_s / 60;
}
#else   /* an SDK without the Link Play host calls: the ONLINE rows stay in progress */
#define NSEEN 1
static uint32_t g_seen[2][NSEEN], g_together_s;
static int g_nseen[2];
static time_t g_together_at;
static void sample_session(MtMod *mod) { (void)mod; }
#endif
static int bits4(uint32_t m) { return (m >> 1 & 1) + (m >> 2 & 1) + (m >> 3 & 1) + (m >> 4 & 1); }
static void track(uint64_t root) {
    uint8_t place = 0, weather = 0, moves[512];
    float daytime = 0;
    uint32_t day = 0, wg = 0, sum = 0;
    if (H->mem_read(root + STAGE(0xc920a0), &place, 1) != MT_OK || H->mem_read(root + STAGE(0xc920a6), &weather, 1) != MT_OK ||
        H->mem_read(root + STAGE(0xc91c8c), &daytime, 4) != MT_OK || H->mem_read(root + STAGE(0xc91c88), &day, 4) != MT_OK ||
        H->mem_read(root + PLAYER(0x6d81e4), moves, sizeof moves) != MT_OK) return;
    memcpy(&wg, moves + 3 * 8, 4);
    for (int k = 0; k < NMOVES; k++) { uint32_t u; memcpy(&u, moves + 8 * k, 4); sum += u; }
    uint32_t bit = place >= 1 && place <= 4 ? 1u << place : 0, was[NTRACK];
    memcpy(was, g_tr, sizeof was);
    if (daytime < 5 * 3600.0f || daytime >= 20 * 3600.0f) g_night |= bit;   /* night: 8 PM to 5 AM */
    if (weather == 3) g_rain |= bit;                                          /* 3: rain (mappings/NOTES.md) */
    if (day != g_speed_day) g_speed_day = day, g_speed_mask = 0;
    g_speed_mask |= bit;
    if (g_wg_have && wg > g_wg_last && daytime < 3600.0f) g_tr[T_MIDNIGHT] = 1;
    g_wg_last = wg, g_wg_have = 1;
    time_t now = time(NULL);
    if (sum != g_moves_last || !g_peace_at) g_peace_s = 0;                    /* a move: start again */
    else if (now > g_peace_at) g_peace_s += (uint32_t)(now - g_peace_at > 30 ? 30 : now - g_peace_at);   /* gaps (a pause) count 30 s at most */
    g_moves_last = sum, g_peace_at = now;
    if (g_peace_s > g_peace_best_s) g_peace_best_s = g_peace_s;
    g_tr[T_NIGHT] = (uint32_t)bits4(g_night), g_tr[T_RAIN] = (uint32_t)bits4(g_rain);
    if ((uint32_t)bits4(g_speed_mask) > g_tr[T_SPEED]) g_tr[T_SPEED] = (uint32_t)bits4(g_speed_mask);
    g_tr[T_PEACE] = g_peace_best_s / 60;
    g_tr[T_WALK] = (uint32_t)(g_walk_cm / 100.0);
    g_tr[T_PEAKS] = 0;
    for (int r = 1; r <= 4; r++) g_tr[T_PEAKS] += g_climb[r] >= 4000.0f;
    uint8_t style[12];   /* the player's outfit (the first of four style records): hair, hat, bag, top, bottom, shoes and colours */
    if (H->mem_read(root + 0x250bf0 + 8, style, sizeof style) == MT_OK) {
        if (day != g_outfit_day) g_outfit_day = day, g_outfit_n = 0;
        if (g_style_have && memcmp(style, g_style, sizeof style)) g_outfit_n++;
        memcpy(g_style, style, sizeof style), g_style_have = 1;
        if (g_outfit_n > g_tr[T_OUTFIT]) g_tr[T_OUTFIT] = g_outfit_n;
        uint32_t worn = 0;
        for (int k = 0; k < 5; k++) {
            uint8_t id = style[2 + k];
            if (id) g_worn[k][id >> 3] |= (uint8_t)(1u << (id & 7));
            for (int b = 0; b < 32; b++)
                for (uint8_t v = g_worn[k][b]; v; v &= (uint8_t)(v - 1)) worn++;
        }
        g_tr[T_CLOTHES] = worn;
    }
    if (memcmp(was, g_tr, sizeof was)) g_md_dirty = 1;
}
static int today(void) {
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    return tm ? (tm->tm_year + 1900) * 10000 + (tm->tm_mon + 1) * 100 + tm->tm_mday : 0;
}
static uint32_t moves_day(const uint8_t *buf) {
    uint32_t cur[NMOVES], used = 0;
    int day = today(), back = 0;
    for (int k = 0; k < NMOVES; k++) memcpy(&cur[k], buf + 8 * k, 4), back |= g_md_have && cur[k] < g_md_base[k];
    if (!g_md_have || day != g_md_day || back) memcpy(g_md_base, cur, sizeof cur), g_md_day = day, g_md_have = 1, g_md_dirty = 1;   /* a new day, or another save */
    for (int k = 0; k < NMOVES; k++) used += cur[k] > g_md_base[k];
    if (used > g_md_best) g_md_best = used, g_md_dirty = 1;
    return g_md_best;
}
static void tracked_save(MtMod *mod) {
    char p[2048], tmp[2100];
    if (!g_md_dirty || !player_path("tracked.tsv", p, sizeof p)) return;
    snprintf(tmp, sizeof tmp, "%s.new", p);
    FILE *f = fopen(tmp, "wb");
    if (!f) return;
    fprintf(f, "night\t%u\nrain\t%u\nspeed_best\t%u\nmidnight\t%u\npeace_best_s\t%u\noutfit_best\t%u\n", g_night, g_rain, g_tr[T_SPEED],
            g_tr[T_MIDNIGHT], g_peace_best_s, g_tr[T_OUTFIT]);
    fprintf(f, "walked_cm\t%.0f\nclimb\t%.0f,%.0f,%.0f,%.0f\nworn\t", g_walk_cm, g_climb[1], g_climb[2], g_climb[3], g_climb[4]);
    for (int k = 0; k < 5; k++)
        for (int b = 0; b < 32; b++) fprintf(f, "%02x", g_worn[k][b]);
    fputc('\n', f);
    fprintf(f, "party_best\t%u\ntogether_s\t%u\n", g_tr[T_PARTY], g_together_s);
    for (int w = 0; w < 2; w++) {
        fputs(w ? "seen_away\t" : "seen_here\t", f);
        for (int k = 0; k < g_nseen[w]; k++) fprintf(f, k ? ",%08x" : "%08x", g_seen[w][k]);
        fputc('\n', f);
    }
    fprintf(f, "movesday_best\t%u\nmovesday_day\t%d\nmovesday_base\t", g_md_best, g_md_day);
    for (int k = 0; k < NMOVES; k++) fprintf(f, k ? ",%u" : "%u", g_md_base[k]);
    fputc('\n', f);
    if (!fclose(f)) remove(p), rename(tmp, p), g_md_dirty = 0;
}
static void tracked_load(MtMod *mod) {
    char p[2048], line[1024];
    if (!player_path("tracked.tsv", p, sizeof p)) return;
    FILE *f = fopen(p, "r");
    if (!f) return;
    while (fgets(line, sizeof line, f)) {
        char *tab = strchr(line, '\t');
        if (!tab) continue;
        *tab++ = 0;
        uint32_t v = (uint32_t)strtoul(tab, NULL, 10);
        if (!strcmp(line, "night")) g_night = v, g_tr[T_NIGHT] = (uint32_t)bits4(v);
        else if (!strcmp(line, "rain")) g_rain = v, g_tr[T_RAIN] = (uint32_t)bits4(v);
        else if (!strcmp(line, "speed_best")) g_tr[T_SPEED] = v;
        else if (!strcmp(line, "midnight")) g_tr[T_MIDNIGHT] = v;
        else if (!strcmp(line, "peace_best_s")) g_peace_best_s = v, g_tr[T_PEACE] = v / 60;
        else if (!strcmp(line, "outfit_best")) g_tr[T_OUTFIT] = v;
        else if (!strcmp(line, "walked_cm")) g_walk_cm = strtod(tab, NULL), g_tr[T_WALK] = (uint32_t)(g_walk_cm / 100.0);
        else if (!strcmp(line, "worn")) {
            uint32_t worn = 0;
            for (int i = 0; i < 160 && tab[2 * i] && tab[2 * i + 1]; i++) {
                char h[3] = {tab[2 * i], tab[2 * i + 1], 0};
                uint8_t v = (uint8_t)strtoul(h, NULL, 16);
                g_worn[i / 32][i % 32] = v;
                for (; v; v &= (uint8_t)(v - 1)) worn++;
            }
            g_tr[T_CLOTHES] = worn;
        }
        else if (!strcmp(line, "climb")) {
            char *c = tab;
            for (int r = 1; r <= 4 && *c; r++) g_climb[r] = (float)strtod(c, &c), c += *c == ',';
        }
        else if (!strcmp(line, "party_best")) g_tr[T_PARTY] = v;
        else if (!strcmp(line, "together_s")) g_together_s = v, g_tr[T_TOGETHER] = v / 60;
        else if (!strcmp(line, "seen_here") || !strcmp(line, "seen_away")) {
            int w = line[5] == 'a';
            char *s = tab;
            g_nseen[w] = 0;
            while (g_nseen[w] < NSEEN && *s && *s != '\n') g_seen[w][g_nseen[w]++] = (uint32_t)strtoul(s, &s, 16), s += *s == ',';
            if (w) g_tr[T_ISLANDS] = (uint32_t)g_nseen[1];
        }
        else if (!strcmp(line, "movesday_best")) g_md_best = v;
        else if (!strcmp(line, "movesday_day")) g_md_day = atoi(tab);
        else if (!strcmp(line, "movesday_base")) {
            char *s = tab;
            for (int k = 0; k < NMOVES && *s; k++) g_md_base[k] = (uint32_t)strtoul(s, &s, 10), s += *s == ',';
            g_md_have = 1;
        }
    }
    fclose(f);
}
static int read_counter(const Counter *c, uint64_t root, uint32_t *out) {
    static uint8_t buf[9000];
    uint32_t v = 0;
    if (c->kind == K_TRACKED) { *out = c->stride < NTRACK ? g_tr[c->stride] : 0; return 1; }
    if (c->kind == K_FIELDS) {
        uint32_t n = 0;
        for (uint32_t k = 0; k < c->len; k++) {
            uint8_t f[2] = {0, 0};
            if (H->mem_read(root + c->off + (uint64_t)k * c->stride, f, c->mask) != MT_OK) return 0;
            n += f[0] || f[1];
        }
        *out = n;
        return 1;
    }
    size_t n = c->kind == K_U8 ? 1 : c->kind == K_U16 ? 2 : c->kind == K_U32 ? 4 : c->len;
    if (n > sizeof buf || H->mem_read(root + c->off, buf, n) != MT_OK) return 0;
    if (c->kind == K_U8) v = buf[0];
    else if (c->kind == K_U16) v = (uint32_t)buf[0] | (uint32_t)buf[1] << 8;
    else if (c->kind == K_U32) memcpy(&v, buf, 4);
    else if (c->kind == K_MOVESDAY) v = moves_day(buf);
    else if (c->kind == K_BITS) {
        for (size_t i = 0; i < n; i++)
            for (uint8_t b = buf[i]; b; b &= (uint8_t)(b - 1)) v++;
    } else if (c->kind == K_SCENES) {
        for (size_t i = 0; i < n; i++) {
            uint8_t b = i == 0 ? (uint8_t)(buf[i] & 0xfe) : buf[i];
            for (; b; b &= (uint8_t)(b - 1)) v++;
        }
    } else if (c->kind == K_RECS) {
        for (size_t i = 0; i + c->stride <= n; i += c->stride) v += buf[i + c->mask] != 0;
    } else if (c->kind == K_RECS_BITS) {
        for (size_t i = 0; i + c->stride <= n; i += c->stride) v += (buf[i] & c->mask) != 0;
    } else if (c->kind == K_MIN8) {
        v = 255;
        for (size_t i = 0; i < n; i++)
            if (buf[i] < v) v = buf[i];
    } else if (c->kind == K_SET) {
        for (size_t i = 0; i < n && !v; i++) v = buf[i] != 0;
    } else if (c->kind == K_MAX8) {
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
static const Counter *counter_for_game(int index) {
    if (index < 0 || index >= NCOUNT) return NULL;
    if (!g_is_300) return &k_counters[index];
    for (size_t i = 0; i < sizeof k_counters_300 / sizeof k_counters_300[0]; i++)
        if (!strcmp(k_counters[index].key, k_counters_300[i].key)) return &k_counters_300[i];
    return NULL;
}
static int achievement_supported(int i) {
    if (k_list[i].wait == SOON) return 1;
    return counter_for_game(counter_index(k_list[i].counter)) != NULL;
}
/* an achievement's picture in the mod's own folder ("trophy" for several at once) */
static void picture_path(MtMod *mod, const char *id, char *out, size_t n) { snprintf(out, n, "%s" SEP "images" SEP "%s.png", H->mod_dir(mod), id); }
/* a message, with the picture where the host can show one */
static void say(MtMod *mod, const char *text, const char *id) {
    char p[2048];
    picture_path(mod, id, p, sizeof p);
    if (CAN(notify_image)) H->notify_image(mod, text, 5, p);
    else H->notify(mod, text, 5);
}
/* the pictures beside the page, copied once (the page is in data_dir, the pictures came with the mod) */
static uint8_t g_has_pic[NLIST];   /* data_dir/img/<id>.png is there */
static void copy_pictures(MtMod *mod) {
    char dir[2048], from[2048], to[2200];
    static char buf[1 << 16];
    path_of(mod, "img", dir, sizeof dir);
    make_dir(dir);
    for (int i = 0; i < NLIST; i++) {
        if (!SHOWN(i)) continue;
        picture_path(mod, k_list[i].id, from, sizeof from);
        snprintf(to, sizeof to, "%s" SEP "%s.png", dir, k_list[i].id);
        FILE *have = fopen(to, "rb");
        if (have) { fclose(have); g_has_pic[i] = 1; continue; }
        FILE *in = fopen(from, "rb"), *out = in ? fopen(to, "wb") : NULL;
        size_t n;
        while (out && (n = fread(buf, 1, sizeof buf, in)) > 0) fwrite(buf, 1, n, out);
        if (in) fclose(in);
        if (out) fclose(out), g_has_pic[i] = 1;
    }
}
static int sharing(MtMod *mod) { return g_share_on = CAN(net_request) && H->config_bool(mod, "share"); }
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
    if (g_player[0] || !player_path("player.id", p, sizeof p)) return 0;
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
    for (int i = 0; i < NLIST; i++) have += g_earned[i] && LIVE(i);
    g_waiting = 0;
    if (status == 200 && have == g_sent && (uintptr_t)user == g_gen) g_dirty = 0;   /* 429 (too soon), failures, another player's: again later */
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
        for (int i = 0; i < NLIST; i++)
            if (LIVE(i)) fprintf(f, "%s\t%u\n", k_list[i].id, g_count[i]);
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
    for (int i = 0; i < NLIST && at < sizeof body - 80; i++)   /* the rows still to be checked are never shared */
        if (g_earned[i] && LIVE(i)) at += (size_t)snprintf(body + at, sizeof body - at, "%s\"%s\"", have++ ? "," : "", k_list[i].id);
    snprintf(body + at, sizeof body - at, "]}");
    snprintf(url, sizeof url, "%s/api/report", base && base[0] ? base : SERVICE);
    g_last_send = now;
    if (H->net_request(mod, "POST", url, body, on_answer, (void *)(uintptr_t)g_gen) == MT_OK) g_waiting = 1, g_sent = have;
}
/* what the player earned */
static void load_earned(void) {
    char p[2048], line[256];
    if (!player_path("earned.tsv", p, sizeof p)) return;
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
}
/* the counts the service last gave */
static void load_shared(MtMod *mod) {
    char p[2048], line[256];
    FILE *f;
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
/* the last session's counters, so the list keeps its progress until the first check of this one */
static void load_list(MtMod *mod) {
    char p[2048], line[512];
    path_of(mod, "list.tsv", p, sizeof p);
    FILE *f = fopen(p, "r");
    if (!f) return;
    while (fgets(line, sizeof line, f)) {
        char *tab = strchr(line, '\t'), *last = strrchr(line, '\t');
        if (line[0] == '#' || !tab || last == tab || last[1] < '0' || last[1] > '9') continue;
        *tab = 0;
        for (int i = 0; i < NLIST; i++) {
            int c = counter_index(k_list[i].counter);
            if (c >= 0 && !strcmp(k_list[i].id, line)) g_value[c] = (uint32_t)strtoul(last + 1, NULL, 10), g_known[c] = 1;
        }
    }
    fclose(f);
}
static void write_list(MtMod *mod) {
    char p[2048], tmp[2100];
    path_of(mod, "list.tsv", p, sizeof p);
    snprintf(tmp, sizeof tmp, "%s.new", p);
    FILE *f = fopen(tmp, "wb");   /* \n line ends on every system */
    if (!f) return;
    fprintf(f, "# id\tname\ttext\tneed\tvalue\n");
    for (int i = 0; i < NLIST; i++) {
        if (!SHOWN(i)) continue;
        int c = counter_index(k_list[i].counter);
        if (!LIVE(i) && k_list[i].wait != WAIT) { fprintf(f, "%s\t%s\tIn progress: %s\t0\t\n", k_list[i].id, k_list[i].name, k_list[i].text); continue; }
        fprintf(f, "%s\t%s\t%s\t%u\t", k_list[i].id, k_list[i].name, k_list[i].text, k_list[i].need);
        if (c >= 0 && g_known[c]) fprintf(f, "%u", g_value[c]);
        fputc('\n', f);
    }
    if (!fclose(f)) remove(p), rename(tmp, p);
}
/* a text as a JSON string */
static void json_str(FILE *f, const char *s) {
    fputc('"', f);
    for (; *s; s++) {
        unsigned char ch = (unsigned char)*s;
        if (ch == '"' || ch == '\\') fputc('\\', f), fputc(ch, f);
        else if (ch < 0x20) fprintf(f, "\\u%04x", ch);
        else fputc(ch, f);
    }
    fputc('"', f);
}
/* everything in one file for other programs: the list with what is earned and when, the progress, the share of the players and the
   picture. Every key is in every object, null where the value is not known. */
static void write_json(MtMod *mod) {
    char p[2048], tmp[2100];
    int n = 0;
    if (!player_path("achievements.json", p, sizeof p)) return;
    snprintf(tmp, sizeof tmp, "%s.new", p);
    FILE *f = fopen(tmp, "wb");   /* \n line ends on every system */
    if (!f) return;
    fputs("[\n", f);
    for (int i = 0; i < NLIST; i++) {
        if (!SHOWN(i)) continue;
        int c = counter_index(k_list[i].counter), got = LIVE(i) && g_earned[i];
        uint32_t need = k_list[i].need;
        fputs(n++ ? ",\n{\"id\":" : "{\"id\":", f), json_str(f, k_list[i].id);
        fputs(",\"name\":", f), json_str(f, k_list[i].name);
        fputs(",\"description\":", f), json_str(f, k_list[i].text);
        fprintf(f, ",\"unlocked\":%s", got ? "true" : "false");
        if (got) fprintf(f, ",\"unlockTime\":%lld", g_earned[i]);
        else fputs(",\"unlockTime\":null", f);
        if (got && need) fprintf(f, ",\"progress\":%u,\"total\":%u", need, need);
        else if ((LIVE(i) || k_list[i].wait == WAIT) && need && c >= 0 && g_known[c])
            fprintf(f, ",\"progress\":%u,\"total\":%u", g_value[c] < need ? g_value[c] : need, need);
        else fputs(",\"progress\":null,\"total\":null", f);
        if (LIVE(i) && g_players && g_share_on) {   /* in tenths of a percent, by whole numbers: no decimal comma in any locale */
            uint32_t t = (uint32_t)(((uint64_t)g_count[i] * 1000 + g_players / 2) / g_players);
            if (t > 1000) t = 1000;
            fprintf(f, ",\"rarity\":%u.%u", t / 10, t % 10);
        } else fputs(",\"rarity\":null", f);
        if (g_has_pic[i]) fprintf(f, ",\"unlockedIcon\":\"%s%s.png\"}", g_img, k_list[i].id);
        else fputs(",\"unlockedIcon\":null}", f);
    }
    fputs("\n]\n", f);
    if (!fclose(f)) remove(p), rename(tmp, p);
}
static void write_all(MtMod *mod) {
    char p[2048], tmp[2100];
    int got = 0, shown = 0;
    write_list(mod);
    if (!player_path("earned.tsv", p, sizeof p)) return;
    write_json(mod);
    snprintf(tmp, sizeof tmp, "%s.new", p);
    FILE *f = fopen(tmp, "w");
    if (f) {
        for (int i = 0; i < NLIST; i++)
            if (g_earned[i]) fprintf(f, "%s\t%lld\n", k_list[i].id, g_earned[i]);
        if (!fclose(f)) remove(p), rename(tmp, p);
    }
    for (int i = 0; i < NLIST; i++)
        if (SHOWN(i) && LIVE(i)) shown++, got += g_earned[i] != 0;
    if (!player_path("achievements.html", p, sizeof p)) return;
    snprintf(tmp, sizeof tmp, "%s.new", p);
    if (!(f = fopen(tmp, "w"))) return;
    fprintf(f, "<!doctype html><meta charset=\"utf-8\"><title>Pokopia: achievements</title>\n"
               "<style>body{font:16px system-ui,sans-serif;max-width:680px;margin:40px auto;padding:0 16px}li{margin:10px 0;list-style:none}"
               "ul{padding:0}li{display:flex;gap:14px;align-items:center}li img{flex:none}.no{opacity:.55}.no img{filter:grayscale(1)}"
               "small{display:block}progress{width:160px}</style>\n<h1>Achievements</h1>\n<p>%d of %d earned.</p>\n", got, shown);
    if (g_players) fprintf(f, "<p>Compared with %u players who share theirs.</p>\n", g_players);
    fprintf(f, "<ul>\n");
    for (int pass = 0; pass < 3; pass++)   /* the earned ones first, then the rest, then the ones in progress */
        for (int i = 0; i < NLIST; i++) {
            if (!SHOWN(i) || (pass == 2) == LIVE(i) || (pass < 2 && (g_earned[i] != 0) == pass)) continue;
            if (pass == 2) {
                fprintf(f, "<li class=\"no\"><img src=\"%s%s.png\" width=\"56\" height=\"56\" alt=\"\"><div><b>%s</b><small>%s</small>In progress: coming in an update</div></li>\n", g_img, k_list[i].id, k_list[i].name, k_list[i].text);
                continue;
            }
            int c = counter_index(k_list[i].counter);
            uint32_t v = c >= 0 ? g_value[c] : 0;
            char pct[24], who[64] = "";
            if (share_text(i, pct, sizeof pct)) snprintf(who, sizeof who, " %s of players have it.", pct);
            if (g_earned[i]) {
                char day[32] = "";
                time_t t = (time_t)g_earned[i];
                struct tm *tm = localtime(&t);
                if (tm) strftime(day, sizeof day, "%Y-%m-%d", tm);
                fprintf(f, "<li><img src=\"%s%s.png\" width=\"56\" height=\"56\" alt=\"\"><div><b>%s</b><small>%s Earned %s.%s</small></div></li>\n", g_img, k_list[i].id,
                        k_list[i].name, k_list[i].text, day, who);
            } else if (!k_list[i].need)   /* a row still to be checked, its total not known yet */
                fprintf(f, "<li class=\"no\"><img src=\"%s%s.png\" width=\"56\" height=\"56\" alt=\"\"><div><b>%s</b><small>%s</small>%u so far"
                           " (the game's total is still to be checked)</div></li>\n", g_img, k_list[i].id, k_list[i].name, k_list[i].text, v);
            else
                fprintf(f, "<li class=\"no\"><img src=\"%s%s.png\" width=\"56\" height=\"56\" alt=\"\"><div><b>%s</b><small>%s%s</small>"
                           "<progress max=\"%u\" value=\"%u\"></progress> %u / %u</div></li>\n", g_img, k_list[i].id, k_list[i].name, k_list[i].text,
                        who, k_list[i].need, v < k_list[i].need ? v : k_list[i].need, v, k_list[i].need);
        }
    fprintf(f, "</ul>\n<p><small>Written by the Community Achievements mod for Modtopia. Pictures: the mod's own pixel art.</small></p>\n");
    if (!fclose(f)) remove(p), rename(tmp, p);
}
/* A test aid for working out what the save's fields hold (COMMUNITY_ACHIEVEMENTS_DUMP=1): at each check, every byte that is not 0 in
   these fields, to data_dir/dump.txt ("name len: index=value ...", hex; the session's first in dump-first.txt). Never on unless asked;
   nothing is sent. */
static const struct { const char *name; uint32_t off, len; } k_dump[] = {
    {"recipeHistory", PLAYER(0x6cfce4), 9000}, {"cookHistory", PLAYER(0x6d200c), 101}, {"itemHistory", PLAYER(0x6d6071), 4600},
    {"cropHistory", PLAYER(0x6d726c), 1024}, {"stageHistoryVer2", PLAYER(0x6d766c), 1664}, {"tutorialHistory", PLAYER(0x6d7cec), 1024},
    {"craftStationHistory", PLAYER(0x6d80ec), 64}, {"skinPatternLearningHistory", PLAYER(0x6d812c), 182},
    {"pokeSkillHistory", PLAYER(0x6d81e4), 512}, {"pokeSkillWheelHistory", PLAYER(0x6d83e4), 8}, {"emoteHistory", PLAYER(0x6d83ec), 128},
    {"pokemonHistory", PLAYER(0x6d849c), 1024}, {"pokemonDexHistory", PLAYER(0x6fa09c), 1024}, {"pokeDexLvFinishHistory", PLAYER(0x6fa89c), 101},
    {"questOpenHistory", PLAYER(0x6fa901), 256}, {"photoDoneHistory", PLAYER(0x6faa01), 128}, {"uniqueQuestHistoryVer2", PLAYER(0x6faad1), 1024},
    {"challengeStateHistory", PLAYER(0x6faed2), 62808}, {"residentSatisfactionTypeFlag", PLAYER(0x73a42a), 32},
    {"memoryPieceHistory_v2", PLAYER(0x73a44a), 300}, {"relicHistory", PLAYER(0x73a576), 300}, {"residentSatisfactionHistory", PLAYER(0x73a6a2), 2560},
    {"gateHistory", PLAYER(0x73b0a2), 32}, {"honeyItemHistory", PLAYER(0x73b0c2), 10}, {"buildingHistory", PLAYER(0x73b0cc), 128},
    {"challengeProgressV62", PLAYER(0x73c770), 1494}, {"specialDayType", PLAYER(0x73cd4b), 15}, {"skitHistoryV7", PLAYER(0x73cd5a), 32},
    {"pokemonCenterState", PLAYER(0x73cd7a), 32}, {"generalQuestRequestTypeHistory", PLAYER(0x73cd9a), 15}, {"itemAcquireRecipe", PLAYER(0x740050), 101},
    {"randomIslandHistory", PLAYER(0x740fb8), 6}, {"purchaseBonusSetHistory", PLAYER(0x740fbe), 800}, {"DLCIDHistory", PLAYER(0x7412de), 160},
    {"developmentLevel", PLAYER(0x74138c), 32}, {"maxDevelopmentLevel", PLAYER(0x7413ac), 32}, {"dailyPokeStampHistory", PLAYER(0x7414d8), 162},
    {"stampSheetHistory", PLAYER(0x74157a), 26}, {"counters_7415a2", PLAYER(0x7415a2), 0x50}, {"MyCloudStageCreateTime", PLAYER(0x741608), 8},
    {"storyCtrlFlag", STORY(0x28), 4}, {"charaTownFlag", STORY(0x12c), 1024}, {"playedContentsSkitFlag", STORY(0x64c), 500},
    {"latestStage", STORY(0x840), 1024}, {"targetStageForEnableMoveStage", STORY(0xc40), 1024}, {"storyQuestHistoryVer2", STORY(0x1060), 2048},
    {"storyQuestDLC1History", STORY(0x1860), 512}, {"storyQuestUIState", STORY(0x1a60), 256}, {"story_1d60", STORY(0x1d60), 16},
};
static int g_dump, g_dumped;
/* COMMUNITY_ACHIEVEMENTS_DUMP=2 also writes the save's memory from its root, once a session, to data_dir/saveroot.bin (up to 48 MB,
   until a read fails): to find the save's other records. It stays on this computer. */
static void dump_image(MtMod *mod, uint64_t root) {
    static uint8_t chunk[1 << 20];
    char p[2048];
    uint32_t got = 0;
    path_of(mod, "saveroot.bin", p, sizeof p);
    FILE *f = fopen(p, "wb");
    if (!f) return;
    for (; got < 48u << 20; got += sizeof chunk) {
        if (H->mem_read(root + got, chunk, sizeof chunk) != MT_OK) break;
        fwrite(chunk, 1, sizeof chunk, f);
    }
    fclose(f);
    mt_logf(H, mod, MT_LOG_INFO, "saveroot.bin written: %u MB", got >> 20);
}
static void dump(MtMod *mod, uint64_t root, const char *name) {
    static uint8_t buf[65536];
    char p[2048];
    path_of(mod, name, p, sizeof p);
    FILE *f = fopen(p, "w");
    if (!f) return;
    for (size_t k = 0; k < sizeof k_dump / sizeof k_dump[0]; k++) {
        uint32_t n = k_dump[k].len, nz = 0;
        if (n > sizeof buf || H->mem_read(root + k_dump[k].off, buf, n) != MT_OK) { fprintf(f, "%s %u: unreadable\n", k_dump[k].name, n); continue; }
        for (uint32_t i = 0; i < n; i++) nz += buf[i] != 0;
        fprintf(f, "%s %u (%u not 0):", k_dump[k].name, n, nz);
        for (uint32_t i = 0; i < n; i++)
            if (buf[i]) fprintf(f, " %x=%x", i, buf[i]);
        fputc('\n', f);
    }
    fclose(f);
    mt_logf(H, mod, MT_LOG_INFO, "%s written", name);
}
/* 0.4.0 read the places' name byte, which is set for places not visited yet: these achievements could be earned too early. Once, at
   the first check after the update, those whose counter (now the visited byte) is still under the need are taken back; they are earned
   again when the player gets there. data_dir/recheck-places.done marks it done. */
static const char *const k_recheck[] = {"identity_revealed", "cloud_pioneer", "first_steps", "wanderer", "cartographer"};
static int g_recheck = -1;   /* -1: not looked at yet, 0: done */
static int recheck_places(MtMod *mod) {
    char p[2048];
    int taken = 0;
    path_of(mod, "recheck-places.done", p, sizeof p);
    if (g_recheck < 0) {
        FILE *f = fopen(p, "r");
        g_recheck = !f;
        if (f) fclose(f);
    }
    if (!g_recheck) return 0;
    for (int i = 0; i < NLIST; i++)
        for (size_t k = 0; k < sizeof k_recheck / sizeof k_recheck[0]; k++) {
            int c = counter_index(k_list[i].counter);
            if (strcmp(k_list[i].id, k_recheck[k]) || !g_earned[i] || c < 0 || g_value[c] >= k_list[i].need) continue;
            g_earned[i] = 0, taken++;
            mt_logf(H, mod, MT_LOG_INFO, "taken back: %s (%s), %u of %u", k_list[i].name, k_list[i].id, g_value[c], k_list[i].need);
        }
    if (taken) write_all(mod);
    FILE *f = fopen(p, "w");
    if (f) fputs("0.4.1\n", f), fclose(f), g_recheck = 0;
    return taken;
}
/* Whose achievements (0.4.2). Recompia's host has save_identity, the selected account, right after notify_image: API 0.7 of its own
   copy of the SDK. This mod is built against Modtopia's SDK, which ends at notify_image (0.6); Modtopia's next API (0.9) has another
   call in that place, so the call is taken only from a host that says exactly 0.7. */
typedef struct { uint64_t title_id; uint8_t account_id[16]; } SaveIdentity;   /* MtSaveIdentity of Recompia's SDK */
typedef int (*SaveIdentityFn)(MtMod *mod, SaveIdentity *out);
#define SAVE_IDENTITY_AT (offsetof(MtHost, notify_image) + sizeof(void *))
static int save_identity(MtMod *mod, SaveIdentity *out) {   /* MT_ERR_VERSION: the host has no such call */
    SaveIdentityFn fn = NULL;
    if (H->api_version != 7u || H->size < SAVE_IDENTITY_AT + sizeof fn) return MT_ERR_VERSION;
    memcpy(&fn, (const char *)H + SAVE_IDENTITY_AT, sizeof fn);
    return fn ? fn(mod, out) : MT_ERR_VERSION;
}
/* the player's own files, the same in the launcher (achievements.rs) */
static const char *const k_own[] = {"earned.tsv", "tracked.tsv", "achievements.html", "achievements.json", "player.id"};
/* 1 when dir has a folder in it */
static int has_folder(const char *dir) {
    int found = 0;
#ifdef _WIN32
    char pat[2100];
    struct _finddata_t fd;
    snprintf(pat, sizeof pat, "%s" SEP "*", dir);
    intptr_t h = _findfirst(pat, &fd);
    if (h == -1) return 0;
    do found = (fd.attrib & _A_SUBDIR) && strcmp(fd.name, ".") && strcmp(fd.name, "..");
    while (!found && _findnext(h, &fd) == 0);
    _findclose(h);
#else
    DIR *d = opendir(dir);
    struct dirent *e;
    if (!d) return 0;
    while (!found && (e = readdir(d))) {
        char p[2300];
        DIR *sub;
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        snprintf(p, sizeof p, "%s" SEP "%s", dir, e->d_name);
        if ((sub = opendir(p))) closedir(sub), found = 1;   /* not stat: the library keeps the glibc it needed (2.4) */
    }
    closedir(d);
#endif
    return found;
}
/* copies the file `from` to `to` whole (replacing it): 1 when done */
static int copy_file(const char *from, const char *to) {
    char buf[8192];
    size_t n;
    int ok = 1;
    FILE *in = fopen(from, "rb"), *out;
    if (!in) return 0;
    if (!(out = fopen(to, "wb"))) { fclose(in); return 0; }
    while (ok && (n = fread(buf, 1, sizeof buf, in)) > 0) ok = fwrite(buf, 1, n, out) == n;
    if (ferror(in)) ok = 0;
    fclose(in);
    if (fclose(out)) ok = 0;
    return ok;
}
/* The first player after the update keeps the progress so far: when their folder has no earned.tsv, data_dir has one and no player
   has a folder yet, the player's files are copied from data_dir into theirs (0.4.3; 0.4.2 moved them). data_dir keeps its own, so an
   older version of the mod, with one file for all, still shows them. The copy is made in data_dir/accounts.adopt and renamed into
   place whole, so a copy cut off half way is never a player's folder; the Recompia launcher (achievements.rs) does the same with the same
   rule before the first start. Once any player has a folder, data_dir's are left alone. */
static void take_over_old(MtMod *mod, const char *accounts) {
    char from[2048], part[2048], to[2200];
    FILE *f;
    if (player_path("earned.tsv", to, sizeof to) && (f = fopen(to, "r"))) { fclose(f); return; }
    path_of(mod, "earned.tsv", from, sizeof from);
    if (!(f = fopen(from, "r"))) return;
    fclose(f);
    if (has_folder(accounts)) return;   /* before this player's folder is made */
    path_of(mod, "accounts.adopt", part, sizeof part);
    make_dir(part);
    for (size_t k = 0; k < sizeof k_own / sizeof k_own[0]; k++) {
        path_of(mod, k_own[k], from, sizeof from);
        snprintf(to, sizeof to, "%s" SEP "%s", part, k_own[k]);
        if (!(f = fopen(from, "rb"))) { remove(to); continue; }   /* (left from a copy cut off before) */
        fclose(f);
        if (!copy_file(from, to)) {
            mt_logf(H, mod, MT_LOG_WARN, "the achievements so far could not be copied for this player (%s); they stay in the mod's folder", k_own[k]);
            return;
        }
    }
    make_dir(accounts);
    if (rename(part, g_dir)) {
        mt_logf(H, mod, MT_LOG_WARN, "the achievements so far could not be put in this player's folder; they stay in the mod's folder");
        return;
    }
    mt_logf(H, mod, MT_LOG_INFO, "the achievements so far are this player's too now (copied into accounts" SEP "<this player>)");
}
/* forgets the last player: what they earned, what was counted while they played, their id */
static void forget_player(void) {
    memset(g_earned, 0, sizeof g_earned), memset(g_value, 0, sizeof g_value), memset(g_known, 0, sizeof g_known);
    g_first = 1, g_have = 0, g_player[0] = 0, g_dirty = 1, g_sent = 0;
    memset(g_md_base, 0, sizeof g_md_base), g_md_best = 0, g_md_day = 0, g_md_have = 0, g_md_dirty = 0;
    memset(g_pos, 0, sizeof g_pos), memset(g_climb, 0, sizeof g_climb), g_seg_low = 0, g_walk_cm = 0, g_pos_have = 0, g_pos_place = 0;
    memset(g_style, 0, sizeof g_style), memset(g_worn, 0, sizeof g_worn), g_outfit_day = 0, g_outfit_n = 0, g_style_have = 0;
    memset(g_tr, 0, sizeof g_tr), g_night = g_rain = g_speed_day = g_speed_mask = g_peace_s = g_peace_best_s = g_wg_last = g_moves_last = 0;
    g_peace_at = 0, g_wg_have = 0;
    memset(g_seen, 0, sizeof g_seen), memset(g_nseen, 0, sizeof g_nseen), g_together_s = 0, g_together_at = 0;
}
/* Finds the player (on a game thread: at SaveLoaded and at each check) and, when it is another one than before, saves the last one's
   counts, forgets them and reads the new one's. 1: the player is known. A host without save identities has one player, in data_dir;
   a host with them but no account selected has none, and nothing is read, written or earned until there is one. */
static int bind(MtMod *mod) {
    char want[2048] = "", accounts[2048] = "";
    SaveIdentity id;
    int r = save_identity(mod, &id);
    if (r == MT_ERR_VERSION) snprintf(want, sizeof want, "%s", H->data_dir(mod));
    else if (r == MT_OK) {
        char key[33];
        for (int i = 0; i < 16; i++) snprintf(key + 2 * i, 3, "%02x", id.account_id[i]);   /* as the host's account folders */
        path_of(mod, "accounts", accounts, sizeof accounts);
        snprintf(want, sizeof want, "%s" SEP "%s", accounts, key);
    }
    if (!strcmp(want, g_dir)) return g_dir[0] != 0;
    if (g_dir[0]) tracked_save(mod);
    forget_player();
    snprintf(g_dir, sizeof g_dir, "%s", want);
    g_img = accounts[0] ? "../../img/" : "img/";
    g_gen++;
    if (!g_dir[0]) { mt_logf(H, mod, MT_LOG_INFO, "no account selected: achievements wait for one"); return 0; }
    if (accounts[0]) take_over_old(mod, accounts), make_dir(accounts), make_dir(g_dir);
    load_earned();
    tracked_load(mod);
    int have = 0;
    for (int i = 0; i < NLIST; i++) have += g_earned[i] != 0;
    mt_logf(H, mod, MT_LOG_INFO, "%s: %d achievements earned", accounts[0] ? "this player's achievements" : "achievements (one player)", have);
    return 1;
}
static void check(MtMod *mod) {
    uint64_t root = 0;
    int fresh = 0, last = -1, moved = 0;
    uint32_t now[NCOUNT];
    sharing(mod);
    if (!bind(mod) || H->mem_read(g_save, &root, 8) != MT_OK || !root) return;
    if (!g_is_300) track(root);
    for (int i = 0; i < NCOUNT; i++) {
        const Counter *counter = counter_for_game(i);
        if (counter && !read_counter(counter, root, &now[i])) return;
    }
    for (int i = 0; i < NCOUNT; i++) {
        if (!counter_for_game(i)) continue;
        if (g_used[i] && (!g_known[i] || now[i] != g_value[i])) moved = 1;   /* progress: the page and the list are written again */
        g_value[i] = now[i], g_known[i] = 1;
    }
    if (!g_logged) {
        g_logged = 1;
        for (int i = 0; i < NCOUNT; i++)
            if (counter_for_game(i)) mt_logf(H, mod, MT_LOG_INFO, "%s: %u", k_counters[i].what, g_value[i]);
    }
    if (g_dump == 2 && !g_dumped) dump_image(mod, root);
    if (g_dump) dump(mod, root, g_dumped++ ? "dump.txt" : "dump-first.txt");
    if (!g_is_300 && recheck_places(mod)) g_dirty = 1;
    for (int i = 0; i < NLIST; i++) {
        int c = counter_index(k_list[i].counter);
        if (g_earned[i] || c < 0 || !SHOWN(i) || !LIVE(i) || !k_list[i].need || g_value[c] < k_list[i].need) continue;
        g_earned[i] = (long long)time(NULL);
        fresh++, last = i;
        mt_logf(H, mod, MT_LOG_INFO, "earned: %s (%s)", k_list[i].name, k_list[i].id);
    }
    if (fresh && H->config_bool(mod, "messages") && CAN(notify)) {
        char msg[200], pct[24];
        /* a save that was played before the mod came: one message for all of it */
        if (g_first || fresh > 1) snprintf(msg, sizeof msg, "%d achievements earned so far", fresh);
        else if (share_text(last, pct, sizeof pct)) snprintf(msg, sizeof msg, "Achievement: %s (%s of players have it)", k_list[last].name, pct);
        else snprintf(msg, sizeof msg, "Achievement: %s", k_list[last].name);
        say(mod, msg, g_first || fresh > 1 ? "trophy" : k_list[last].id);
    }
    if (fresh || !g_have || moved) write_all(mod);
    tracked_save(mod);
    if (fresh) g_dirty = 1;
    g_first = 0, g_have = 1;
    report(mod);
}
static int on_loaded(MtMod *mod, const MtEvent *ev, void *user) {
    g_loaded = ev->frame, g_logged = 0;
    g_peace_at = 0, g_wg_have = 0, g_style_have = 0, g_pos_have = 0, g_together_at = 0;   /* another save: nothing counted across it */
    bind(mod);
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
    if (f->frame >= g_loaded + 300 && f->frame % 60 == 0 && !g_player[0] && sharing(mod) && player_id(mod) && CAN(notify))
        H->notify(mod, "Your achievements are shared with other players, without your name. F1 > Mods turns it off.", 8);
    /* from 15 s after the save is loaded (the world is up by then), every 10 s */
    if (!g_is_300 && f->frame >= g_loaded + 900 && (f->frame - g_loaded) % 60 == 0) sample_position(), sample_session(mod);
    if (f->frame >= g_loaded + 900 && (f->frame - g_loaded) % 600 == 300) check(mod);
    return MT_EVENT_CONTINUE;
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    H = host;
    g_is_300 = host->game_version && !strcmp(host->game_version, "3.0.0");
    if (!CAN(data_dir)) { mt_logf(host, mod, MT_LOG_WARN, "this game build has no folder for mods' own files (Modtopia API 0.2)"); return MT_ERR; }
    if (!(g_save = host->resolve(mod, "SaveRoot"))) { mt_logf(host, mod, MT_LOG_WARN, "this game version's save is not in the mappings"); return MT_ERR; }
#if MT_API_VERSION_MINOR >= 8 && MT_API_VERSION_MINOR < 12
    g_online = CAN(peers);
#endif
    const char *all = getenv("COMMUNITY_ACHIEVEMENTS_ALL");
    g_all = all && !strcmp(all, "1");
    const char *dmp = getenv("COMMUNITY_ACHIEVEMENTS_DUMP");
    g_dump = !g_is_300 && dmp && (dmp[0] == '1' || dmp[0] == '2') && !dmp[1] ? dmp[0] - '0' : 0;
    for (int i = 0; i < NLIST; i++) {
        int c = counter_index(k_list[i].counter);
        if (c >= 0) g_used[c] = 1;
    }
    load_shared(mod);
    load_list(mod);
    write_list(mod);   /* this version's names and texts, before any save is loaded */
    copy_pictures(mod);   /* the player's files wait for the player (bind) */
    host->subscribe(mod, "SaveLoaded", MT_PRIORITY_LOW, on_loaded, NULL);
    host->subscribe(mod, "SaveWritten", MT_PRIORITY_LOW, on_saved, NULL);
    host->subscribe(mod, "FrameStart", MT_PRIORITY_LOW, on_frame, NULL);
    if (g_is_300) mt_logf(host, mod, MT_LOG_INFO, "3.0.0: only achievements with mapped save fields are enabled");
    return MT_OK;
}
