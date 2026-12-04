---
title: Assets
parent: Guides
nav_order: 5
---

# Assets

Your own files go in `assets/` in the package, at the path the game has them (its RomFS layout). A file at the same path as a game file
replaces it. Others are added.

```
my_mod/
  mod.toml
  assets/
    movie_asset/ounce/MV02.webm     your own movie, in place of the game's
```

- **Only your own work:** pictures, movies, sounds and text you made. Never a game file, changed or not, never its code or DLC. See
  [the legal line](../legal-line.html).
- To change one of the game's own files, ship a [patch](../patches.html) instead. It holds your change and nothing of the game.
- The folder name can be changed with `data` in `mod.toml`.
- A mod with only data (no `bin/`) is a data mod: it needs no code and no safety question.

The example [original-movie](https://github.com/Dittobyte/modtopia/tree/main/examples/original-movie) makes a movie and ships it as an asset.
