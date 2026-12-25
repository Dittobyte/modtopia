---
title: Mappings
nav_order: 7
has_children: true
---

# Mappings

`mappings/<game version>.toml` gives community names to the game's functions, globals and fields, the way Forge's mappings name Minecraft's.
Mods use the names in `mod.toml` and with `host->resolve`; the loader resolves them for the game version being played. A name a version's file
doesn't have turns the mod off with a message naming it, instead of letting it patch the wrong code.

The [topic index](mappings-reference.html) leads to separate reference pages for each system. Each page keeps its functions, globals
and fields together, with game versions and confidence. Start with [camera](mappings/camera.html), [players](mappings/players.html),
[items](mappings/items.html), [crafting](mappings/crafting.html) or [Link Play](mappings/link-play.html), or browse the full index.
[Using mappings](mappings-usage.html) walks through named hooks, reading a player's position, internal hook sites and confidence tags.

The mappings cover game versions 3.0.0, 2.0.1 and 1.0.5. The 3.0.0 catalog is sourced from Recompia's mappings for main build
`24b7f2793553d9d274609fdd0db4b90f`; its version-specific build ID is checked before any mapping is used. See the
[evidence notes](https://github.com/Dittobyte/modtopia/blob/main/mappings/NOTES.md) and each mapping file's provenance comments.

Functions have entry addresses and instruction words. Globals name addresses holding pointers, tables or other data. Fields describe
offsets and sizes within an object; they are not names that `host->resolve` can look up. Internal hook sites and facts the format cannot
hold stay in the evidence notes. Confidence tags describe the evidence for a role: verified, likely or guess.

## Format

```toml
game = "3.0.0"
build_id = "24b7f2793553d9d274609fdd0db4b90f"   # main's build ID (a prefix is enough): a file for another build is not used
# aliases = ["2.0.1a"]                         # optional (2.0.1.toml): other names a mod's `game` list and hook sets may use

[core]                                           # what the loader itself reads (AreaEntered, SaveLoaded)
area = { global = "GameMgr", field = "GameMgr.stage" }
online = { global = "GameMgr", field = "GameMgr.online", bit = 0 }   # LinkPlayStarted, LinkPlayEnded: this bit of the field

[functions]                                      # name = { at = "module+offset", word = the instruction at the entry }
"Camera::BuildProjection" = { at = "main+0x20583b4", word = 0xd503237f }

[globals]                                        # name = "module+offset" of a pointer or a table
GameMgr = "main+0x36e3c50"

[fields]                                         # "Type.field" = { offset, size }
"GameMgr.stage" = { offset = 0x30, size = 1 }

[areas]                                          # AreaEntered's names
"12" = "Palette Town"
```

## Adding a name

A pull request with:
- **The name:** `Type::Function` for functions, `Type.field` for fields, in the game's own terms where they are known (menu text, file names),
  descriptive otherwise.
- **For each game version you add it to:** the address and the entry's instruction word, from your own dump.
- **Evidence** in `mappings/NOTES.md`: how you know what it is (what calls it, what it reads, what changes in the game when you hook it). One
  or two lines is enough.
- **Both game versions** where you can. A name in one version only is fine; say so.
- **The Pages reference:** run `python scripts/mappings_reference.py` after changing mappings or evidence, and commit the index and topic pages.
  `python scripts/mappings_reference.py --check` detects stale or obsolete generated pages. Update [the usage examples](mappings-usage.html) when an API or
  mapping correction changes how a mod should use a name.

Names are never removed once published: a wrong one is marked deprecated, with what replaces it, so mods using it keep working until they move.
