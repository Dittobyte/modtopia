# Modtopia

**A mod loader for Pokopia, the way Forge is for Minecraft.** Drop mods into your game's `mods` folder and play. Make mods from a template, in C
or anything with a C ABI, and the same mod runs on every game build that hosts Modtopia: Pokopia Native and Recompia.

- **For players:**
  - install Modtopia into your game (below; Recompia has it built in), put `.pkmod` files in `mods/`, start the game;
  - in Pokopia Native, **F1 > Mods** switches mods on and off and changes their settings;
  - in Recompia, the launcher's **Mods** page does that (and browses and installs mods), and the **Mods** tab in the game's own Settings has each
    mod's settings.
- **For modders:**
  - copy [`mdk/`](mdk/), the template;
  - read [docs/getting-started.md](docs/getting-started.md);
  - look at the [examples](examples/).
- **For translators:** the [Fan Translation Kit](translation-kit/) turns your translation of the game's text into a mod.
- **For game builds (hosts):** [docs/HOST.md](docs/HOST.md) says everything a host provides, and the core does the rest.

- **Docs site:** <https://dittobyte.github.io/modtopia/>.
- **Community mods:** the [mod hub](hub/) lists mods from the community (the site's [Mods page](https://dittobyte.github.io/modtopia/mods.html)
  and the Recompia launcher show it). To list yours, see [hub/README.md](hub/README.md).

The design is [SPEC.md](SPEC.md).

## Install it

| Your game | How |
|---|---|
| Pokopia Native (Windows, Linux) | In the builder, **Mods... > Install Modtopia**. Or run `python installer/modtopia_install.py <your build folder>` |
| Recompia (0.11.1 and later) | Nothing to install: Modtopia is part of it. The launcher's **Mods** page sets up the mods, and asks before a mod's code first runs. From 0.23.0 it browses this repository's community hub and rates its mods |

Installing adds two folders to your game: `mods/` for the mods, `config/` for their settings. It changes nothing of the game itself.

Modtopia ships with two mods, which the installer puts in `mods/`:

- **Field of View**: a wider (or narrower) view in the world, set in the game's **Settings > Mods** (Recompia) or **F1 > Mods** (Pokopia Native).
- **Community Achievements**: achievements for what you do in the game (game 2.0.1), with a message when you earn one and a page of them
  all. It shares the list of your achievements under a random number (never your name or your save) to show how many players have each;
  its settings turn sharing off.

## What a mod can do

| Kind | How | Example |
|---|---|---|
| Add or replace game files | `assets/` in the package (your own work only) | [original-movie](examples/original-movie/) |
| React to the game | events: `FrameStart`, `SaveLoaded`, `SaveWritten`, `AreaEntered`, clicks, Link Play starting and ending, and other mods' own | [hello-events](examples/hello-events/) |
| Have settings | `[[settings]]` in `mod.toml`: bool, number, choice, text, key | [hello-events](examples/hello-events/) |
| Change what a game function does | hook points: observe, take over, replace | [field-of-view](examples/field-of-view/), [hook-kinds](examples/hook-kinds/) |

Mods made for emulators (a `romfs/` folder, or a named folder or zip with one inside) load as plain data mods, so the translations and texture packs
players already have keep working. They count as gameplay for Link Play unless every file is a picture, movie, sound or font kind.

**Status:** phase 1. Pokopia Native hosts it on Windows and Linux. Changes to the game's own files ship as patches applied to the player's own
files (`patches/`, [docs/patches.md](docs/patches.md)).

## The legal line

Mods ship their authors' own work, or patches applied to the player's own game files. Never the game's files, its code or its DLC, and never
anything that unlocks content the player hasn't bought. [docs/legal-line.md](docs/legal-line.md) has the details.

## In this repository

| Folder | What |
|---|---|
| `sdk/include/modtopia/` | `modtopia.h` (for mods), `modtopia_host.h` (for hosts): a stable C ABI |
| `core/` | the loader core: C11, no dependencies, Windows / Linux / macOS |
| `tools/` | `modtopia`: list, plan, enable, disable, move, trust, check, pack |
| `mappings/` | community names for game functions and data, per game version |
| `mdk/` | the mod template, with presets and a GitHub Actions build |
| `examples/` | four example mods |
| `bundled/` | the mods Modtopia ships with, as `.pkmod` packages (Field of View, Community Achievements) |
| `installer/` | the Modtopia installer |
| `docs/` | for modders and for hosts (the source of the docs site) |
| `hub/` | the community mod list, and the Actions that resolve it |

Build it: `scripts/build.cmd` on Windows (clang and Ninja), or `cmake -B build -G Ninja && cmake --build build && ctest --test-dir build`.

## Licence

MIT, for everything here: the spec, the SDK, the core, the tools, the template, the examples and the mappings. Mods may use any licence. Each
host implements its side in its own codebase, under its own licence.
