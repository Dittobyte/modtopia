---
title: The legal line
nav_order: 10
---

# The legal line

Modtopia exists so players can change their own game. It must never become a way to share the game or to get content without buying it.

## What a mod may ship

- **Its author's own work:** code, textures, models, sounds, movies and text the author made.
- **Patches** that change the *player's own* game files when the game starts (`patches/`, [patches.md](patches.md)). A patch holds the change,
  not the game's content.
- **Names and addresses** of game functions and data (hook points, mappings). These are facts about the game's layout, needed to change it, not
  the game.

## What a mod must never ship

- The game's files, or files made from them: its textures, models, music, text or any of its archives, changed or not.
- The game's code, or code derived from it.
- The game's DLC, or anything from it.
- Anything that unlocks content the player hasn't bought, or gets around an ownership check.
- Keys, firmware, or anything else from the console.

## What the loader does

- It loads mods from the player's own `mods` folder; there is no download service.
- Packages are checked by their checksum, and a mod's code is pointed out to the player before it first runs.
- Where it can tell, the loader refuses what crosses the line:
  - a patch whose new bytes include more than 16 KiB of the very file it patches carries the game's own data: that mod is turned off, now and
    at every later start;
  - a host that knows how the game checks its DLC refuses mods that touch that check.
- Mods that cross the line are not welcome in any index the project keeps.

## LayeredFS folders

Players already have data mods made for emulators, and many of them carry modified game files. Modtopia loads them so players' existing mods keep
working on the game they own. Packages made with the template and listed anywhere official follow the rules above.

## Your own dump

Every host builds the game from the player's own dump of a game they bought. Modtopia never asks for, finds or downloads game files.
