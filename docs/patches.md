---
title: Patches
parent: Guides
nav_order: 6
---

# Patches: changing the game's own files

A mod may change one of the game's files only as a **patch**: the difference between the player's own file and the changed one. The patch holds
your change and nothing else; everything that stays the same is taken from the player's copy when the game starts. This is the legal line
(SPEC §10, [legal-line.md](legal-line.md)): a mod never carries the game's files.

Files you made from scratch go in `assets/` instead.

## Make one

1. Copy the game file you want to change out of **your own** dump, and change the copy with your tools.
2. Make the patch:

   ```
   modtopia diff <the original> <your changed copy> patches/<its path in the game>.mtpatch
   ```

   The path is the file's path inside the game's RomFS, the same as for `assets/`, with `.mtpatch` added:
   `patches/movie_asset/ounce/MV02.webm.mtpatch` changes `movie_asset/ounce/MV02.webm`.
3. Check it does what you meant: `modtopia patch <the original> patches/....mtpatch <out>` applies it as a game would.
4. `modtopia check <your mod folder>` lists the patches and checks that each is well formed.

A patch fits one version of the file. Make one per game version you support. A patch for another version is left out, with a note.

## What happens in the game

When the game mounts its files, before it reads any of them, the loader applies each patch to the player's file:
- it checks that the file is the one the patch was made for (size and sha256);
- it writes the patched file into `mods/.modtopia/patched/`, once (at the next start it is used as it is), and lays it over the game's file. Your
  mod's own `assets/` win over its patched files on the same path, and a mod later in the load order wins over an earlier one;
- it checks the result (size and sha256).

The first start after a new patch takes longer for a big file: the loader reads the file twice and writes a full copy. Pokopia's archives are up to
2.4 GB.

**Refused:** a patch whose new bytes include more than 16 KiB of the very file it patches. That is the game's own data, and the loader turns the
whole mod off, now and at every later start. `modtopia diff` never makes such a patch: whatever it finds in the original, it copies.

## Kind

A mod with patches counts for Link Play as its `affects` says, like any mod: `"gameplay"` unless you say `"visual"` (SPEC §12).

## The format (MTPATCH1)

Little-endian:

| Bytes | What |
|---|---|
| 8 | `MTPATCH1` |
| 8, 8 | the original's size, the result's size |
| 32, 32 | the original's sha256, the result's sha256 |
| 4 | the matching block its maker used |
| 4 | reserved, 0 |

Then operations, each a byte and LEB128 numbers: `1` COPY offset length (bytes of the original), `2` ADD length bytes (new bytes), `3` FILL
length byte (one byte repeated), `0` END. `core/src/mt_patch.c` reads and writes it.
