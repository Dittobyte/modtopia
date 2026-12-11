---
title: Host guide
nav_order: 9
---

# Implementing a Modtopia host

A *host* is a game build that runs Modtopia mods: Pokopia Native and Recompia. This page is everything a host must do. It is
written so a host can be built from it alone, in its own codebase, under its own licence: link the MIT core (or write your own against
the same behaviour) and pass the example mods as tests.

Every mod sees the same things on every host, and they are all about **the game**:

| A mod reaches | Through | Never |
|---|---|---|
| game functions and instructions | hook points named in `mod.toml`, checked by the instruction word | a host's own symbols |
| game memory | `mem_read` / `mem_write` by guest address | raw pointers |
| registers at a hook | `reg_get` / `reg_set` / `vreg_get` / `vreg_set` | a register-file struct |
| game files | their RomFS path | a host's folders |

## 1. The pieces

| | What | Licence |
|---|---|---|
| `sdk/include/modtopia/modtopia.h` | the mod-facing ABI (`MtHost`, hooks, events, settings). Stable within a major version | MIT |
| `sdk/include/modtopia/modtopia_host.h` | the core's API for hosts and the `MtBackend` a host fills | MIT |
| `core/src/*.c` | the shared core: discovery, unpacking, manifests, resolution, settings, the hook plan, the overlay list, code loading, events, hook dispatch | MIT |
| `tools/modtopia` | the core on the command line, for launchers and builders | MIT |
| `tests/conformance` | the conformance check a host passes | MIT |
| `mappings/<game version>.toml` | community names for game functions, globals and fields | MIT |

The core is C11 with no dependencies (Windows, Linux, macOS). A host can compile it into its runtime and call it from any language with a C FFI.

## 2. The host's backend (`MtBackend`)

```c
MtBackend be = {.size = sizeof be};
be.host_name = "Recompia 1.0"; be.game_version = "3.0.0"; be.game_build_id = "<main's build id, hex>";
be.platform = mt_platform();          /* "windows-x64", "linux-x64", ... */
be.log = ...;                         /* one line, with a level */
be.mem_read = ...; be.mem_write = ...;      /* guest address, bytes; MT_ERR_FAULT outside the guest's memory or on a fault */
be.module_base = ...;                 /* "main", "sdk", "subsdk0" -> guest address */
be.reg_get = ...; be.reg_set = ...;   /* host_ctx: whatever the host passed to mt_hook_dispatch (its register file) */
be.vreg_get = ...; be.vreg_set = ...; /* v0..v31, 16 bytes each */
be.call_guest = ...;                  /* a game function on the current game thread; the caller's registers come back unchanged */
be.call_original = ...;               /* replace hooks: the function at site with host_ctx's registers, its hook skipped once */
be.hook_built_in = ...;               /* 1 if a point of this kind is built into the game at addr */
be.game_has_file = ...;               /* "a/b.ext" is one of the game's RomFS files */
be.file_note = ...;                   /* optional: a note when replacing that file needs more than a restart */
be.game_file_size = ...;              /* patches: a game file's size in its RomFS, -1 when none (the overlay not counted) */
be.game_read = ...;                   /* patches: n bytes of it from an offset; how many were read */
/* API 0.2, each optional (a mod's call then returns MT_ERR_VERSION): */
be.notify = ...;                      /* a short message over the picture for some seconds */
be.screenshot = ...;                  /* the next presented picture as a PNG at an absolute path (the host's menus left out) */
be.save_dir = ...;                    /* the player's save folder */
be.pad_read = ...; be.pad_hold = ...; /* player p's combined input; the mods' added input (the core combines every mod's) */
be.key_down = ...;                    /* a keyboard key held, by the name key settings store */
be.color_matrix = ...;                /* a 3x4 matrix over the final picture (the core picks the last loaded mod's), NULL: none */
be.pad_block = ...;                   /* API 0.3: input the game must not see (buttons, whole sticks), applied before pad_hold's */
be.ui_visible = ...;                  /* API 0.3: 0 leaves out what the game draws over its 3D picture (HUD, menus, text) */
be.net_request = ...;                 /* API 0.4: one HTTP(S) request off the calling thread, answered once through done() from any thread;
                                         follow no redirects, send no cookies or sign-in. NULL: no network for mods on this host
                                         (Pokopia Native: WinHTTP on Windows, libcurl on Linux) */
be.notify_image = ...;                /* API 0.6: notify with a picture beside the text: MT_NOTIFY_IMAGE x MT_NOTIFY_IMAGE RGBA, already read
                                         from the mod's PNG and fitted by the core. NULL: the text goes out alone through notify */
be.guest_alloc = ...;                 /* API 0.9: n bytes of guest memory for a mod, 16-byte aligned, never given out again (the core zeroes
                                         it and holds a mod to MT_GUEST_ALLOC_MAX); 0 when there is none. NULL: none for mods on this host */
be.request_quit = ...;                /* API 0.9: a mod asks for the game to end as closing the window does, with the host's question to the
                                         player first (ask 1) or at once (0); returns before the game ends. NULL: mods cannot */
be.draw_line = ...; be.draw_rect = ...; be.draw_text = ...;
                                      /* API 0.10: shapes over the game's picture in its 2D space of 1920 by 1080, colours 0xRRGGBBAA: shown
                                         once with the next picture presented, over the game's own 2D and under the host's menus. NULL: none */
be.pointer_read = ...;                /* API 0.11: where the pointer is in the game's 2D space, its buttons, the wheel's notches since the last
                                         call, and whether it is over the game's picture. NULL: no pointer */
be.ask = ...;                         /* API 0.11: a question to the player in the host's own box, which names the mod: a line of text
                                         (MT_ASK_TEXT) or yes / no (MT_ASK_CONFIRM); answered once through done() from any thread. NULL: none */
be.save_identity = ...;               /* API 0.12: selected local title/account (title_id and 16-byte account_id); NULL: none */
be.audio_write = ...; be.audio_queued = ...; be.audio_clear = ...;
                                      /* API 0.5: PCM16 stereo at 48000 Hz a voice (MT_AUDIO_VOICES of them), mixed under the game's
                                         own output; any thread calls them. NULL: no sound for mods on this host */
```

Registers are numbered `x0..x30` = 0..30, `sp` 31, `pc` 32 (read only), `nzcv` 33, `fpcr` 34, `fpsr` 35. `nzcv` is in the NZCV register's own
layout (N, Z, C, V in bits 31..28).

## 3. The order of calls

1. **Before the game starts:**
   ```c
   MtOptions opt = {.mods_dir = "<game>/mods", .mappings_dir = "<where the mappings are>"};
   MtLoader *L = mt_loader_new(&opt, &be);
   /* Optional (before scan): pick a profile with mt_loader_set_config_account(L, hex32), or leave be.save_identity as the default. */
   mt_loader_scan(L);                 /* discover, unpack, resolve; reads mods/modtopia.toml and config/ */
   ```
   Before the player has allowed a mod's code, the host keeps it from running (see "Code the player has not allowed" below). Set
   `opt.allowed_code_only = 1` before `mt_loader_new`, or call `mt_loader_hold(L, id, why)` after the scan.
2. **Lay the data mods over the game's files.** `mt_loader_overlay_root(L, i)` for `i < mt_loader_overlay_count(L)`. Index 0 has the highest
   priority (the last mod loaded). The player's own LayeredFS folder, if the host has one, may stay first. Files with the same path: the root
   that comes first wins. Folders merge.
3. **Start the code mods:** `mt_loader_start(L)`. It:
   - checks each mod's points against the game (the instruction word, and `hook_built_in`);
   - loads the libraries in load order;
   - calls each entry point.

   The game has not run yet.

   **Code the player has not allowed.** A mod whose code is new or changed has `MT_MOD_NEW_CODE` (the checksum is not in `known-code.toml`).
   `mt_loader_start` only logs a warning for it. A host that must ask the player first holds it for this run, with either:
   - `opt.allowed_code_only = 1`: every mod with `MT_MOD_NEW_CODE` is held, from the scan on;
   - `mt_loader_hold(L, id, why)`: that one mod, for any reason the host has. Call it after the scan and before `mt_loader_start`.

   A held mod is not started and its library is never loaded. Its state is off, its flags have `MT_MOD_HELD`, and its message says why. Its data
   goes with it: its folders are not in the overlay list and its `patches/` are not applied. A mod that needs it (a required dependency) does
   not start either, and its message names the held mod; a mod that only wants it as an optional dependency starts without it. Every other mod
   runs, including other code mods the player has allowed.

   The hook plan does not change, so allowing the mod later needs no rebuild of the game, and the launcher's `modtopia plan` agrees with the
   game. Nothing is written to `mods/modtopia.toml`: the player's switch stays as it was, and the next run without the hold loads the mod.

   When the player allows it (`mt_loader_trust_mod`), it runs from the next start. Do not use `mt_loader_set_enabled` for this: that saves a
   change to the player's own switch. Do not use `no_code` either: that holds every code mod, the allowed ones too. `modtopia list
   --allowed-code-only` shows which mods a host with this option would hold.
4. **When the game's files can be read** (its RomFS is mounted), before the game reads them:
   - `mt_loader_apply_patches(L)`: each mod's `patches/` applied to the game's own files (`game_file_size`, `game_read`), once per patch
     and game build ([patches.md](patches.md)). When it returns more than 0, lay the overlay again (step 2): the list now has the patched
     files' folders.
   - `mt_loader_check_data(L)`: warns about data mods none of whose files is one of the game's.
5. **At every hook point the game reaches:**
   ```c
   if (mt_hook_dispatch(L, site, my_register_file) == MT_HANDLED) { return from the game function now; }
   ```
   `site` is the point's guest address.
6. **Once a game frame, on the game's thread** (at its present): `mt_loader_frame(L)`. FrameStart, then AreaEntered and SaveLoaded from the
   mappings' `[core] area`, and LinkPlayStarted and LinkPlayEnded from `[core] online` (API 0.11). Before FrameStart it runs what waited for
   the game's thread: the network's answers, the mods' deferred calls and the player's answers.
7. **After the game commits its save:** `mt_loader_save_written(L)`.
   - **When the player presses or lets go of a pointer button over the game's picture** (API 0.9; a host without a pointer skips this):
     `mt_loader_pointer(L, &p)`, on the game's thread, with the place in the game's 2D space of 1920 by 1080. When it returns 1 a mod took the
     click: keep it from the game. A host whose window has a thread of its own keeps the clicks until the game's next frame.
8. **For Link Play:** `mt_loader_gameplay_mods(L, fn, user)` gives each mod with `scope = "all"` as `id@version` (mods with `scope = "host"` or `"client"` — including legacy `affects = "local"` and `"visual"` — are left out). Sort them, then add each to the session's
   mods fingerprint with the co-op module's `coop_mods_add`, after the host's own features. Two hosts then refuse the same mismatches.
   `mt_loader_host_mods(L, fn, user)` gives the mods with `scope = "host"` for logging or host-side notices.
9. **In a mod list (launcher, the game's menu): conflicts** (`conflicts` in mod.toml, 0.13). A mod with `MT_MOD_BLOCKED` is off because a
   mod it conflicts with is on. Keep it in the list, draw its switch as unavailable, and show its `message` ("incompatible with Date and Time,
   which is on"). `mt_loader_blocker(L, id)` gives that mod's index; offer "Disable <its name> and switch this on", which is
   `mt_loader_enable_instead(L, id)`. `mt_loader_set_enabled(L, id, 1)` on a blocked mod returns `MT_ERR_STATE` and changes nothing.
   `MtModInfo.conflicts` lists the ids its own mod.toml names; `mt_loader_conflicts(L, a, b)` reads the pair both ways. On the command line:
   `modtopia list --json` has `conflicts` and `blocked_by`, and `modtopia enable <mods> <id> --instead` does the swap.

## 4. Hook points: what the host must build

- **Before it builds the game,** the host (or its launcher) asks for the plan:
  ```
  modtopia plan <game>/mods --game 2.0.1 --mappings <dir> --out hooks.tsv
  ```
  `hooks.tsv` is `"modtopia hooks 1"`: comment lines (`# game`, `# hash <sha256>`), then one `module<TAB>offset<TAB>kind<TAB>word` line a
  point, sorted, one per address.
- **At each line** the host puts a stop in the game's code, right before that instruction. It refuses a line whose word doesn't match.
- **Kinds:**
  - `observe`: call the handlers, carry on.
  - `take_over`: call them; on `MT_HANDLED` return from the game function at once, with the registers as the handlers left them.
  - `replace`: the function's entry, the same as take over, but once per call. A loop back to the first instruction doesn't stop again.
- **The stop calls the core** with the state of the registers as the game has it at that instruction. Before the call, every register value the
  function holds must be in the register file the handlers read. After it, re-read the ones they may have changed.
- **When the plan's hash changes, rebuild.** A changed set of points means a rebuild; a changed mod library doesn't. Pokopia Native's launcher
  compares the hash with the one stored beside the built game.
- **Tell the core what was built in** (`hook_built_in`), so a mod whose points are missing is turned off with a message instead of silently
  doing nothing.
- `call_original` runs the function at `site` with the stop's registers, its own stop at `site` skipped once (a thread-local "skip this site"
  flag is enough). It leaves the function's results in those registers.

## 5. Threads

- Hooks run on whatever game thread reaches them, possibly several at once; the core's dispatch takes no lock.
- Event handlers run on the thread that posts. The core events are posted on the game's thread.
- Settings changes made in a menu reach the mod on the menu's thread.

## 6. Files a host keeps

| File | What |
|---|---|
| `mods/` | what the player put in |
| `mods/modtopia.toml` | the player's order and switches, `disabled` and `enabled` (the core writes it) |
| `mods/.modtopia/` | unpacked packages; `known-code.toml`: code the player has allowed |
| `config/<id>.toml` | each mod's settings (the core writes it) |

## 7. Tests a host should pass

[tests/conformance](https://github.com/Dittobyte/modtopia/blob/main/tests/conformance/README.md) is the check, the same for every host:
1. the core's own tests;
2. the example mods on the real game, with `check_log.py` reading the host's log (the core events at the right moments, the three kinds of hook
   point, mapped names, the data check);
3. what a log cannot show: Field of View's visible effect, the settings screen, Link Play with a gameplay mod on one side only, a rebuild when
   the hook points change.

## 8. Pokopia Native's implementation

For reference, not for copying into a GPL project unless you want to: `src/nxrt/host/mods.c` (the backend), `src/nxlift` (`--hooks`: stops
compiled into the recompiled code, `nxw_game_hooks` exported), `src/nxrt/front/menu_mods.c` (the F1 Mods tab).
