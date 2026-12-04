---
title: Translations
parent: Guides
nav_order: 7
---

# Translations

The [Fan Translation Kit](https://github.com/Dittobyte/modtopia/tree/main/translation-kit) turns your translation of the game's text into a
mod. The mod holds your words and nothing of the game's: it is made of [patches](../patches.html), and each player's game combines them
with the player's own copy.

The steps, each with a command in `translate.py` (Python 3.9 or newer, nothing to install):

1. `extract`: get the text from your own dump into one file a table. This folder holds the game's text. It is for you: do not put it online.
2. Translate the third column of each file. Keep every `<...>` code of the game's text as it is.
3. `check`: see how far you are, and which lines have different codes.
4. `build`: make the mod. Only complete tables go in. `--replace` names the game language your translation takes the place of.
5. `export` and `extract --fill`: share your words alone (line numbers and your text) with other translators.

Pack the result with `mdk/tools/pack.py` to get a `.pkmod`. The [kit's README](https://github.com/Dittobyte/modtopia/blob/main/translation-kit/README.md)
has the full commands and the limits.
