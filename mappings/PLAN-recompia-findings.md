# Plan: publish the Recompia reverse-engineering findings as mappings (paused)

Draft for later. Nothing here is built yet. Parked on 2026-12-04 to save effort; pick it up when there is time.

## Goal

Move most, or if possible all, of the facts from Recompia's private reverse-engineering notes into `mappings/2.0.1.toml` (functions,
globals, fields) and `mappings/NOTES.md` (evidence, confidence, and facts the format can't hold: id tables, enums, behaviours, save notes).
Only facts about the game are published: addresses, offsets, layouts, what things do.

## Never published

Decompiled code, the game's text and strings, raw traces, logs and save dumps, screenshots, anything to do with encryption, personal or
device names, IPs, paths, server details, and the Recompia runtime's own internals. Identifiers stay neutral (`Creature`, not franchise
words or species names).

## State when parked

A first extraction pass exists on the maintainer's PC only (not in this repository, and not reviewed): about 2,000 functions, 230 globals,
430 fields, 310 hook sites and 450 note sections, with confidence tags, 23 conflicts between notes and 20 entries flagged for leftover
decompiler words. Before any of it lands it needs:

- the 20 flagged entries rewritten, and the 23 conflicts settled from the notes (newest verified finding wins);
- each function's entry `word` read from the game's code image, checked against an existing entry first;
- a leak check of the whole diff (names, hosts, decompiler leftovers, game text);
- the build and tests (`scripts/build.cmd`), and the mappings loading through the core.

No new reverse engineering is part of this: only what the notes already say.

## Steps

- [ ] 1. Settle flags and conflicts in the first pass
- [ ] 2. Entry words, leak check, build and tests
- [ ] 3. Split into reviewable commits by system (camera, player, items, crafting, storage, Link Play, title, settings, save, stage, UI)
- [ ] 4. Remove this file
