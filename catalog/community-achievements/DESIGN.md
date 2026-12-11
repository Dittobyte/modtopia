# Community Achievements: design

State: both halves work in the game on 2.0.1 (seen on Windows; Linux has the same loader calls from Pokopia Native 1.5.0). On 3.0.0, only counters with mapped save fields are enabled; position-based tracking and achievements with unverified save offsets are hidden. The service runs at https://achievements.pokopia-native.workers.dev since
2026-11-11, and a game run reported to it and got the counts back.

## What it is

Achievements for things the game itself keeps count of, and, for players who turn sharing on, how many players have earned each one
("12 % of players have Master Crafter").

## The local half (in `src/mod.c`)

- A table of counters read from the loaded save: a number (things crafted, days in a row), or how many entries of one of the save's
  history lists are filled (Pokedex, habitats, recipes, relics). The offsets come from the save's own serializer, per game version.
  The 3.0.0 profile currently enables mapped habitat, recipe, town-level, memory-piece, tutorial and story-scene counters. The story-scene
  bitset is confirmed by the 3.0.0 `Event::SetSceneMarkedPlayed` writer; other counters remain disabled until their offsets and meanings
  are confirmed.
- A table of achievements: an id, a name, a sentence, a counter and the amount that earns it.
- The mod only reads. It checks 15 seconds after the save is loaded, every 10 seconds, and at each save.
- What is earned is kept in the mod's own folder (`earned.tsv`), with a page (`achievements.html`) showing progress on the rest.
- Each achievement has a picture (`images/`, from Microsoft's Fluent Emoji, MIT, with its licence): beside the message when it is
  earned, and on the page.
- A save played before the mod was installed gets one message for everything already earned, not one per achievement.

## Each player's own (0.4.2)

- On Recompia, where several people can play one game folder with their own profile, each player's achievements are their own. The
  mod asks the host for the save identity (the selected account: Recompia's own API 0.7, the call right after `notify_image`; it is
  taken only from a host that says exactly 0.7, since Modtopia's next API puts another call there). The key is the account's 16 bytes
  in hex, as the host names its account folders (`config/accounts/<key>/` for settings).
- The player's files are in `accounts/<key>/` of the mod's folder: `earned.tsv`, `tracked.tsv`, `achievements.html`,
  `achievements.json` and `player.id` (so each player is counted on their own by the service). Shared by all, in the mod's folder:
  `list.tsv`, `shared.tsv`, `img/` (the page and the json point at `../../img/`), and the test aids.
- The identity is asked for at each save load and each check, on the game's thread. No player's file is read or written before it is
  known. When it changes, the last player's counts are saved and forgotten, and the new player's are read.
- On a host without save identities everything stays in the mod's folder, as in 0.4.1. A host with them but no account selected
  earns nothing until there is one.
- The first player seen after the update keeps the progress so far: when their folder has no `earned.tsv`, the mod's folder has one
  and no `accounts/*` folder exists yet, the player's files are copied into their folder (0.4.3; 0.4.2 moved them). The mod's folder
  keeps its own, so going back to an older version still shows them. The copy is made in `accounts.adopt/` beside `accounts/` and
  renamed into place whole, so a copy cut off half way is never a player's folder. The Recompia launcher makes the same copy with
  the same rule before the first start, and reads the active player's `earned.tsv` for its Achievements page.

## The shared half

- **The mod** (`src/mod.c`): with sharing on, it makes a random id once for each player (`player.id` in their folder), and after
  each check that found something new (and once a session) sends `{ "player", "game", "earned": [ids] }` to the service, at most once
  a minute. The answer carries the counts; they are kept in `shared.tsv`, shown on the page ("51% of players have it") and in the
  message for a new one.
- **The loader** (API 0.4, SPEC section 20): the mod's `mod.toml` names the one host it reaches; the loader refuses any other address.
- **The service** (`service/`): a Cloudflare Worker with a D1 database. `POST /api/report` and `GET /api/stats`. It keeps the random
  id, the day of the first report, the reported ids with the day, and the counts. It takes only ids of the mod's own list, and one
  report every 20 seconds from one id. `node service/test_worker.mjs` tests it; `node service/serve.mjs 8791 40` runs it on this PC
  with made-up players (start the game with `COMMUNITY_ACHIEVEMENTS_URL=http://localhost:8791` and `"localhost"` added to the test
  copy's `network` list).

## Privacy

- Sharing is on unless the player turns it off (F1 > Mods > Community Achievements). The first time, a message on the screen says
  that achievements are shared without a name and where to turn it off, ten seconds before anything is sent.
- The player id is a random number made on the player's PC and kept in the player's folder; it is not made from the account, a name
  or the save, and the account's key is never sent. Deleting the file makes a new one.
- Only the list of earned achievement ids and the game version are sent. Never the save, the player's name, or anything from the PC.
- The numbers are for fun: a changed save or a changed mod can report anything.

## Still open

- The service cannot tell a real player from a made-up id. One id may report every 20 seconds, and Cloudflare's rate limiter allows
  one address 6 reports a minute, but that limiter is loose: in a test about 25 quick reports passed before it refused.
- On Linux the network for mods comes with Pokopia Native 1.5.0. The mod's report from a Linux game has not been seen yet (the
  test PC's Linux game does not get past loading); the host's call itself is tested there.
- The final list of achievements. The counters were checked against one early save; four lists were still empty there (dishes, relics,
  photos, buildings), so only "the first one" is asked of them for now. The crafting counter, the challenge points, the trainer level
  and the play time are logged but not used until their meaning is checked.
- When the list changes, the service's list (`service/worker.js`) must be deployed again with it.
