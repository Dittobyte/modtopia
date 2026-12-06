---
title: Publishing
parent: Guides
nav_order: 8
---

# Publishing a mod

Before a release:

1. **Version:** bump `version` in `mod.toml`. Players and Link Play tell releases apart by it.
2. **Fit:**
   - `game` lists the versions you tested;
   - `loader` is the range you built against (`">=0.1.0 <1.0.0"` for SDK 0.1);
   - every game version in `game` has its hook points.
3. **scope & tags:**
   - `scope`: `"all"` if every player in Link Play needs it; `"host"` if only the Link Play host needs it (e.g. clock or weather mods); `"client"` if it only changes things for you (looks, camera, UI, local movement).
   - `tags` (and legacy `affects`): one or more category tags from `hub/tags.json` (e.g. `tags = ["time"]` or `tags = ["camera", "hud"]`), plus `affects = "gameplay"` or `"visual"` if you also want older loaders to recognise the Link Play requirement.
4. **Legal:** only your own work in `assets/` ([legal-line.md](legal-line.md)).
5. **Build all platforms:** the template's GitHub workflow builds Windows, Linux and macOS and packs one `.pkmod`.
6. **Check it:** `modtopia check my_mod-1.0.0.pkmod` says what a game would say about it.
7. **Release:**
   - attach the `.pkmod` to a GitHub release, with its sha256 (`tools/pack.py` prints it) in the notes;
   - players see the same checksum in the game's mod list;
   - say which game versions it is for, and whether it changes gameplay.

## The community hub

To list your mod for players to find, make sure its latest GitHub release has the `.pkmod` attached, then open the
[Submit a mod](https://github.com/Dittobyte/modtopia/issues/new?template=submit-mod.yml) form with your repository's address.
It is listed at once, without review, and the hub follows your latest release from then on. See the
[hub page](https://github.com/Dittobyte/modtopia/blob/main/hub/README.md) for the rules and the warnings players see.

## Names

Give the file its id and version, `my_mod-1.0.0.pkmod`. The id inside is what counts: renaming the file changes nothing, and two files with
the same id keep only the newer one.

## Licence

Any licence you like for your mod. The SDK, the template and the mappings are MIT, so nothing of Modtopia restricts yours.
