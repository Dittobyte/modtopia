---
title: Reference
parent: Mappings
nav_order: 1
---

# Mappings reference

Every name in `mappings/2.0.1.toml` and `mappings/1.0.5.toml`, written by hand. A generated reference comes later. The evidence for each entry
(how the community knows what it is) is in [`mappings/NOTES.md`](https://github.com/Dittobyte/modtopia/blob/main/mappings/NOTES.md). The format
is on the [Mappings](mappings.html) page.

Addresses are `module+offset`. A function's `word` is the instruction at its entry: a host refuses a wrong match. A name a game version's file
does not have turns the mod off with a message, so a mod covers only the versions it declares.

Game versions: **2.0.1** (main build `76a489f3...`) and **1.0.5** (main build `816c5358...`).

## How to use a name

### A function: observe

Look at the call, change nothing.

```toml
[[hooks."2.0.1"]]
name = "story_update"
target = "Story::Update"
kind = "observe"
```

```c
static int on_story(MtHookCtx *ctx, void *user) { return MT_CONTINUE; }
host->hook(mod, "story_update", on_story, NULL);
```

### A function: take over

Change registers or memory, then let the game carry on (`MT_CONTINUE`), or return from the function at once (`MT_HANDLED`).

```toml
[[hooks."2.0.1"]]
name = "projection"
target = "Camera::BuildProjection"
kind = "take_over"
```

```c
static int on_projection(MtHookCtx *ctx, void *user) {
    const MtHost *h = user;
    mt_vreg_set_f32(h, ctx, 0, mt_vreg_f32(h, ctx, 0));   /* change a float register here */
    return MT_CONTINUE;
}
host->hook(mod, "projection", on_projection, (void *)host);
```

### A function: replace

At the function's entry. Only one mod may replace a function.

```toml
[[hooks."2.0.1"]]
name = "is_online"
target = "GameMgr::IsOnline"
kind = "replace"
```

```c
static int on_online(MtHookCtx *ctx, void *user) {
    const MtHost *h = user;
    return h->call_original(ctx) == MT_OK ? MT_HANDLED : MT_CONTINUE;   /* ask the game's own, answer the same */
}
host->hook(mod, "is_online", on_online, (void *)host);
```

### A global: follow a pointer

```c
uint64_t mgr = 0;
host->mem_read(host->resolve(mod, "GameMgr"), &mgr, sizeof mgr);   /* the pointer's value */
```

### A field: read part of a structure

A field entry gives an offset and a size inside its type. Add the offset to the address of the object that holds it.

```c
uint8_t stage = 0;
host->mem_read(mgr + 0x18, &stage, 1);    /* "GameMgr.stage": offset 0x18, size 1 */
```

### An instruction inside a function

```toml
[[hooks."2.0.1"]]
name = "fov"
target = "Camera::BuildProjection"
offset = 0x34
word = 0x1e210800        # the instruction expected there
kind = "take_over"
```

## Functions

| Name | What it is | 2.0.1 | 1.0.5 |
|---|---|---|---|
| `Camera::BuildProjection` | `x0` = a camera. Builds its projection from its field of view, aspect, near and far | `main+0x1f12114` | `main+0x1e225d4` |
| `Ui::WorldToScreen` | maps a world point to 1920 by 1080 pixels at `x1`, through a view (`w2`) | `main+0x10fc06c` | `main+0x100c60c` |
| `Camera::LookAt` | (camera `x0`, eye `x1`, target `x2`, up `x3`; `s1` fov, `s2` near, `s3` far, `s4` aspect) sets the camera and builds its view | `main+0x1f12368` | `main+0x1e22828` |
| `Clock::SetNow` | `x0` = a date-time: the real clock as six 32-bit integers (year, month, day, hour, minute, second) | `main+0x1129004` | `main+0x1039844` |
| `GameMgr::IsOnline` | `w0` = 1 while a Link Play session is open | `main+0x207b0` | |
| `Story::Update` | the story system's per-frame update (`s0` = the frame's time) | `main+0xba660` | |
| `LinkPlay::BuildPermissionMask` | builds a session's permission mask whenever a session starts or the town changes | `main+0xb0f60` | |
| `Camera::Update` | `x0` = a camera: its view is built again from eye, target and up when they changed | `main+0x1f11e78` | |
| `TimeMgr::Update` | `x0` = the time manager, `s0` = the frame's time: the game's clock moves on | `main+0x1f79b8` | |
| `TimeMgr::Sync` | the game's clock is set by the real one (every 10 seconds and at loads) | `main+0x1f9140` | |
| `Player::MoveSpeed` | a character's movement from the stick: it asks for the walking speed (in `s0` after `+0x984`) and the running or walking speed (after `+0x9d8`) | `main+0x6d8274` | |
| `Player::SpeedFactor` | (character `x0`, mode `w1`: 0 or 1) returns in `s0` a factor from the tuning tables (percent / 100); other modes 1.0 | `main+0x6cab44` | |
| `Message::UpdateSpeed` | `x0` = a message: its characters per frame, stored at `+0x200` by the instruction at `+0x150` (from `s0`) | `main+0xe954c4` | |
| `Item::MaxStack` | returns in `w0` the most of an item in one slot: a 16-bit number the instruction at `+0x70` reads from the row in `x8` | `main+0x2a7f0c` | |
| `Drops::Roll` | (`x1` four stacks of 16 bytes, `x2` how many filled, `x3` the drop table's id); at its exit `+0x46c`: `x20` the stacks, `[x19]` the number | `main+0x7971b0` | |
| `Weather::Set` | (weather manager `x0`, id `w1`: 1 clear, 2 cloudy, 3 rain; lock `w2`; `s0` delay, `s1` fade seconds or -1) | `main+0x1f8604` | |

Example, a mod that watches the weather being set (observe, reading the id):

```toml
[[hooks."2.0.1"]]
name = "weather_set"
target = "Weather::Set"
kind = "observe"
```

```c
static int on_weather(MtHookCtx *ctx, void *user) {
    const MtHost *h = user;
    uint64_t id = h->reg_get(ctx, 1) & 0xffffffff;      /* w1 */
    (void)id;                                            /* use it: remember it, count it, show it */
    return MT_CONTINUE;
}
```

Hooks name the same point in each game version, so one library serves both: write a `[[hooks."2.0.1"]]` and a `[[hooks."1.0.5"]]` with the same
`name`, for the names that both versions have (`Camera::BuildProjection`, `Ui::WorldToScreen`, `Camera::LookAt`, `Clock::SetNow`).

## Globals

A pointer or a table at an address in `main`. `host->resolve(mod, "<name>")` gives the address that holds it; read the pointer with `mem_read`.

| Name | What it is | 2.0.1 | 1.0.5 |
|---|---|---|---|
| `GameMgr` | a pointer to the game manager | `main+0x3561710` | `main+0x3451198` |
| `EnvMgr` | a pointer to the environment manager: the weather manager is at `+0x10`, the time manager at `+0x58` | `main+0x35616f8` | |
| `SaveRoot` | a pointer to the loaded save's data | `main+0x3561930` | |
| `Tuning` | a pointer to nine pointers to the game's tuning tables (32-bit entries, mostly percent) | `main+0x36ca678` | |

```c
uint64_t env = 0, wm = 0;
host->mem_read(host->resolve(mod, "EnvMgr"), &env, sizeof env);
host->mem_read(env + 0x10, &wm, sizeof wm);   /* the weather manager */
```

## Fields

A place inside a structure, given as `{ offset, size }`. Fields of `Save.` are relative to `SaveRoot`.

| Name | What it holds | Offset, size | Versions |
|---|---|---|---|
| `GameMgr.stage` | the area the player is in (12: Palette Town; 1 to 10: the story towns) | `0x18`, 1 | 2.0.1, 1.0.5 |
| `GameMgr.permissions` | the permission mask's low 32 bits (36 in all, the rest at `+0x90`): 0 at the title, set once the world is up | `0x8c`, 4 | 2.0.1, 1.0.5 |
| `GameMgr.online` | bit 0: online (Link Play) | `0x90`, 1 | 2.0.1 |
| `Camera.eye` | x, y, z (floats), as `Camera::LookAt` stored them | `0x10`, 16 | 2.0.1 |
| `Camera.target` | the same, for the target | `0x20`, 16 | 2.0.1 |
| `Camera.up` | the same, for the up direction | `0x30`, 16 | 2.0.1 |
| `Camera.near` | near plane (float) | `0x140`, 4 | 2.0.1, 1.0.5 |
| `Camera.far` | far plane (float) | `0x144`, 4 | 2.0.1, 1.0.5 |
| `Camera.fov` | vertical field of view, radians (float) | `0x148`, 4 | 2.0.1, 1.0.5 |
| `Camera.aspect` | aspect ratio; 16:9 is 1.7778 (float) | `0x14c`, 4 | 2.0.1, 1.0.5 |
| `Save.clock_flags` | bit 1: the weather is locked (no new draw) | `0x13d3630`, 4 | 2.0.1 |
| `Save.time_of_day` | a float, seconds since midnight (0 to 86400) | `0x13d363c`, 4 | 2.0.1 |
| `Save.weather` | the current weather's id, 0 for none | `0x13d3a56`, 1 | 2.0.1 |

```c
float fov = 0;
uint64_t camera = host->reg_get(ctx, 0);               /* in a hook where x0 is the camera */
host->mem_read(camera + 0x148, &fov, sizeof fov);      /* "Camera.fov" */
```

## Areas

`[areas]` gives the names `AreaEntered` reports. So far: `12` is Palette Town (both versions).

## The core entries

Each file has a `[core]` table that the loader itself reads, not mods: `area` (the field behind `AreaEntered`, and `ready`, the field that
says the world is up) in both versions, and `online` (bit 0 of `GameMgr.online`, behind `LinkPlayStarted` and `LinkPlayEnded`) in 2.0.1.
