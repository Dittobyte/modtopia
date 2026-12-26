/* Recompia Events: what the mod's parts share. The events are JSON files in this repository's events/ folder (its README.md has the
   format); the mod reads them from GitHub, so a new event needs no new version of the mod.
     parse.c   the JSON: the index and one event, checked strictly
     feed.c    gets the index and the events (GitHub, or a folder for trying one out), and keeps the last good set for offline play
     mod.c     what happens in the game: hands the running events' gifts to the game's Mystery Gifts, and tells the player
   MIT. */
#ifndef RECOMPIA_EVENTS_H
#define RECOMPIA_EVENTS_H
#include <modtopia/modtopia.h>

#include <stddef.h>
#include <stdint.h>

#define EV_FORMAT 2             /* the newest event format this version understands */
#define EV_MAX_EVENTS 32        /* in the index */
#define EV_MAX_GIFTS 6          /* in one event: a Mystery Gift has six places */
#define EV_MIN_NUMBER 1024      /* gift numbers: the game's save has 0 to 2047; from here on one for each of the
                                   239 empty titles in the game's text table (mod.c), so no two events share a title */
#define EV_MAX_NUMBER 1262
#define EV_MAX_COUNT 99         /* of one gift */
#define EV_MAX_ITEM 5999        /* the highest item id of any game version; mod.c checks the running game's own */
#define EV_MAX_CODE 16           /* letters and digits: what the game's code screen takes */
#define EV_MAX_FILE 16384       /* bytes of one JSON file */

typedef struct { uint16_t item; uint8_t count; } EvGift;
typedef struct {
    char id[48];                /* a-z, 0-9 and dashes, 1 to 47; the file's name without .json */
    uint16_t number;            /* the gift's number in the game's save, where "received" is kept: never reused */
    char title[96];             /* UTF-8 */
    char text[256];             /* UTF-8, shown with the gift */
    char code[EV_MAX_CODE + 1]; /* A-Z, 0-9: the gift is for whoever types it (Get with Code/Password); "": Get via Internet lists it */
    uint8_t quiet;              /* no message about it; always so for a gift with a code */
    int32_t starts, ends;       /* yyyymmdd, the first and the last day (both included), the player's own date */
    int ngifts;
    EvGift gifts[EV_MAX_GIFTS];
} Event;

typedef struct { int n; char file[EV_MAX_EVENTS][56]; } EvIndex;   /* "<id>.json" */

/* parse.c: no host, no allocation that outlives the call, any bytes are safe. Unknown keys are ignored (a later version may add some). */
enum { EV_OK = 0, EV_BAD = -1, EV_NEWER = -2 };                    /* EV_NEWER: "format" is above EV_FORMAT (the mod needs an update) */
int ev_parse_index(const char *json, size_t n, EvIndex *out, char *why, size_t why_n);
int ev_parse_event(const char *json, size_t n, const char *file, Event *out, char *why, size_t why_n);   /* the id must match file */

/* feed.c: on the game's thread only. The set changes only as a whole, so an event is never half there. */
void feed_start(const MtHost *h, MtMod *mod);                      /* loads the kept set and asks for the newest */
void feed_tick(uint64_t now_s);                                    /* once a second or so; now_s a clock that only goes forward */
int feed_known(void);                                              /* 0: no set yet (no kept one, and GitHub was not reached so far) */
int feed_events(const Event **out);                                /* how many, and the current set (valid until the next feed_tick) */
#endif
