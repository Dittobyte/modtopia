# The mods Modtopia ships with

The installer puts every `.pkmod` here into a game's `mods/` folder when it installs Modtopia. A mod with the same id that is already there is
kept; only an older `.pkmod` of the same mod is replaced, and the player's settings for it carry over (they are kept by its id).

| Package | What | sha256 |
|---|---|---|
| `field_of_view-1.1.0.pkmod` | [Field of View](../examples/field-of-view/): a wider (or narrower) view in the world, set in the game's mod settings | `30bdf22884fd764eb6cd153a4bcf94557a3cc94626fdce27970ce2006815305e` |
| `community_achievements-0.4.5.pkmod` | [Community Achievements](../catalog/community-achievements/): achievements from the save's own counters (game 2.0.1 and mapped counters on 3.0.0), shared under a random number to show how many players have each; its settings turn sharing off | `8fe6848c4b834d8effb2de242d4c339d4dbbb33a1368f6025f0e6b11e805714f` |

## How a package here is made

From `examples/<mod>` or `catalog/<mod>` at the commit that changed it, built on each platform, then packed into one file:

1. Windows: `scripts\build.cmd` → `build\Release\mods\<mod>\` for an example, `build\Release\catalog-mods\<mod>\` for a catalog mod (its
   `mod.toml`, `bin\windows-x64\mod.dll` and any `images\`).
2. Linux: `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build` → `build/mods/<mod>/` or
   `build/catalog-mods/<mod>/` (`bin/linux-x64/mod.so`).
3. `python mdk/tools/pack.py <windows folder> <linux folder> --out bundled` merges them, checks the manifest and prints the sha256.
4. `modtopia check bundled/<id>-<version>.pkmod` must say `valid`.

macOS code joins the package when Modtopia has a macOS host.
