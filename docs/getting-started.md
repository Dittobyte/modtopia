---
title: Getting started
nav_order: 3
---

# Getting started: your first mod

You need CMake 3.20+, Ninja, a C compiler (clang on Windows, gcc or clang on Linux, Xcode's clang on a Mac), Python 3.11+ for packing, and a game
with Modtopia installed to try it in.

## 1. Start from the template

Copy [`mdk/`](https://github.com/Dittobyte/modtopia/tree/main/mdk) to a folder of your own (or make a GitHub repository from it). In `mod.toml`, change:
- `id`: unique, and never changed once published;
- `name`, `authors`, `description`;
- `affects`: `"visual"` if it changes nothing other players would notice, `"local"` if it changes the game only for you (your own movement or menus),
  `"gameplay"` otherwise.

## 2. Build it

```
cmake --preset windows-x64          # linux-x64, macos-arm64
cmake --build --preset windows-x64
```

The template fetches the SDK, which is headers only. `build/windows-x64/stage` is now an unpacked mod:
- `mod.toml`;
- `bin/windows-x64/mod.dll`;
- your `assets/`.

## 3. Try it

Copy the `stage` folder into your game's `mods` folder under your mod's name (`mods/my_first_mod/`) and start the game from its launcher. The log
(the console window, or the game's log file) shows:

```
[modtopia] on    my_first_mod 0.1.0 [code]
[modtopia] my_first_mod 0.1.0 started
[my_first_mod] loaded on Pokopia Native, game 2.0.1
[my_first_mod] hello at frame 600
```

The launcher's Mods page and the game's Settings > Mods list it, with its settings (Recompia; on Pokopia Native, F1 > Mods).

The launcher asks before it runs new or changed code. That's the player's safety net, and it asks you too.

## 4. Do something

- **Events:** `host->subscribe(mod, "AreaEntered", MT_PRIORITY_NORMAL, fn, user)`. [hello-events](https://github.com/Dittobyte/modtopia/tree/main/examples/hello-events) uses them all.
- **Settings:** declare them in `mod.toml`; read them with `host->config_number`, `config_bool`, `config_string`; hear changes with
  `host->on_config_changed`.
- **Game memory:** `host->mem_read(addr, &v, sizeof v)`. Find addresses by name with `host->resolve(mod, "GameMgr")`
  ([hook-kinds](https://github.com/Dittobyte/modtopia/tree/main/examples/hook-kinds)).
- **Hooks:** declare the point in `mod.toml` (see [mod-toml.md](mod-toml.md)), then `host->hook(mod, "my_point", handler, user)`.
  - The handler reads and writes registers with `reg_get` / `reg_set` (and `vreg_*` for floats).
  - It returns `MT_CONTINUE`, or `MT_HANDLED` to return from the game function.
  - [field-of-view](https://github.com/Dittobyte/modtopia/tree/main/examples/field-of-view) changes a float register and carries on;
    [hook-kinds](https://github.com/Dittobyte/modtopia/tree/main/examples/hook-kinds) observes, and
    replaces a function by calling the game's own.
- **Calling the game with a text or a structure:** `host->guest_alloc(mod, n)` gives your mod game memory of its own (API 0.9). Write to it
  with `mem_write`, pass its address to `call_guest`.
- **Clicks:** subscribe to `PointerClick` (API 0.9); return `MT_CANCEL` for a click that is yours, so the game does not get it too.
- **A button, or a list from the running game, in your settings** (API 0.10): a setting of `type = "action"` is a button;
  `host->config_set_choices` fills a `choice` setting while the game runs ([mod-toml.md](mod-toml.md)).
- **Drawing** (API 0.10): `host->draw_line`, `draw_rect` and `draw_text` over the game's picture, again each frame.
- **Working with another mod** (API 0.11): `host->provide(mod, "name", &your_table)` offers something; `host->find(mod, "their_id:name")`
  gets what another mod offers. Name that mod in `[[dependencies]]`.
- **From a settings callback to the game:** the callback runs on the menu's thread. `host->defer(mod, fn, user)` runs `fn` at the next
  frame on the game's thread, where `call_guest` works (API 0.11).
- **Asking the player** (API 0.11): `host->ask_text` for a line of text, `host->ask_confirm` for yes or no; the answer comes in a callback.
- **Link Play:** subscribe to `LinkPlayStarted` and `LinkPlayEnded` (API 0.11).
- **Files:** put your own files in `assets/`, at the path the game has them ([original-movie](https://github.com/Dittobyte/modtopia/tree/main/examples/original-movie)).

Finding a hook point means reading the game's code in your own dump: a disassembler, and the instruction word at the address. Prefer mapped
names (`mappings/<version>.toml`): they keep your manifest readable and are checked by the community. Adding a name you found:
[mappings.md](mappings.md).

## 5. Publish

`cmake --build build/windows-x64 --target package_mod` packs `my_first_mod-0.1.0.pkmod` and prints its sha256. The template's GitHub workflow
builds Windows, Linux and macOS and packs one `.pkmod` for all three. [publishing.md](publishing.md) has the checklist.

## Good to know

- **Threads:** hooks run on the game's threads, sometimes several at once. Keep handlers short and use atomics for counters.
- **Hook points and rebuilds:** adding or changing hook points makes the player's launcher update the game before its next start (a minute or
  two). Changing only your code doesn't.
- **Several game versions:** give each version its own `[[hooks."<version>"]]` set with the same point names. The code stays the same.
- **No raw pointers into the game:** a guest address isn't the same native address on every host. Always go through `mem_read` / `mem_write`.
