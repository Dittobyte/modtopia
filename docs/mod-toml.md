---
title: mod.toml
nav_order: 5
---

# mod.toml

Every mod has a `mod.toml` at the top of its package. It is TOML (dates and times aren't used). A host reads it before anything else: whether
the mod fits, what it needs, its settings and its hook points all come from here, so a launcher can show and check a mod without running it.

## Identity

| Field | | |
|---|---|---|
| `id` | required | 2-64 characters: lowercase letters, digits, `_`, `-`, starting with a letter. Unique, and never changed once published |
| `version` | required | a semantic version: `1.4.0`, `2.0.0-beta.1` |
| `name` | | shown to players (default: the id) |
| `authors` | | a list of names |
| `description`, `license`, `homepage`, `icon` | | shown in mod lists; `icon` is a PNG in the package |

## Fit

| Field | | |
|---|---|---|
| `loader` | | the Modtopia versions it works with, a range: `">=0.1.0 <1.0.0"`, `"^0.1"` |
| `game` | | the game versions it works with: `["3.0.0", "2.0.1", "1.0.5"]`. Left out: any. Another version turns it off with a message. `"2.0.1a"`, the label on players' dumps, is another name for `"2.0.1"`, here and in `[[hooks."<version>"]]` |
| `platforms` | | `["windows-x64", "linux-x64", "macos-arm64", "android-arm64"]`. Left out: all |
| `scope` | | Who must have the mod in Link Play: `"all"` (every player in the session needs it), `"host"` (only the host needs it; guests follow the host, e.g. clock or weather mods), or `"client"` (only you; never blocks Link Play). When omitted, inferred from `affects` / `tags` |
| `tags` / `affects` | | What the mod changes, using tags from [`hub/tags.json`](../hub/tags.json): `gameplay`, `camera`, `visual`, `texture`, `model`, `audio`, `ui`, `hud`, `time`, `weather`, `inventory`, `economy`, `map`, `dialogue`, `data`, `save`, `progress`, `net`, `integration` (a string or list of strings). Unknown tags produce a warning and are kept so newer tags never break older builds. Legacy single strings `affects = "gameplay"`, `"visual"`, and `"local"` remain valid aliases (`"gameplay"` → `scope = "all"`, `"visual"` → `scope = "client"`, `"local"` → `scope = "client"` + tag `"gameplay"`) |
| `enabled` | | `false`: the mod is off until the player switches it on (the default is `true`). What the player chose, on or off, wins and is kept |
| `network` | | The hosts the mod may reach, like `["stats.example.org"]`: names only, no `https://`, port or path. Mod lists show them to the player, and the mod's requests (`net_request`, API 0.4) go nowhere else. Without it the mod has no network call |

**Ranges:**
- comparators: `>=`, `<=`, `>`, `<`, `=`;
- `^1.2` means 1.2 up to, not including, 2.0; `~1.2` means 1.2 up to 1.3;
- `1.x` and `*` are wildcards;
- comparators separated by spaces or commas must all hold;
- `a || b` means either.

## Dependencies

```toml
[[dependencies]]
id = "some_library"
version = "^1.2"      # optional
required = true       # the default; false: used when it is there
order = "after"       # load after it (the default), "before" it, or "none"
```

- A required dependency that is missing, switched off or at a version outside the range turns the mod off, and the message names it.
- Mods load dependencies first, then in the player's order (the launcher's Mods page, the game's menu, or `mods/modtopia.toml`).
- A mod with `enabled = false` that the player has never switched on is off, and mod lists say "off until you switch it on".
- Before/after loops are an error.

## Conflicts

```toml
conflicts = ["date_time"]   # mod ids this mod cannot be on together with
```

- A dependency says "I need X on"; a conflict says "I need X off". It is a property of the pair: when **either** mod names the other, the
  two cannot be on together, so a pair stays apart even when only one author knew about the other.
- `conflicts` is not a `scope` question: two `scope = "host"` clock mods still conflict.
- Mod lists (the launcher's Mods page, the game's menu) keep the other mod visible but unable to be switched on, with the reason
  ("incompatible with Date and Time, which is on") and a way to switch that one off and this one on.
- Both on anyway (`mods/modtopia.toml` edited by hand): the one earlier in the player's order runs and the other is off for that run.
- The loader's hook check stays as a backstop for mods that declare nothing: two mods that `replace` the same point still cannot both run.
- A mod cannot conflict with itself, nor with a required dependency.

## Code

| Field | | |
|---|---|---|
| `entry` | | the exported entry point (default `mod_init`) |

The library is `bin/<platform>/mod.dll`, `mod.so` or `mod.dylib`. A package with `bin/` but no library for the player's platform is off there.

## Files

| Field | | |
|---|---|---|
| `data` | | the package folder laid over the game's files (default `assets`) |

The data folder's layout is the game's RomFS. A file at the same path as a game file replaces it; others are added.

**Only your own original work goes in it:** pictures, movies, sounds and text you made. Never a game file, changed or not: see
[legal-line.md](legal-line.md). Changes to the game's own files ship as patches against the player's dump: `patches/<path in the game>.mtpatch`,
made with `modtopia diff` ([patches.md](patches.md)).

## Folders without mod.toml (LayeredFS)

A mod folder or zip with no `mod.toml` is laid over the game as it is: a `romfs/` folder, a named folder with one inside, or game files at its
top. For Link Play it counts as **gameplay**, unless every file in it is a visual-only kind (textures, movies, fonts, sound, UI layouts). Mod
lists show the kind and "(guessed)". The player can decide in `mods/modtopia.toml`:

```toml
[affects]
"fs-my-translation" = "visual"
```

The command line does the same: `modtopia affects <mods> fs-my-translation client` (or `all`, `host`, `gameplay`, `visual`, or `auto` for the loader's guess). `local` is for a mod's own `mod.toml`.

## Settings

```toml
[[settings]]
key = "speed"           # letters, digits, _ - .
type = "number"         # bool, number (or int, float), choice, text, key, action
min = 0.5
max = 3.0
step = 0.1              # optional
default = 1.5
label = "Run speed"
description = "How fast you run."   # optional, shown as a hint
restart = false         # true: a change takes effect at the next start
hidden = false          # true: an advanced setting that menus leave out
```

- `int` and `float` are other names for `number`: the same kind of setting, with a range. A number needs `min` and `max`; `step` is optional, and
  only `int` has a default for it (1).
- `choice` needs `choices = ["a", "b"]` and a `default` that is one of them.
- The player's values live in `config/<id>.toml`, written by the game's Settings > Mods (F1 on Pokopia Native) and the launchers.
- A value outside the range is clamped; a wrong type falls back to the default with a warning.
- A `hidden` setting is kept in `config/<id>.toml`, read, clamped and defaulted like any other; menus and launchers don't list it. A player
  can still edit the file.
- `action` (API 0.10) is a button: a `key` and a `label`, no value and no `default`. The menu shows it, and pressing it calls the mod's
  `on_config_changed` with its key. Nothing is written to `config/<id>.toml`.
- A mod can change its own settings while the game runs (API 0.10): `config_set` for a value, `config_set_choices` to give a `choice`
  setting a list only the running game knows, such as the items in the bag. Declare such a setting with one placeholder choice
  (`choices = ["(none)"]`); the list from the mod lasts until the game ends.

## The player's switches

`mods/modtopia.toml` holds the player's order and switches:

```toml
order = ["base", "my_mod"]
disabled = ["old_mod"]          # switched off
```

- A mod is on unless it is in `disabled`, or it says `enabled = false` and is not in `order`.
- `enabled = false` counts only the first time: a mod the player already has is in `order` (the core adds new mods that load and
  saves the file), so an update that adds `enabled = false` does not switch it off.

## Hook points

Per game version, a list of points. The code asks for each by its `name`, so one library serves every version the manifest covers:

```toml
[[hooks."3.0.0"]]
name = "fov"                       # what the code calls it
target = "Camera::BuildProjection" # a mapped name (mappings/<version>.toml) ...
kind = "observe"                   # observe, take_over (or redirect), replace

[[hooks."2.0.1"]]
name = "fov"
target = "Camera::BuildProjection"
offset = 0x34
word = 0x1e210800
kind = "observe"

[[hooks."1.0.5"]]
name = "fov"
target = "main+0x1e22608"          # or a module and an offset
word = 0x1e210800
kind = "take_over"
```

**Rules:**
- A `module+offset` target, or any `offset`, needs `word`.
- A mapped function's entry takes its word from the mappings.
- `replace` is at a function's entry (no offset).
- Only one mod may replace a function; a second is turned off naming the first.
- Mods sharing an address must expect the same word.
- A mod with hook points but none for the game version being played is turned off with a message.

**Rebuilds:** the points are built into the game, so changing them (a new mod, a new version of one, switching one on or off) means the game is
recompiled. The launcher does that by itself before the next start, and only the parts the points touch are redone. Changing only a mod's code
needs no rebuild.
