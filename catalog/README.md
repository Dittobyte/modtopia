# The catalog

Mods made by the Modtopia project, published as separate downloads (a `.pkmod` per mod in the GitHub releases). Put one in your game's
`mods` folder and start the game; the game's Settings > Mods (Recompia) or F1 > Mods (Pokopia Native) changes its settings. They need Modtopia 0.2 or newer (0.3, 0.4 or 0.5 where a mod says so).

| Mod | What it does | Kind | Seen in the game |
|---|---|---|---|
| [Color Presets](color-presets/) | a look for the whole picture: Cozy, Vivid, Film, Night, Black and white, Sepia | looks only | yes |
| [Colorblind Assist](colorblind-assist/) | colours easier to tell apart for red-, green- or blue-weak eyes, or a preview of how they see the game | looks only | yes |
| [Save Backups](save-backups/) | a dated copy of your save after every save, keeping the newest | looks only | yes |
| [Play Stats](play-stats/) | your play time per area, sessions and saves, in a stats page | looks only | yes |
| [Auto-Run](auto-run/) | tap once to keep running; you still steer | looks only | yes |
| [Hide HUD](hide-hud/) | one key hides the game's HUD, markers, menus and text | looks only | yes |
| [Day Length](day-length/) | the day passes faster or slower, stops, or is shifted by hours (2.0.1) | gameplay | yes (the shift) |
| [Instant Text](instant-text/) | dialogue text at once, or several times faster (2.0.1) | looks only | yes |
| [Camera Distance](camera-distance/) | the camera further back, closer, higher or lower (2.0.1) | looks only | yes |
| [Build Camera](build-camera/) | a view from above, switched by a key or button (2.0.1) | looks only | yes |
| [Photo Mode](photo-mode/) | a free camera: fly, turn, hide the HUD, save pictures (2.0.1) | looks only | yes |
| [Run Speed](run-speed/) | a factor on the walking speed and on the running speed (2.0.1) | gameplay | yes (measured) |
| [Weather Control](weather-control/) | keeps the weather you choose: clear, cloudy or rain (2.0.1) | gameplay | yes |
| [Community Achievements](community-achievements/) | 29 achievements from what the game counts in your save (Pokedex, habitats, items, recipes, towns), each with a picture in its message and on a page of them all, and how many players have each, on Windows and, from Pokopia Native 1.5.0, on Linux and the Steam Deck (sharing sends your list of achievements under a random number; the counting service is in [service/](community-achievements/service/)) (2.0.1) | looks only | yes, with the live service |
| [Your Own Music](your-own-music/) | plays your own songs from a folder under the game's sound (.wav; on Windows also .mp3, .m4a, .flac, .wma); a folder a game area if you like | looks only | yes (a test tone measured in the game's sound output at the right pitch and level; a compressed file not yet tried) |
| [Date and Time](date-time/) | your own clock for the game: days forward or back, the time of day moved or held, the day faster or slower; keys jump a day or an hour (2.0.1). Use it instead of Day Length | gameplay | yes (the settings; the keys not tried) |
| [Gathering Boost](gathering-boost/) | the drops from gathering and breaking multiplied (2.0.1) | gameplay | its stop runs and changes the amounts; the bigger amounts in the bag not yet seen |
| [Bigger Stacks](bigger-stacks/) | up to 255 of an item in one slot (2.0.1) | gameplay | the game's number is changed (99 to 255, read back); a slot filled past 99 not yet seen |
| [Skip Movies](skip-movies/) | the two story movies become one second of black (a data mod) | looks only | its files take the game's place (seen in the log); a movie at a story event not yet reached |
| [Discord Status](discord-status/) | your area and Link Play state as your Discord activity (it comes with the project's Discord application; your own ID can go in its settings) | looks only | it connects to Discord; the profile itself was not looked at |
| [Recompia Events](recompia-events/) | seasonal and community events: while one runs, its gift waits in the game's own Mystery Gifts (at a PC: Get Items > Mystery Gifts > Get via Internet), once for each save. New events come from this repository's [events](../events/) folder, no update needed | gameplay | yes (2.0.1 and 3.0.0: the gift received under the event's name, listed in the past gifts, not given twice) |

Not a mod but a tool: the [Fan Translation Kit](../translation-kit/) turns a translation of the game's text into a mod of patches
(seen in the game: a translated table in place of the English one).

Build: the repository's build makes them (`<build>/catalog-mods/<folder>`, loadable as folders); `--target catalog_packages` packs them.
For a release, pack each mod's Windows and Linux stages together with `mdk/tools/pack.py` (one `.pkmod` with both).
The three camera mods share `common/catalog_camera.h`: it names the world's follow camera by the call sites that build it (per game version).
