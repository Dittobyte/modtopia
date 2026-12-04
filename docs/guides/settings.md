---
title: Settings
parent: Guides
nav_order: 2
---

# Settings

Declare settings in `mod.toml`. The game's Settings > Mods (Recompia; F1 > Mods on Pokopia Native) shows them, and the player's values are kept in `config/<id>.toml`.

```toml
[[settings]]
key = "speed"
type = "number"
min = 0.5
max = 3.0
default = 1.5
label = "Run speed"
```

Types: `bool`, `number` (or `int`, `float`), `choice`, `text`, `key` (a keyboard key) and `action` (a button). The full list of fields
is in [mod.toml](../mod-toml.html).

Read a value in code:

```c
double speed = host->config_number(mod, "speed");
int on = host->config_bool(mod, "enabled");
const char *name = host->config_string(mod, "choice_key");
```

Hear a change while the game runs:

```c
static void changed(MtMod *mod, const char *key, void *user) { /* read the new value */ }
host->on_config_changed(mod, changed, NULL);
```

- The callback runs on the menu's thread. To call into the game from it, use `host->defer`, which runs your function at the next frame
  on the game's thread.
- A setting with `restart = true` changes at the next start instead.
- Your mod can change its own setting with `host->config_set`, and fill a `choice` with a list only the running game knows with
  `host->config_set_choices`.
- To ask the player for a line of text or a yes or no, use `host->ask_text` and `host->ask_confirm`.
