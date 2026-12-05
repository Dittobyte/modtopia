---
title: Home
nav_order: 1
permalink: /
---

# Modtopia

Modtopia is a mod loader for Pokopia, the way Forge is for Minecraft. Mods are small packages (`.pkmod` files). You put them in your
game's `mods` folder and play. The same mod runs on every game build that hosts Modtopia: Pokopia Native and Recompia.

**These docs are community-managed.** Anyone can add to them, correct them, or remove what is out of date, with a pull request. Every
page has an "Edit this page on GitHub" link at the bottom. See [Contributing](contributing.html).

## For players

- Install Modtopia into your game, or use Recompia, which has it built in: [Install and use mods](install.html).
- Find mods on the [Mods page](mods.html), or in the Recompia launcher's **Mods** page.
- A mod's settings are in the game's own Settings (Recompia) or **F1 > Mods** (Pokopia Native).
- Mods change only what the player has. They never carry the game's files: see [the legal line](legal-line.html).
- Community mods are not reviewed by anyone. Each card on the Mods page says what a mod can do. Read it.

## For modders

- Copy the template (the MDK) and follow [Getting started](getting-started.html). A first mod takes minutes to build.
- A mod can react to events, have settings, change what a game function does, add its own files and draw over the game.
- The [Guides](guides/) explain each part, and the [API reference](api.html) lists every function.
- [Mappings](mappings.html) give names to the game's functions, so your `mod.toml` stays readable.
- Browse the [mapping catalog](mappings-reference.html), or follow [examples for hooks and game memory](mappings-usage.html).
- Translators: the [Fan Translation Kit](https://github.com/Dittobyte/modtopia/tree/main/translation-kit) turns a translation into a mod.
- When your mod is ready, [publish it](publishing.html) and list it in the community hub.

## For hosts

A host is a game build that runs Modtopia mods. The [Host guide](HOST.html) says everything a host provides. The core does the rest, and a
conformance check says when a host is right.

## Links

- [Modtopia on GitHub](https://github.com/Dittobyte/modtopia)
- [The design (SPEC.md)](https://github.com/Dittobyte/modtopia/blob/main/SPEC.md)
- [The community hub](https://github.com/Dittobyte/modtopia/tree/main/hub)
