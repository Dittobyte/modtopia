# Evidence for the mappings

Each entry, and how it was identified. Found in our own dumps of the game, by reading its code with a disassembler (Pokopia Native's nxlift
`--dis`) and checking the effect in the running game.

## 2.0.1 (main 76a489f3...)

| Name | At | Evidence |
|---|---|---|
| `Camera::BuildProjection` | main+0x1f12114 | Builds a camera's projection from +0x148 (vertical field of view, radians: halved, then its tangent), +0x14c (aspect), +0x140 / +0x144 (near, far). Pokopia Native's wide view changes +0x14c here; the field-of-view example scales +0x148's value and the view widens |
| `Ui::WorldToScreen` | main+0x10fc06c | Maps a world point (x0's view, w2's index) to 1920x1080 pixels at x1; the markers over objects follow it (Pokopia Native's wide view, docs/wide-view.md) |
| `GameMgr::IsOnline` | main+0x207b0 | Loads the `GameMgr` pointer, returns bit 0 of +0x90; Link Play's checks call it (Pokopia Native's Story co-op) |
| `Story::Update` | main+0xba660 | Runs while GameMgr+0x8c bit 0 (the story system) is set, with the frame's time in s0; once a frame in the world |
| `LinkPlay::BuildPermissionMask` | main+0xb0f60 | Builds the session's permission mask at GameMgr+0x8c whenever a session starts or the town changes (Pokopia Native's Interact everywhere) |
| `GameMgr` | main+0x3561710 | The pointer the four functions above load |
| `GameMgr.stage` | +0x18 (1 byte) | The settings screens compare it with 12 (Palette Town) and with stage type 1 (stages 1-10, the story towns) |
| `Camera::LookAt` | main+0x1f12368 | Copies eye (x1), target (x2) and up (x3), 16 bytes each, to camera +0x10 / +0x20 / +0x30 and its float arguments to +0x148 (fov), +0x140 / +0x144 (near, far), +0x14c (aspect), then calls the view-matrix builder at +0x6c and `Camera::BuildProjection`. 15 callers. In the world it runs about 45 times a frame on short-lived cameras (through main+0x11061bc) whose values do not decide the picture: changing them there moves nothing on screen |
| `Camera::Update` | main+0x1f11e78 | Rebuilds a camera's view (the call at +0x30) and projection when its flags at +0x160 / +0x161 say so, then the view-projection. 40 callers. In the world, once a frame each: the game's own camera (called from main+0x8cc570), the engine's copy (from main+0x22bba00, the picture follows it), one more copy, and the UI's camera |
| `Clock::SetNow` | main+0x1129004 | Calls the function that asks the SDK for the current time and calendar, then stores year, month, day, hour, minute, second as six s32 at x0. 16 callers, the clock sync among them |
| `TimeMgr::Update` | main+0x1f79b8 | Adds the frame's time (s0) to the float seconds-of-day in the save (SaveRoot + 0x13d363c) each frame, and calls `TimeMgr::Sync` every 10 s |
| `TimeMgr::Sync` | main+0x1f9140 | Reads the real clock through `Clock::SetNow` and moves the game's clock by the difference |
| `Weather::Set` | main+0x1f8604 | Two script-command handlers call it with (EnvMgr + 0x10, id, lock, delay 0, fade -1 or seconds); with no delay it writes the id to SaveRoot + 0x13d3a56 and applies it; lock sets bit 1 of SaveRoot + 0x13d3630. Seen in the game: id 1 is clear, 2 cloudy, 3 rain (it starts after about 6 seconds and is full 10 seconds later, and waters the ground); 4 looked like 1. Where the game has no weather (a flag it checks itself) the call only stores the id |
| `Player::MoveSpeed` | main+0x6d8274 | Reads the stick thresholds from the second tuning table (entries 0xad to 0xb0: 5, 50, 120, 124; doubling 0xaf or 0xb0 stops the player), asks the character by two virtual calls for its walking speed (vtable +0x118) and running speed (+0x110), and blends them by the stick's tilt between the thresholds |
| `Player::SpeedFactor` | main+0x6cab44 | Returns entry 0x63 (mode 0) or 0x65 (mode 1) of the second tuning table (0x86 / 0x88 when the character's +0x5d bit 5 is set) as a float divided by 100; the movement code at main+0x6ca6e0 multiplies its speed by it |
| `Tuning` | main+0x36ca678 | The pointer the function above loads: an object of nine table pointers, filled by the loader at main+0x11297c0 |
| `Message::UpdateSpeed` | main+0xe954c4 | Called every frame for a message being shown: multiplies the language's factor (tuning table 3), the text speed setting's row and the fast-forward factor, and stores the characters per frame at the message +0x200 (`str s0,[x19,#0x200]` at +0x150); the reveal loop at main+0xe95640 adds it to its counter |
| `Item::MaxStack` | main+0x2a7f0c | Returns the u16 at the start of row 0 of a master table (`ldrh w0,[x8]` at +0x70), whatever its argument; the add-to-inventory path (main+0x5b5400) clamps each slot's one-byte count to it, and ten more places read the same row directly |
| `Drops::Roll` | main+0x7971b0 | Rolls a drop table row (four counts, four chances out of 10000, four items) into up to four 16-byte stacks, the count a byte at +0xc; block breaking (main+0x21f748) and nine other callers use it |
| `EnvMgr`, `SaveRoot` | main+0x35616f8, main+0x3561930 | The pointers those functions load |

## 1.0.5 (main 816c5358...)

| Name | At | Evidence |
|---|---|---|
| `Camera::BuildProjection` | main+0x1e225d4 | The same function instruction for instruction (found by its words; one match) |
| `Ui::WorldToScreen` | main+0x100c60c | The same function (found by its words; one match) |
| `GameMgr` | main+0x3451198 | The pointer the 1.0.5 settings refresher reads +0x18 of, as 2.0.1's does |
| `Camera::LookAt` | main+0x1e22828 | The same function (found by its words, 12 before and after; one match); its view-builder call is at +0x6c too |
| `Clock::SetNow` | main+0x1039844 | The same function (found by its words; one match) |

## The save's records (2.0.1)

The save's serializers name each field (a string like `m_craftCount`) right before writing it, with its place in the record. Seen in
the game, against `SaveRoot`:

| Record | Serializer | At |
|---|---|---|
| The player's record | main+0x5ca320 | SaveRoot + 0x108 |
| The story record | main+0x5d7520 | SaveRoot + 0x4a26a0 |
| The play time record | main+0x5d9f68 | SaveRoot + 0x4a5410 |

When the game saves, the serializers run on a copy elsewhere in memory, not on these.

Fields of the player's record, as one early save showed them:

| Field | Offset, size | What it holds |
|---|---|---|
| `m_pokemonDexHistory` | 0x6fa09c, 1024 | a byte of flags a species; bit 0 set for the ones in the Pokedex |
| `m_habitatHistory` | 0x6f889c, 6144 | 12 bytes a habitat; the first byte is 1 or 3 once found |
| `m_itemHistory` | 0x6d6071, 4600 | a byte of flags an item |
| `m_recipeHistory` | 0x6cfce4, 9000 | 6 bytes a recipe: the second 16-bit number is the order it was learned in |
| `m_emoteHistory` | 0x6d83ec, 128 | a byte an emote |
| `m_developmentLevel` | 0x74138c, 32 | a byte a town: its level |
| `m_ConsecutiveLoginDays` | 0x7415d8, 1 | days played in a row |
| `m_saveDate` | 0x7414d4, 4 | year (16 bits), month, day |
| `m_craftCount`, `m_challengePoint` | 0x7415a8, 2; 0x7415a4, 4 | counters (2 and 50 in that save); what resets them is not known |

The story record has `m_trainerLevel` at 0x1d60 (1 in that save).
