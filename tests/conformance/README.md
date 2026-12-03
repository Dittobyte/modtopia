# Host conformance

A host passes when the example mods behave the same on it as on every other host. This is how to check it without reading another host's code.

## 1. The core's own tests

`ctest` in a Modtopia build: the core, and a code mod run against a stand-in host. A host that compiles the core into itself can run them too
(Pokopia Native's ctest has `modtopia.core`).

## 2. The example mods on the real game

1. Build Modtopia. `<build>/mods` then holds the four example mods, unpacked.
2. Put them in the host's mods folder, with the hook points built in (`modtopia plan` → the host's build).
3. Start the game on a copy of a save that is past the opening.
4. Wait at the title for 30 seconds, continue the save, and stay in the world for at least a minute.
5. Then run the checker:

```
python tests/conformance/check_log.py <the host's log> --game 2.0.1
```

| Check | Shows |
|---|---|
| loader, hello, frames | discovery, the entry point and its MtHost table, FrameStart |
| no_save_at_title, save_loaded, area | the core events at the right moments (the title has an area too: SaveLoaded waits for the world) |
| observe, replace, replace_logged, observe_refuses_writes | the three kinds of hook point (take over: below) |
| mapped_global | names resolved through the mappings |
| data | a data mod over the game's files, and the data check |
| no_errors | every example mod loaded |

On 1.0.5, Hook Kinds must be off with its reason: it has hook points for 2.0.1 only.

## 3. What a log cannot show

**Field of View (take over).** Change its setting while the game runs (the host's settings screen, or `config/field_of_view.toml` and a restart):
- 0.6: the view narrows;
- 1.5: it widens;
- off: the game's own view.

Compare screenshots at the same spot.

**The settings screen.** A switch saved to `mods/modtopia.toml` takes effect at the next start. A setting saved to `config/<id>.toml` reaches the
mod at once (the mod logs it).

**Link Play.** A gameplay mod on one player only: the join is refused, naming it. A visual mod on one player only: the join works.

**A changed set of hook points.** Switch Field of View off: the plan's hash changes, and the host must rebuild (or refuse the points until it
does: the mod is off with a message, never half on).
