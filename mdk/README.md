# My First Mod (a Modtopia mod template)

This is the Modtopia template (the MDK): a mod that builds for Windows, Linux, macOS and Android and packs into a `.pkmod` that players drop into their
game's `mods` folder.

## Make it yours

1. Copy this folder (or use it as a GitHub template) and rename the mod in `mod.toml`: `id`, `name`, `authors`, `description`.
2. Write your mod in `src/mod.c`.
   - The examples in the Modtopia repository show events, settings, hooks of each kind, and data files.
   - The API is `modtopia.h`, and its comments are the reference.
3. To add or replace game files, make an `assets/` folder and put files you made yourself in it, at the paths the game has them.
   - **Only your own original work.** Never a game file, changed or not, never its code or DLC (docs/legal-line.md).
   - To change one of the game's own files, make a patch from your own dump instead: `modtopia diff <original> <changed>
     patches/<path in the game>.mtpatch` (docs/patches.md in the Modtopia repository).

## Build

```
cmake --preset windows-x64        (or linux-x64, macos-arm64, android-arm64)
cmake --build --preset windows-x64
cmake --build build/windows-x64 --target package_mod
```

You get `build/windows-x64/my_first_mod-0.1.0.pkmod`.

`android-arm64` builds on Windows, Linux or macOS with the Android NDK (r27 or newer): set `ANDROID_NDK_HOME` to its folder first. A package
without `bin/android-arm64/mod.so` is off on phones. The C code and the hook points are the same on every platform.

To ship several platforms in one package: `python tools/pack.py build/windows-x64/stage build/android-arm64/stage --out dist`.

The template carries the SDK (`sdk/include/modtopia/modtopia.h`), so it builds offline. To use a newer SDK, copy that file from a newer Modtopia,
build against a checkout with `-DMODTOPIA_SDK_DIR=<path>`, or fetch it from GitHub with `-DMODTOPIA_FETCH=ON`.

To try it without packing, copy `build/<preset>/stage` into the game's `mods` folder as a folder (say `mods/my_first_mod`). It loads from there.

## Release

On GitHub, Actions (`.github/workflows/build.yml`) builds all four platforms and packs one `.pkmod`. On GitLab, `.gitlab-ci.yml` builds Linux
only and packs a `.pkmod` with that library (its comments say what Windows and macOS would need). Delete the file you don't use. Either way:
- Attach it to a release, with the sha256 that `tools/pack.py` prints.
- Players see the same checksum in the game's mod list.

## Hook points

Hooks are declared in `mod.toml`, per game version, and your code asks for them by name (`host->hook(mod, "my_point", fn, user)`):
- The game build must have a mod's hook points built in. The launcher rebuilds the game by itself when the set of points changes.
- Changing only your code needs no rebuild: replace the `.pkmod` and start the game again.
