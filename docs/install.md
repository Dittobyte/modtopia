---
title: Install and use mods
nav_order: 2
---

# Install and use mods

## Install Modtopia

| Your game | How |
|---|---|
| Pokopia Native (Windows, Linux) | In the builder, **Mods... > Install Modtopia**. Or run `python installer/modtopia_install.py <your build folder>` from [the repository](https://github.com/Dittobyte/modtopia) |
| Recompia (0.11.1 and later) | Nothing to install: Modtopia is part of it. From 0.23.0 its launcher browses the community hub's [mods](mods.html) |

Installing adds two folders to your game: `mods/` for the mods and `config/` for their settings. It changes nothing of the game itself.

## Add a mod

1. Download the mod's `.pkmod` file, from the [Mods page](mods.html) or the mod's own page.
2. Put it in your game's `mods` folder. In Recompia, the launcher's **Mods** page does this for you.
3. Start the game. The first time a mod's code would run, the launcher asks you. That is your safety net: say no if you do not trust it.

## Change a mod's settings

- Recompia: the **Mods** tab in the game's own Settings has each mod's settings. The launcher's **Mods** page switches mods on and off.
- Pokopia Native: **F1 > Mods**.

Your choices are kept in `config/<mod id>.toml` and `mods/modtopia.toml`.

## Turn a mod off or remove it

Switch it off in the same places, or delete its file from `mods/`. A mod that does not fit your game version or platform is turned off by
itself, with a message that says why.

## Link Play

A mod that changes gameplay counts for Link Play: everyone in the session needs the same ones. A mod that only changes how things look, or only
what you see and do locally, does not.

## Staying safe

- Mods are programs. A mod with code (`bin/`) runs on your PC with your rights.
- The Mods page and the launcher show warnings for each community mod: code, network use, replaced game functions, changed game files, no
  licence, no source, a very new repository. Nobody reviews these mods.
- Install what you trust. Report a mod that carries the game's files or does harm with the
  [Report a mod](https://github.com/Dittobyte/modtopia/issues/new?template=report-mod.yml) form.
