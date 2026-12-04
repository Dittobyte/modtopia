---
title: Mappings
nav_order: 7
has_children: true
---

# Mappings

`mappings/<game version>.toml` gives community names to the game's functions, globals and fields, the way Forge's mappings name Minecraft's.
Mods use the names in `mod.toml` and with `host->resolve`; the loader resolves them for the game version being played. A name a version's file
doesn't have turns the mod off with a message naming it, instead of letting it patch the wrong code.

The [reference](mappings-reference.html) lists every name that exists, with how to hook it.

## Format

```toml
game = "2.0.1"
build_id = "76a489f3bd3642fa5e18bd83d32c98ba"   # main's build ID (a prefix is enough): a file for another build is not used

[core]                                           # what the loader itself reads (AreaEntered, SaveLoaded)
area = { global = "GameMgr", field = "GameMgr.stage" }
online = { global = "GameMgr", field = "GameMgr.online", bit = 0 }   # LinkPlayStarted, LinkPlayEnded: this bit of the field

[functions]                                      # name = { at = "module+offset", word = the instruction at the entry }
"Camera::BuildProjection" = { at = "main+0x1f12114", word = 0xd503237f }

[globals]                                        # name = "module+offset" of a pointer or a table
GameMgr = "main+0x3561710"

[fields]                                         # "Type.field" = { offset, size }
"GameMgr.stage" = { offset = 0x18, size = 1 }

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

Names are never removed once published: a wrong one is marked deprecated, with what replaces it, so mods using it keep working until they move.
