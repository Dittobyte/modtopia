# Modtopia: a Forge-style mod loader for Pokopia (spec draft 3)

*Draft 3 records what the first implementation (Modtopia 0.1, SDK 0.1) settled. Where it differs from draft 2, a line marked **v0:** says what
was decided. [docs/HOST.md](docs/HOST.md) is the host side in detail, [docs/mod-toml.md](docs/mod-toml.md) the manifest field by field.*

## 1. Goal

Modtopia is one mod loader, the way Forge is for Minecraft. Players drop mod files into a `mods` folder and they work. Modders build mods from a
ready-made template and publish them. It is a community tool: open, documented, and stable enough to build on.

**Plug and play with either game build.** The same mod package loads on **Pokopia Native** and on **Recompia**. The loader is a spec plus a
small SDK; each project implements the host side in its own code. A mod written once runs on both, on every platform each one supports.

**Not in scope:** online services, a mod store at launch, and anything that unlocks paid content.

## 2. Why one mod can run on both

Pokopia Native and Recompia recompile the **same game code**. A function in the game has the same *guest address* (for example
`main+0x10fc06c` in game version 2.0.1) in both, even though each turns it into different native code. The game's memory layout (where its
objects and tables live) is the same too.

So mods never talk about either host's internals. They talk about **the game**:
- **Game functions,** by name through a shared mappings file (§5), which resolves to guest addresses per game version. Each host maps a
  guest address to its own native function.
- **Game memory,** by guest pointers, through the SDK's read and write helpers.
- **Game files,** by their path in the game's file system (RomFS).

The host only has to provide those three things, plus the loader's own services (events, config, UI). Then any mod runs on it.

## 3. Forge, piece by piece

| Forge | The loader | Notes |
|---|---|---|
| Mod jar in `mods/` | **Mod package** (`.pkmod`, a zip) in `mods/` | One file per mod; drop in, drop out |
| `mods.toml` | **`mod.toml`** manifest | Same idea and similar fields (§4) |
| Dependencies and ordering (`BEFORE`/`AFTER`, version ranges) | The same, in `mod.toml` | Resolved before anything loads; clear errors |
| FML lifecycle (construct, common setup, client setup, load complete) | **Lifecycle phases** (§6) | discover, resolve, load, init, game ready, per frame |
| Event bus (`@SubscribeEvent`, priorities, cancellable events) | **Event bus** (§7) | Events built on the loader's own core hooks |
| Mixins and coremods (inject at HEAD/RETURN, redirect, overwrite) | **Hooks** on game functions (§8) | Before, after, replace and redirect a call, by mapped name |
| Mappings (MCP / official names) | **Pokopia mappings** (§5) | Community-named functions and structures, per game version |
| Registries (items, blocks, …) | **Data registries** (§9) | Structured edits to the game's data tables, merged across mods |
| Resource packs | **Asset overlay** (§10) | Add or replace game files, as patches against your own dump |
| Config (ForgeConfigSpec) and the config screen | **Config** (§11) | A TOML file per mod, edited in the F1 menu |
| Mod list screen | **Mods page** in the builder and **Mods tab** in F1 | Enable, disable, order, errors |
| Network channels and version checks | **Link Play check** (§12) | Players with different gameplay mods can't join by mistake |
| MDK (Mod Development Kit) | **Mod template repo** (§13) | Clone, build, get a `.pkmod` |
| Access transformers | Not needed | Mods reach game memory through the SDK helpers |

**Where it can't be exactly Forge:** Forge rewrites Java bytecode as classes load. Here the game is native code that's already recompiled, so
Mixins become **hooks on functions**, and "adding a block class" becomes **editing the game's data tables**. The experience for modders and
players (folder, manifest, events, config, mod list, template) is meant to feel the same.

## 4. The mod package and `mod.toml`

A `.pkmod` is a zip:

```
mod.toml            the manifest
bin/                native code, one per platform (optional)
  windows-x64/mod.dll
  linux-x64/mod.so
  macos-arm64/mod.dylib
  source/           the source, for platforms that bake code in at build time (§14)
assets/             files added to the game: original work only (§10)
patches/            patches against the player's own game files (§10)
data/               data registry edits (§9)
config.toml         the default config and its schema (§11)
icon.png, README.md, LICENSE
```

**v0:**
- the zip is stored or deflated, without zip64 (packages up to 4 GB). A `mod.toml` at the top of the zip, or inside one folder at its top, both work.
- A host unpacks each package once per checksum into `mods/.modtopia/<id>-<version>-<first 12 hex of its sha256>/` and loads it from there.
- `config.toml` in a package is not used in v0: the settings and their defaults are in `mod.toml` (below).
- `patches/` holds one `<RomFS path>.mtpatch` per changed game file (§10, [docs/patches.md](docs/patches.md)). `data/` is for a later milestone (§9).
- The folder laid over the game's files is `assets/` unless `mod.toml` names another with `data = "..."`.

`mod.toml` fields:
- **Identity:** `id` (lowercase, unique), `name`, `version` (semver), `authors`, `description`, `license`, `homepage`, `icon`.
- **Fit:** `loader` (version range of the loader API), `game` (game versions supported, e.g. `["2.0.1", "1.0.5"]`), `platforms` (if not all).
- **Kind & scope:** `scope = "all"`, `"host"` or `"client"` says who must install the mod in Link Play (§12); `tags` / `affects` says what the mod changes from the shared `hub/tags.json` taxonomy (unknown tags warn rather than rejecting). Legacy `affects = "gameplay"`, `"visual"`, or `"local"` remain valid aliases (`"gameplay"` → `scope = "all"`, `"visual"` → `scope = "client"`, `"local"` → `scope = "client"` + tag `"gameplay"`).
  **v0:** when `scope` is omitted and no client-only tag says otherwise, it defaults to `"all"`, the safe side for Link Play.
- **Switch:** `enabled = false` makes a mod off until the player switches it on (default `true`). The player's choice, on or off, wins and is
  kept in `mods/modtopia.toml` (`disabled = [...]`). It counts only for a mod the player does not have yet (not in `order`).
- **Dependencies:** `[[dependencies]]` with `id`, `version` range, `required` (true or false), and `order` (`before` or `after`).
- **Conflicts:** `conflicts = ["id", ...]`, the mods it cannot be on together with. A pair conflicts when either mod names the other. Hosts
  enforce it at the switch: with one of the pair on, the other stays listed but cannot be switched on, with the reason and a "switch that
  one off and this one on" choice. Both on anyway: the earlier in the player's order runs. The hook-point check (§8) stays as the backstop.
- **Entry:** for code mods, the native entry point's name (default `mod_init`).
- **Settings:** each option's key, type (bool, number with range, choice, text, key), default and label, so every launcher can draw the mod's
  switches without running it (§11). `hidden = true` marks an advanced option that menus leave out.
- **Hook points, per game version** (`[[hooks."2.0.1"]]`, `[[hooks."1.0.5"]]`): each has a `name`, its target and its kind (§8):
  - **v0:** the code registers its handler by the point's `name`, so one library serves every game version its manifest covers;
  - the target is a mapped name (with an optional `offset` into the function), or a module (`main` or `sdk`) plus an offset;
  - with an offset, also the **expected instruction word** at that address, so a host refuses a mismatch instead of patching the wrong code;
  - a mod with no hook set for the game version being played is turned off with a message.

**Why hooks are declared in the manifest, not only registered in code:** both Pokopia Native and Recompia compile the game ahead of time, and a
build-time host has to compile its call-outs into the game before any mod code runs. The builder reads every enabled mod's hook points, checks
them, and builds them in. **Changing the set of hook points means rebuilding the game; changing only a mod's code doesn't.**

## 5. Pokopia mappings

A shared, community-maintained file per game version, the same idea as Forge's mappings:
- **Functions:** name, guest address, and a short signature (the first instruction words), so a host can refuse a wrong match after a game update.
- **Structures and fields:** name, size, and field offsets, e.g. the player, an item stack, a Pokémon in town.
- **Globals:** named guest addresses of important tables and singletons.

Mods use names only (`hook("Player::UpdateMovement", …)`). The loader resolves each name for the game version being played. A mod whose
names don't resolve for that version is turned off with a message saying which names failed, instead of crashing. The mappings live in their
own repo, with contribution rules (names, evidence, both game versions), versioned separately from the loader.

## 6. Lifecycle

1. **Discover:** read every `mods/*.pkmod` and its manifest.
2. **Resolve:** check versions, dependencies and order; check mappings for this game version; report problems; build the load order.
3. **Apply build-time parts:** data registries, asset overlay and patches, and on iPhone and Android the baked-in code (§14). The builder does
   this when it builds or updates the game, and again whenever the mod list changes.
4. **Load:** load each code mod's native library in load order and call its entry point with the host interface.
5. **Init:** mods register hooks, event handlers, config and registry callbacks. The game hasn't started yet.
6. **Game ready:** the game has booted; mods can touch game memory.
7. **Running:** events fire (§7), and hooks run as game functions are called.

A mod that fails at any step is turned off with its error shown on the Mods page and in the log. The rest keep loading.

## 7. Event bus

Like Forge's: mods subscribe handlers with a priority (`highest` … `lowest`), and some events can be cancelled. The loader's **core hooks**,
which it installs itself (like Forge's own patches), produce the first set of events:

- `FrameStart` / `FrameEnd`
- `SaveLoaded` / `SaveWritten`
- `AreaEntered` (which town or area)
- `MenuOpened` (cancellable)
- `ItemAdded` / `ItemRemoved` (cancellable)
- `DialogueShown`
- `LinkPlaySessionStarted` / `Ended`

**v0** has `FrameStart`, `SaveLoaded`, `SaveWritten` and `AreaEntered`:
- `FrameStart`: at each frame the game presents, on the game's thread.
- `SaveLoaded`: the first time in a run that the game's area is known (the game has loaded the save and the world is up).
- `AreaEntered`: the area changes. The area is read through the mappings' `[core]` entry, so a host needs no code of its own for it.
- `SaveWritten`: after each save the game commits.

API 0.9 adds `PointerClick` (cancellable): a pointer button over the game's picture (section 23). API 0.11 adds `LinkPlayStarted` and
`LinkPlayEnded` (section 25).

Mods can post their own events, so other mods can build on them. The event list grows with the mappings; each new event is added to the core
by the loader's maintainers, so every host gets it. **v0:** a mod's own events are named `"<its id>:<name>"`.

## 8. Hooks (the Mixin layer)

On any mapped game function, or any instruction address checked by its instruction word, declared in `mod.toml` (§4):
- **Observe** (Mixin `HEAD` / `RETURN`, read-only): see the arguments or the result; the game carries on unchanged.
- **Take over** (Mixin `@Inject` at a point, cancellable): at the entry, or at any instruction inside a function. The handler may change
  registers and memory, then either continue, or say **handled**, and the function returns at once with the values it set.
- **Replace** (Mixin `@Overwrite`): the whole function is the mod's. Only one mod may replace a function; a second is a load error naming both.
- **Redirect a call** (Mixin `@Redirect`): inside function A, one call to B goes to the mod instead. It's a take-over at that call instruction.

Hooks get a context:
- **Registers** (x0–x30, sp, pc, flags, vector registers) through accessor functions. There's no fixed struct, because the two hosts lay
  their register files out differently.
- **Memory** by guest address through read, write and translate helpers. Never raw pointers: a guest address doesn't mean the same native
  address on both hosts.
- A way to **call a guest function**, including the original.

When several mods share a point, they run in load order (dependencies first, then the player's order). The first one to say "handled" wins,
and the host logs who took it.

**v0:**
- An observe handler's register writes are refused.
- The hook plan, which every enabled mod's points make for a game version, has one entry per address. That entry has the strongest kind declared
  there (replace > take over > observe), and the instruction word every mod there must agree on.
- The plan's SHA-256 says when the game has to be rebuilt.
- A redirect is a take-over at the call instruction.

**What each host must provide:** a stop at each declared point that calls the mod's handlers, verified against the expected instruction word.
Recompia already bakes a fixed list of such points into its build. Pokopia Native's own fixes stop at function entries and returns today. A
host may compile the stops in at build time, or patch them in at runtime; the spec fixes only the behaviour. Either way, the declared points are
read before the build (§4).

## 9. Data registries

The game keeps its content in data tables in its files: items, recipes, Pokémon habitats, shop lists, texts. Mods don't ship whole tables;
they ship **edits**:
- add a row, change fields of a row, or remove a row, by a stable key (an item ID, say);
- texts by message ID and language.

The loader decodes each supported table format, applies every mod's edits in load order, reports conflicts (two mods setting the same field to
different values; the later mod wins, with a warning), and writes the result into the build. The set of supported table formats grows over
time, like the mappings.

## 10. Assets and patches: the legal line

Pokopia Native's rule is that nothing of the game is ever shared. For mods:
- **`assets/` holds original work only:** new textures, models, sounds or text written by the mod's author.
- **Changes to the game's own files ship as patches** in `patches/`, in the MTPATCH1 format ([docs/patches.md](docs/patches.md)): the loader
  applies them to the *player's own* game files once the game mounts them, before it reads them. A patch file contains no game content by itself.
  - It names the original by size and sha256 and checks the result the same way, so a patch for another game version is left out.
  - **Refused:** a patch whose added bytes include more than 16 KiB of the very file it patches. The whole mod is turned off, then and at
    every later start (the refusal is remembered in `.modtopia/patched/refused.txt`).
  - Patched files are kept in `.modtopia/patched/<id>-<key>/`, once per patch and game build, and laid over the game right after the mod's own
    data folder (its own files win).
- **Never:** the game's files, its code, its DLC, or anything that unlocks content the player hasn't bought. Mods that do are refused by the
  loader where it can tell (DLC flags, ownership checks) and are not welcome in any index.

**Existing data mods (the "LayeredFS" kind).** Players already have text and texture mods made for emulators: a folder shaped like the game's
data folder, sometimes inside a named mod folder. The loader accepts them as plain data mods, so they keep working:
- it lays them over the game (same path: the mod wins; mod-only files are added);
- it accepts the named-folder layout and finds the data folder inside;
- it warns when no file in the mod matches a game file, which usually means the folder level is wrong.

These are what players already have. Packages made with the template and listed anywhere official follow the patch rule above.

**v0: Link Play and LayeredFS data.** A folder or zip without `mod.toml` can change data tables as easily as pictures, so the loader counts it as
gameplay. It counts as visual only when every file in it is a visual-only kind: textures, movies, fonts, sound, UI layouts. The player can
say otherwise in `mods/modtopia.toml` (`[affects]`), and mod lists show which kind the loader picked and whether it guessed. A data mod that
touches the game's shader files needs the builder's **Refresh the graphics**, because the shaders are translated at build time; the loader says
so.

## 11. Config

Each mod declares its options (bool, number with range, choice, text, key) with defaults in `config.toml`. The player's values live in
`config/<id>.toml` beside the build. **v0:** the options are declared in `mod.toml` (`[[settings]]`). The **Mods** tab in F1 (and the builder's Mods page) lists mods and edits their options. Options marked
`restart` take effect at the next start. Options marked `hidden` are not listed in menus; they are still stored in `config/<id>.toml` and read like any other.

## 12. Link Play

Like Forge's network version check:
- Every mod with `scope = "all"` has its `id@version` added to the session's mods fingerprint. **v0:**
  - sorted, so the players' load orders don't matter;
  - each added with the co-op module's `coop_mods_add`, after the host's own features (Interact everywhere, Story co-op). Pokopia Native already has one, used for Interact
  everywhere. Players with different required mods are refused, with a message naming what differs.
- Mods with `scope = "host"` (host-only, e.g. clock or weather) or `scope = "client"` (client-only / looks / local) never block a session on the guest side.
- Mods can open a **mod channel** over Link Play, to send their own messages between players' games.

## 13. The mod template (MDK)

A template repo:
- `mod.toml`, `src/mod.c` (a hello-world that logs every 600 frames), and a `CMakeLists.txt` that fetches the SDK and the mappings.
- Build presets for Windows x64, Linux x64 and macOS arm64, plus a GitHub Actions workflow that builds all three and makes the `.pkmod`.
- **Examples:**
  - an event handler;
  - a config option;
  - a hook on a mapped function;
  - a data registry edit;
  - an asset made from scratch;
  - a patch against a game file.
- `docs/`: getting started, the API, publishing, and the legal line.

The **SDK** is a C header set with a stable C ABI and a version number, so mods can be written in C, C++, Rust or Zig, and keep working across
loader updates within a major version.

## 14. Platforms

| Platform | Content (assets, patches, data) | Code mods |
|---|---|---|
| Windows | yes | loaded at runtime (`.dll`) |
| Linux, Steam Deck | yes | loaded at runtime (`.so`) |
| Mac | yes | loaded at runtime (`.dylib`, signed ad hoc) |
| iPhone | yes, baked in by the builder | **baked in at build time** from `bin/source/` (iOS doesn't allow loading new code) |
| Android | yes, baked in by the builder | **baked in at build time** |

A host that doesn't run on a platform simply doesn't offer it. Recompia runs on Windows, and from its 0.12.0 natively on Linux and (very
experimental) on macOS with Apple silicon.

## 15. Safety

Code mods are native code with the player's rights, as in Forge; no loader can sandbox that. So:
- The builder and F1 show which mods contain code.
- A new or changed code mod is pointed out before it first runs.
- A host can hold it for that run until the player has allowed it: its code is not loaded, its data and patches are left out with it, and the
  mods that need it do not start. The other mods run as usual, and the player's own switch and the hook plan are not changed.
- Package checksums are shown, so players can match them to the author's release.
- Install only from sources you trust. A reviewed index can come later.

## 16. Licences and the two rooms

- **This spec, the SDK headers, the mappings and the template are MIT** (or Apache-2.0), so both hosts and every mod can use them freely.
- **Each host implements its side in its own codebase:** Pokopia Native's in its MIT runtime, Recompia's in its GPL code.
- Pokopia Native's developers don't read Recompia's code (a standing rule), so the host sides are written independently. Shared work goes
  through the spec, the SDK and tests, never by copying one host's code into the other.

## 17. Milestones

1. **M1, agree the spec (with Recompia's maintainer):**
   - this document;
   - the mappings format and its first names;
   - SDK v0 headers;
   - the patch format;
   - the loader's name.
2. **M2, content mods in Pokopia Native:**
   - the `mods/` folder and the manifest;
   - resolution;
   - assets and patches;
   - the first data registries (texts and items);
   - the Mods page and F1 tab;
   - the Link Play check.

   Windows and Linux first, then the builder's bake for Mac, iPhone and Android.
3. **M3, code mods on Windows and Linux:**
   - hooks and core events;
   - config;
   - the template and examples.
4. **M4, code mods on the Mac;** baked-in code mods for iPhone and Android.
5. **M5, community:**
   - a docs site;
   - mappings contributions;
   - a reviewed mod index;
   - Recompia's host meeting the same tests.

Rough sizes: M2 about 1–2 weeks, M3 about 2–4 weeks, M4 about 1–2 weeks.

## 18. Open questions

- **Name (answered):** Modtopia.
- **Where it lives (answered):** the spec, SDK, core, mappings, template and examples in the Modtopia repository; the host sides stay in each
  project's repository.
- **Recompia's existing mods (answered):** Recompia has no mod package format yet, so there's nothing to convert; this spec would be the first.
  - Its data-mods folder is the LayeredFS kind (§10), and the loader accepts that.
  - Recompia's maintainer's five gameplay mods (running-jump momentum, camera aim, bag Sort, crafting Search, a title-screen Quit) are built into Recompia's
    runtime as switchable features. They use exactly the mechanism §8 describes: hook points by address in `main`, of the three kinds,
    baked in at setup.
  - **They'd make ideal first packages:** Recompia's maintainer could repackage that code under the template's licence. The idea is the same, so the port
    is straightforward.
- **Their hook points today are 2.0.1 only.** Mods packaged for the loader can add 1.0.5 points, and the mappings make that easier.
- **Mappings:** who curates them, and how names are agreed.
- **Game versions:** 3.0.0, 2.0.1 and 1.0.5 have mappings; future updates need their own verified build-specific catalogs.

## 19. What v0 implements

| Part | v0 | Where |
|---|---|---|
| Package, manifest, discovery | `.pkmod` / `.zip`, mod folders, LayeredFS folders and zips | `core/src/mt_loader.c` |
| Resolution | versions, dependencies (required, optional, before/after), the player's order and switches, duplicates, one replace a function | `core/src/mt_loader.c` |
| Hooks | observe, take over, replace; by mapped name or module + offset; the plan and its hash | `core/src/mt_runtime.c`, `mt_loader.c` |
| Events | FrameStart, SaveLoaded, SaveWritten, AreaEntered, mods' own | `core/src/mt_runtime.c` |
| Config | bool, number, choice, text, key; F1 and launchers edit them | `core/src/mt_loader.c` |
| Data overlay | per mod, in load order, LayeredFS layouts | the host applies the core's list |
| Patches | MTPATCH1 against the player's own game files: checked, refused when they carry the game's data, applied once and cached; `modtopia diff` / `patch` | `core/src/mt_patch.c`, `mt_loader.c`; the host reads its game files |
| Link Play | the fingerprint of gameplay mods | the host |
| Safety | checksums shown; new or changed code pointed out (`known-code.toml`) | core, launchers |
| Not yet | data registries, mod channels, MenuOpened / ItemAdded / DialogueShown, Mac, iPhone, Android | later milestones |

**`patches/` (§10) works**, the condition for publishing Modtopia: changes to the game's own files ship as patches applied to the player's dump,
never as whole files. `assets/` stays for its author's original work only, and the docs and the template say so plainly.

## 20. The network (API 0.4)

A mod has no network of its own to ask for. What it may do:

- Its `mod.toml` names the hosts it reaches: `network = ["stats.example.org"]`. Names only. Mod lists (the Mods menu, `modtopia check`,
  `MtModInfo.network` with the flag `MT_MOD_NETWORK`) show them, and the log says them when the mod starts.
- `net_request(mod, "GET" | "POST", url, body, done, user)` sends one request to `https://<a named host>/...`. Anything else is refused
  (`MT_ERR_STATE`): another host, plain `http://` (taken for `localhost` and `127.0.0.1` only, for a mod's own tests), a `user@host` form.
- The body is at most 64 KiB and is sent as `application/json`; an answer over 256 KiB counts as none. At most 4 of a mod's requests
  wait at a time.
- The call returns at once. The host does the request off the game's thread, follows no redirects (they could lead to another host)
  and sends no cookies or sign-in. `done(mod, status, body, n, user)` runs on the game's thread at the start of a later frame;
  status 0 means there was no answer.
- A host without `net_request` in its backend gives `MT_ERR_VERSION`: a mod must work without the network.

This is a promise the loader keeps for mods that use it, not a sandbox: a mod's code is native code (section 15). It gives players a
plain statement of where a mod talks to, and gives honest mods one audited way to do it.

Hosts: Pokopia Native implements it on Windows (WinHTTP) and, from 1.5.0, on Linux (libcurl, opened when a mod first asks; without
it on the system the call fails and the mod does without). Recompia implements it as well: WinHTTP on Windows, the system's libcurl on Linux
and macOS (loaded at the first request).

## 21. Sound (API 0.5)

A mod can add sound to what the player hears. `audio_write(mod, stereo, frames)` takes frames of 16-bit stereo at 48000 Hz and returns
how many it took; the host keeps about a second for each mod and mixes it under the game's own output. `audio_queued` says how much is
still waiting, `audio_clear` drops it. A mod may call the three from a thread of its own, so it can decode a file there. Up to 8 mods
play at once. Nothing is heard while the game has no sound output open, and a host without sound for mods gives `MT_ERR_VERSION`.

A mod cannot hear, change or silence the game's own sound through this.

Hosts: Pokopia Native on Windows and Linux (the same code; a test tone was measured in the output of both).
Recompia fills `audio_write`, `audio_queued` and `audio_clear` too, and mixes the voices under the game's output.

## 22. A message with a picture (API 0.6)

`notify_image(mod, text, seconds, png_path)` is `notify` with a small picture beside the text. The mod gives a PNG file (8 bits a
channel, not interlaced; grey, RGB, RGBA or a palette), usually one of its own under `mod_dir`. The loader reads it, fits it into a
square of 128 pixels (its shape kept), and hands the pixels to the host. Where the host shows no pictures, or the file cannot be read,
the text is shown alone: a mod needs no second path.

Hosts: Pokopia Native on Windows and Linux draws it (the same code; seen on both). Recompia hands the picture to its message overlay. Elsewhere the text is shown.

## 23. Game memory of a mod's own, the pointer, ending the game (API 0.9)

Three things mods that add to the game's own menus need. Recompia's built-in gameplay mods (a Search prompt in the crafting menu, a
Quit prompt on the title screen, a click on the bag's Sort prompt) were the cases to think with.

**Game memory.** `guest_alloc(mod, n)` gives the mod `n` bytes of game memory as a guest address: 16-byte aligned, zeroed, and the
mod's until the game ends. `call_guest` passes registers only, so this is where a mod puts what a game function wants an address for:
a text to show, a structure to fill, a place for a result.
- There is no free. A mod asks once for what it needs and keeps it; it may have 1 MiB in all.
- The answer is 0 when the host has none to give, or while the game's memory is not there yet (at `mod_init` on some hosts: ask again
  at the first `FrameStart`).
- The host decides where it comes from: a region it maps for mods, or the game's own allocator. The core zeroes it and keeps count.

**The pointer.** `PointerClick` is a core event, and it is cancellable. The host posts it (`mt_loader_pointer`) on the game's thread each
time the player presses or lets go of a pointer button over the game's picture: a mouse, or a touch, which counts as the left button.
- Its data is `MtPointerData`: `x` and `y` in the game's own 2D space of 1920 by 1080 whatever the window's size (the space
  `Ui::WorldToScreen` answers in), the `button`, and `down` (1 pressed, 0 let go).
- A handler that returns `MT_CANCEL` takes the click: the mods after it do not see it, and the host keeps it from the game.
- What is under the pointer is the mod's to work out, from the game's own layout in its memory.
- A host without a pointer never posts it. A mod must work without it.

**Ending the game.** `request_quit(mod, ask)` asks the host to end the game as closing its window does. With `ask` 1 the host puts its
own question to the player first; with 0 it ends at once. The game does not save because of the call, and the game ends later, not
inside it. The log names the mod that asked. A host without it gives `MT_ERR_VERSION`.

Hosts: none yet.

## 24. Settings a mod changes, and drawing (API 0.10)

Two more things from Recompia's built-in mods: an Items page that lists what is in the bag and sets a stack's count, and a debug view
that draws where a tool is aimed.

**Settings as a small menu.** The Mods menu every host already has is the one place a mod gets rows of its own, so a mod builds its
controls from settings instead of drawing a menu:
- `type = "action"` in `mod.toml` is a button. It has a label and no value; pressing it calls the mod's `on_config_changed` with its
  key, and nothing is saved.
- `config_set(mod, key, value)` changes one of the mod's own settings, as the player's change would (clamped, saved), without calling
  the mod back.
- `config_set_choices(mod, key, names, n)` gives a `choice` setting a new list while the game runs: up to 256 names, no two the same.
  The setting keeps its value when that name is still in the list and takes the first otherwise. The list lasts until the game ends;
  at the next start the `mod.toml`'s choices are back.
- For hosts: `MtSettingInfo.nchoices` and `.choices` may change while the game runs, so a menu reads them each time it draws. An old
  list stays readable. A menu shows an action as a row to press, and calls `mt_setting_set_number(.., 1)` for it.

**Drawing.** `draw_line`, `draw_rect` (filled) and `draw_text` (one line, the host's own font) put shapes over the game's picture, in
the game's 2D space of 1920 by 1080, with colours as `0xRRGGBBAA`.
- A shape is shown once, with the next picture the game presents: over the game's own 2D, under the host's menus. A mod draws again
  each frame, from `FrameStart` or from a hook, on a game thread.
- A mod has 2048 shapes a frame. The core refuses numbers that are not finite and sizes that are not above 0.
- `Ui::WorldToScreen` (in the mappings) turns a place in the world into this space.
- It is for markers and read-outs, not for menus: there is no input in it, and `PointerClick` (section 23) is the only pointer a mod has.
- A host that does not draw for mods gives `MT_ERR_VERSION`.

Hosts: none yet.

## 25. Mods that work together, the game's thread, questions to the player (API 0.11)

What a set of mods needs once there are more than a few, each from a case in the catalog or in Recompia's built-in mods.

**What mods offer each other.** `provide(mod, name, api)` puts a pointer (a table of functions, a structure) under
`"<the mod's id>:<name>"`; `find(mod, "<id>:<name>")` gives it to another mod, or NULL. The two mods agree on what the pointer is.
- It is for library mods: the three camera mods share one way to find the follow camera, the prompts in the game's key guides are one
  piece of code for every mod that adds a prompt, and a mod that moves the camera to the shoulder can tell an aiming mod by how much.
- Mods start in load order. A mod names the one it uses in `[[dependencies]]` to start after it, with `required = false` when it also
  works alone.
- Events (section 7) stay the way to tell other mods that something happened; this is the way to ask them for something.

**The game's thread.** `defer(mod, fn, user)` runs `fn` once at the start of the next frame, on the game's thread, before `FrameStart`.
Any thread may call it. A settings callback runs on the menu's thread, where a mod may not call the game; with `defer` it hands the
work over. A mod has 256 such calls waiting at most.

**A clock.** `time_ns()` only goes forward, in nanoseconds. It is for the time between two calls: a hold of half a second, a fade.

**The pointer's place.** `pointer_read(mod, &p)` gives where the pointer is in the game's 2D space of 1920 by 1080, its buttons, whether it
is over the game's picture, and the notches its wheel turned since the mod last asked. `PointerClick` (section 23) stays the way to take
a click from the game.

**Questions to the player.** `ask_text(mod, title, initial, max_bytes, done, user)` asks for a line of text, and
`ask_confirm(mod, question, done, user)` asks yes or no, before a mod does what cannot be undone.
- The host shows its own box, which names the mod that asks, and a keyboard on screen where there is no other.
- The call returns at once. `done(mod, ok, text, user)` runs at the start of a later frame, on the game's thread.
- A mod has one question open at a time.
- A host that cannot ask gives `MT_ERR_VERSION`. A mod may then use the game's own keyboard through a guest call, as before.

**Link Play.** `LinkPlayStarted` and `LinkPlayEnded` are core events with no data. The loader reads one bit through the mappings'
`[core] online` entry every 8 frames, as it reads the area, so a host needs no code for them. A game version whose mappings have no
such entry never posts them.

Hosts: none yet for the pointer and the questions. The rest is the core's own and works on every host that has this core.

## 26. Selected save identity and per-account settings (API 0.12)

- `save_identity(mod, &out)` returns `MT_OK` with the selected local `MtSaveIdentity` (`title_id` and opaque 16-byte `account_id`), `MT_ERR_STATE` if no account is selected, or `MT_ERR_VERSION` if unsupported. Failure zeroes `out`.
- Hosts or launchers may select a 32-hex account profile with `mt_loader_set_config_account(L, key)` before `mt_loader_scan` (`mt_loader_new` defaults to `be.save_identity` when available). Profile overrides live sparsely under `config/accounts/<hex32>/<id>.toml` and `.enabled.toml`, inheriting global settings and enabled states unless explicitly overridden.
