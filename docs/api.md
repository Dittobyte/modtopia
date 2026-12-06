---
title: API reference
nav_order: 6
---

# API reference

Everything a mod sees is in [`modtopia.h`](https://github.com/Dittobyte/modtopia/blob/main/sdk/include/modtopia/modtopia.h). Its comments are the
authority. This page lists every function and type with a short example. In the examples `host` is the `const MtHost *` and `mod` the
`MtMod *` your entry point received.

- `MT_API_VERSION` is `major << 16 | minor` (now 0.12). A host loads a mod built against the same major and a minor up to its own.
- A function marked with an API version (0.2 and later) may be missing on an older host. Check `MT_HOST_HAS(host, field)` before calling it.
  A host may also set a field to `NULL` when it cannot do that thing; then the mod does without.
- Hooks run on the game's own threads, possibly several at once. Keep handlers short and never block.

## The entry point

```c
#include <modtopia/modtopia.h>
MT_DECLARE_MOD()                        /* once: the SDK version the mod was built against */

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {   /* mod.toml `entry`, default mod_init */
    return MT_OK;
}
```

`MtModInitFn` is the type of the entry point. C++ mods write `MT_EXTERN_C MT_EXPORT int mod_init(...)`.

## Results

| Value | Meaning |
|---|---|
| `MT_OK` (0) | done |
| `MT_ERR` (-1) | a generic failure (the log says why) |
| `MT_ERR_UNKNOWN` (-2) | no such hook point, setting, event or name |
| `MT_ERR_FAULT` (-3) | a guest address that is not mapped |
| `MT_ERR_STATE` (-4) | not allowed here (a register write in an observe hook, a guest call off a game thread) |
| `MT_ERR_VERSION` (-5) | the host is older than this call |

## The host table

`MtHost` fields before the functions: `size` (use with `MT_HOST_HAS`), `api_version`, `host_name` (for logs; never branch on it),
`game_version` (`"2.0.1"`), `game_build_id`, `platform` (`"windows-x64"`, `"linux-x64"`, `"macos-arm64"`).

```c
if (strcmp(host->game_version, "2.0.1") != 0) return MT_ERR;
```

## Logging and this mod

| Function | What |
|---|---|
| `log(mod, level, line)` | one log line; levels `MT_LOG_DEBUG`, `INFO`, `WARN`, `ERROR` |
| `mod_id(mod)`, `mod_version(mod)` | this mod's id and version |
| `mod_dir(mod)` | its unpacked package folder (UTF-8), for files of its own |
| `frame()` | the current game frame |
| `time_ns()` (0.11) | a clock that only goes forward, in nanoseconds; any thread |

```c
host->log(mod, MT_LOG_INFO, "hello");
mt_logf(host, mod, MT_LOG_INFO, "frame %llu", (unsigned long long)host->frame());   /* printf style helper */
const char *dir = host->mod_dir(mod);
uint64_t t0 = host->time_ns();
```

## Hooks

| Function | What |
|---|---|
| `hook(mod, point, fn, user)` | attach `fn` to a hook point declared in `mod.toml` |
| `reg_get(ctx, reg)`, `reg_set(ctx, reg, value)` | an integer register: `x0`..`x30` are 0..30; also `MT_REG_SP`, `MT_REG_PC`, `MT_REG_NZCV`, `MT_REG_FPCR`, `MT_REG_FPSR` |
| `vreg_get(ctx, v, out16)`, `vreg_set(ctx, v, in16)` | a vector register `v0`..`v31`, 16 bytes |
| `hook_address(ctx)` | the point's guest address |
| `hook_kind(ctx)` | `MT_HOOK_OBSERVE`, `MT_HOOK_TAKE_OVER` or `MT_HOOK_REPLACE` |
| `call_original(ctx)` | in a replace hook: run the game's function with the current registers |

Handler results: `MT_CONTINUE` (0) and `MT_HANDLED` (1). The type is `MtHookFn`: `int fn(MtHookCtx *ctx, void *user)`.

```c
static int h(MtHookCtx *ctx, void *user) {
    const MtHost *host = user;
    uint64_t obj = host->reg_get(ctx, MT_REG_X0);            /* first argument */
    host->reg_set(ctx, MT_REG_X0, 1);                        /* not in an observe hook */
    float f = mt_vreg_f32(host, ctx, 0);                     /* helper: low 32 bits of v0 as a float */
    mt_vreg_set_f32(host, ctx, 0, f * 2.0f);                 /* helper: write it back */
    uint8_t v[16]; host->vreg_get(ctx, 1, v); host->vreg_set(ctx, 1, v);
    (void)obj;
    return host->hook_kind(ctx) == MT_HOOK_REPLACE ? host->call_original(ctx) : MT_CONTINUE;
}
host->hook(mod, "my_point", h, (void *)host);
```

## Game memory and calls

| Function | What |
|---|---|
| `mem_read(addr, out, n)`, `mem_write(addr, in, n)` | game memory by guest address |
| `module_base(module)` | a module's base (`"main"`, `"sdk"`, `"subsdk0"`), 0 if none |
| `resolve(mod, name)` | the address of a mapped name or `"main+0x1234"`, 0 if unknown |
| `call_guest(addr, regs)` | call a game function with an `MtCall` (`x[8]`, `v[8][16]`); results are left in the same struct. Game threads only |
| `guest_alloc(mod, n)` (0.9) | `n` bytes of zeroed game memory for this mod, 16-byte aligned; no free; at most 1 MiB in all |

```c
uint64_t gm = host->resolve(mod, "GameMgr");
uint64_t base = host->module_base("main");
int ok;
uint32_t v = mt_read_u32(host, gm, &ok);                    /* helper: read a u32 and say whether it worked */
uint8_t one = 1;
host->mem_write(gm + 0x18, &one, 1);
uint64_t text = host->guest_alloc(mod, 64);
MtCall c = { .x = { text } };
host->call_guest(host->resolve(mod, "Weather::Set"), &c);   /* an example call; see Mappings for the arguments */
```

## Events

| Function | What |
|---|---|
| `subscribe(mod, event, priority, fn, user)` | handle an event. Priorities `MT_PRIORITY_HIGHEST` (200), `HIGH` (150), `NORMAL` (100), `LOW` (50), `LOWEST` (0) |
| `post(mod, event, data, size, cancellable)` | post an event, your own named `"<mod id>:<name>"`; returns 1 if a handler cancelled it |

The handler type is `MtEventFn`: `int fn(MtMod *mod, const MtEvent *ev, void *user)`, returning `MT_EVENT_CONTINUE` (0) or `MT_CANCEL` (1).
`MtEvent` has `name`, `data`, `size`, `cancellable` and `frame`.

Core events and their data:

| Event | Data type |
|---|---|
| `FrameStart` | `MtFrameData { frame }` |
| `AreaEntered` | `MtAreaData { area, previous, name }` (`name` may be `NULL`) |
| `SaveLoaded`, `SaveWritten` | `MtSaveData { count }` |
| `PointerClick` (0.9, cancellable) | `MtPointerData { x, y, button, down }`; `button` is `MT_POINTER_LEFT`, `RIGHT` or `MIDDLE`; x and y in a space of 1920 by 1080 |
| `LinkPlayStarted`, `LinkPlayEnded` (0.11) | none |

```c
static int on_click(MtMod *mod, const MtEvent *ev, void *user) {
    const MtPointerData *p = ev->data;
    return (p->down && p->button == MT_POINTER_LEFT && p->x < 100) ? MT_CANCEL : MT_EVENT_CONTINUE;
}
host->subscribe(mod, "PointerClick", MT_PRIORITY_HIGH, on_click, NULL);
host->post(mod, "my_mod:ready", NULL, 0, 0);
```

## Settings

| Function | What |
|---|---|
| `config_bool(mod, key)`, `config_number(mod, key)` | a bool or number setting |
| `config_string(mod, key)` | a choice, text or key setting; valid until the next change |
| `on_config_changed(mod, fn, user)` | `fn(mod, key, user)` runs for each change the player makes while the game runs (on the menu's thread) |
| `config_set(mod, key, value)` (0.10) | change one of your own settings; `value` as the config file would hold it |
| `config_set_choices(mod, key, names, n)` (0.10) | give a `choice` setting a list only the running game knows (1 to 256 names) |

```c
double speed = host->config_number(mod, "speed");
int on = host->config_bool(mod, "on");
const char *mode = host->config_string(mod, "mode");
host->config_set(mod, "speed", "2.5");
const char *names[] = { "Apple", "Berry" };
host->config_set_choices(mod, "item", names, 2);
```

## Talking to the player (0.2 and later)

| Function | What |
|---|---|
| `notify(mod, text, seconds)` | a short message over the picture |
| `notify_image(mod, text, seconds, png_path)` (0.6) | the same with a small PNG beside it |
| `screenshot(mod, path, out, out_n)` | save the next picture as a PNG; the full path goes to `out` |
| `ask_text(mod, title, initial, max_bytes, done, user)` (0.11) | ask for a line of text; `done` is an `MtAnswerFn` |
| `ask_confirm(mod, question, done, user)` (0.11) | ask a yes or no question |
| `request_quit(mod, ask)` (0.9) | ask the host to end the game; `ask` 1 asks the player first |

```c
if (MT_HOST_HAS(host, notify) && host->notify) host->notify(mod, "Photo saved", 3.0);
host->notify_image(mod, "Hello", 3.0, "C:/path/to/icon.png");
char path[260]; host->screenshot(mod, "my_mod/shot.png", path, sizeof path);
static void answer(MtMod *mod, int ok, const char *text, void *user) { /* ok 0: the player closed it */ }
host->ask_text(mod, "Name your town", "", 32, answer, NULL);
host->ask_confirm(mod, "Really?", answer, NULL);
host->request_quit(mod, 1);
```

## Files

| Function | What |
|---|---|
| `save_dir(mod)` (0.2) | the player's save folder, to copy from only; never write in it |
| `save_identity(mod, out)` (0.12) | the selected local `MtSaveIdentity` (`title_id`, `account_id[16]`), `MT_ERR_STATE` if none |
| `data_dir(mod)` (0.2) | a folder this mod may keep its own files in |

```c
const char *saves = host->save_dir(mod);
const char *mine = host->data_dir(mod);
```

## Input (0.2, 0.3, 0.11)

`MtPad` holds `buttons` (bits `MT_PAD_A`, `B`, `X`, `Y`, `LSTICK`, `RSTICK`, `L`, `R`, `ZL`, `ZR`, `PLUS`, `MINUS`, `LEFT`, `UP`, `RIGHT`,
`DOWN`) and sticks `lx ly rx ry` from -32767 to 32767 (up and right positive). `MtPointer` holds `x`, `y`, `buttons`, `wheel` and `inside`.

| Function | What |
|---|---|
| `pad_read(mod, p, out)` | player `p`'s input as the game last asked, before what mods hold or block |
| `pad_hold(mod, p, add)` | input this mod adds to player `p`'s until its next call; `NULL` lets go |
| `pad_block(mod, p, mask)` (0.3) | input the game no longer sees: the buttons set in `mask`, and a stick whose value in `mask` is not 0 |
| `key_down(mod, key)` | 1 while a keyboard key is held, by its name (`"F2"`, `"H"`, `"Left Shift"`) |
| `pointer_read(mod, out)` (0.11) | where the pointer is, in the 1920 by 1080 space |

```c
MtPad pad; host->pad_read(mod, 0, &pad);
MtPad hold = { .buttons = MT_PAD_B };
host->pad_hold(mod, 0, &hold);
MtPad block = { .buttons = MT_PAD_LSTICK };
host->pad_block(mod, 0, &block);
if (host->key_down(mod, "F3")) { /* ... */ }
MtPointer ptr; host->pointer_read(mod, &ptr);
```

## The picture (0.2, 0.3, 0.10)

| Function | What |
|---|---|
| `color_matrix(mod, m12)` | a colour matrix over the final picture: `r' = m[0] r + m[1] g + m[2] b + m[3]`, then `g'` from `m[4..7]` and `b'` from `m[8..11]`; `NULL` takes it away |
| `ui_visible(mod, visible)` (0.3) | 0 hides everything the game draws over its 3D picture, 1 shows it again |
| `draw_line(mod, x0, y0, x1, y1, width, rgba)` (0.10) | a line, in the 1920 by 1080 space, colour `0xRRGGBBAA` |
| `draw_rect(mod, x, y, w, h, rgba)` (0.10) | a filled rectangle |
| `draw_text(mod, x, y, size, rgba, text)` (0.10) | one line of UTF-8 text (up to 255 bytes) |

What is drawn shows once, with the next picture: draw again each frame. At most 2048 shapes a mod a frame.

```c
const float sepia[12] = { .39f,.77f,.19f,0, .35f,.69f,.17f,0, .27f,.53f,.13f,0 };
host->color_matrix(mod, sepia);
host->ui_visible(mod, 0);
host->draw_line(mod, 0, 0, 1920, 1080, 2.0f, 0xff0000ff);
host->draw_rect(mod, 10, 10, 200, 40, 0x000000a0);
host->draw_text(mod, 16, 16, 28, 0xffffffff, "Hello");
```

## Sound (0.5)

Audio is 16-bit stereo at 48000 Hz (left, right, left, ...). These three may be called from a thread of the mod's own.

| Function | What |
|---|---|
| `audio_write(mod, stereo, frames)` | add sound under the game's own; returns how many frames were taken |
| `audio_queued(mod)` | how many of this mod's frames still wait to be played |
| `audio_clear(mod)` | drop the waiting frames |

```c
int16_t buf[480 * 2] = {0};
int taken = host->audio_write(mod, buf, 480);
int waiting = host->audio_queued(mod);
host->audio_clear(mod);
```

## The network (0.4)

A mod reaches only the hosts its `mod.toml` names in `network`. `MtNetFn` is `void fn(MtMod *mod, int status, const char *body, size_t n, void *user)`:
`status` is the HTTP status (0 if there was none), and `body` ends in a 0.

| Function | What |
|---|---|
| `net_request(mod, method, url, body, done, user)` | `"GET"` or `"POST"`, an `https://` URL on a named host, an optional body (JSON, at most 64 KiB); `done` runs at the start of a later frame |

```c
static void got(MtMod *mod, int status, const char *body, size_t n, void *user) { /* status 200 ... */ }
host->net_request(mod, "GET", "https://stats.example.org/top", NULL, got, NULL);   /* mod.toml: network = ["stats.example.org"] */
```

## Working with threads and other mods (0.11)

| Function | What |
|---|---|
| `defer(mod, fn, user)` | run `fn(mod, user)` once on the game's thread at the start of the next frame; any thread may call it |
| `provide(mod, name, api)` | offer a pointer under the name `"<this mod's id>:<name>"` |
| `find(mod, name)` | what another mod provides, by its full name, or `NULL` |

```c
static void later(MtMod *mod, void *user) { /* on the game's thread: call_guest works here */ }
host->defer(mod, later, NULL);
static const struct { int version; } api = { 1 };
host->provide(mod, "api", &api);                        /* seen by others as "my_mod:api" */
const void *other = host->find(mod, "other_mod:api");   /* name the mod in [[dependencies]] */
```

## Helpers

Inline in the header, no host needed: `mt_logf` (printf style log), `mt_vreg_f32`, `mt_vreg_set_f32` (a float in the low 32 bits of a vector
register) and `mt_read_u32` (a u32 from game memory with a success flag). `MT_HOST_HAS(host, field)` says whether the host table has that
field.
