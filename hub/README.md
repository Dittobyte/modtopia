# The community mod hub

A list of mods made by the community, for players to browse in the Recompia launcher (0.23.0 and later) and on [the site](https://dittobyte.github.io/modtopia/mods.html).

## How the list works

- `mods.json` is the list. Each entry names a GitHub repository. The hub never stores a mod's file and never pins a version.
- Every hour (and after each change to the list) an Action looks up each repository's **latest release**, downloads its `.pkmod`, reads the
  `mod.toml` inside, and writes the result to `resolved.json`. Launchers and the site read that file.
- A release is the latest when it is not a draft or a pre-release. Publish a new release and the hub follows within the hour.
- The first-party catalog shares one stable release per batch, tagged `mods-vYYYY.MM.DD.N`. Each listing selects one
  `<id>-*.pkmod` asset. The optional `ratings_key` keeps existing votes when a listing moves between release layouts.
  The loader keeps the GitHub Latest designation.
- A repository with no release yet shows as "Coming soon". A latest release with no valid package shows as a bad package.
- An entry may also have:
  - `tag_prefix`, for a repository that releases several mods (only the newest release whose tag starts with it counts);
  - `asset`, a pattern such as `my_mod-*.pkmod`, for a release with several files.

`resolved.json` is generated. Never edit it by hand. `tags.json` holds the shared category taxonomy (synced with the loader core) used by `resolved.json`, the site, and launchers.

## Publishing the official catalog

1. Bump each changed mod's version in its manifest. Keep its ID and ratings key. Build the catalog on Windows and Linux with
   CMake in Release mode. Use clean platform staging directories for the same commit.
2. Run `python scripts/pack_catalog.py <windows/catalog-mods> <linux/catalog-mods> --out <output>`.
   Reuse the exact published package for an unchanged version. Validate each file with `modtopia check`.
3. Create one draft release at the source commit tagged `mods-vYYYY.MM.DD.N`. Attach every catalog package individually.
   Check that each asset pattern selects exactly one file and that the IDs match the previous release.
4. Publish the complete draft as a stable release with GitHub's Latest option **off**. Keep the loader as Latest.
   The hourly resolver picks up the batch. Confirm the tag, file size and SHA-256 for each entry in `resolved.json`.

## Submit a mod

1. Make a release in your public repository with your `.pkmod` attached ([publishing](https://dittobyte.github.io/modtopia/publishing.html)).
   The package needs a `mod.toml` with `id`, `name`, `version` and `game`.
2. Open the [Submit a mod](https://github.com/Dittobyte/modtopia/issues/new?template=submit-mod.yml) form, give the repository, and tick the three boxes.
3. An Action checks it and answers on the issue within a minute or so. There is no review step: a good submission is listed at once.

A submission is turned down when:
- the repository is already listed, or a listed mod already has the same mod `id`;
- the repository is not public, or has no release, or the release has no valid package;
- a box is not ticked.

A repository with one mod is one listing. If one release carries several mods, submit each with its asset pattern (such as
`my_mod-*.pkmod`): each pattern picks its own `.pkmod`, and each mod is listed and rated on its own. A mod id is still listed only once.
Mods released under their own tags are added by an owner pull request with a `tag_prefix`.

## The warnings

Nobody reviews community mods. Each mod's card says what it can do:

| Warning | What it means |
|---|---|
| `native_code` | The package has code (`bin/`). It runs on your PC with your user's rights and can do anything a program can |
| `network` | It talks to the internet. Its `mod.toml` lists the hosts |
| `replaces_functions` | It replaces or takes over functions of the game |
| `patches_game_files` | It changes game files (`patches/`) or adds files (`assets/`) |
| `no_license` | Its `mod.toml` names no licence |
| `no_source` | The repository has no source next to the release, so nobody can read what the code does |
| `new_repo` | The repository or its owner's account is less than 30 days old |

Only install what you trust.

## Ratings

Thumbs up or down are given only in the Recompia launcher (0.23.0 and later), and shown read-only on the site. There are no accounts.

- The launcher opens an issue titled `rating` (label `rating`) whose body is one line:
  `{"v":1,"uuid":"<the launcher's random id>","mod":"<mod key>","vote":1,"launcher":"<version>"}`. A vote is `1`, `-1`, or `0` to take it back.
  The mod key is the `key` of the mod in `resolved.json`.
- The `rating` Action checks it, writes `ratings/<mod key>.json` (`{"<id>": vote}`, one vote per id and mod, a new vote replaces the old),
  rebuilds `ratings.json` (`{"mods": {"<mod key>": {"up": n, "down": n}}}`), then closes and locks the issue.
- Anyone can make a new id, so the numbers are a rough community opinion. Please do not open `rating` issues by hand.

## Report a mod

Use the [Report a mod](https://github.com/Dittobyte/modtopia/issues/new?template=report-mod.yml) form for a mod that carries the game's files,
unlocks content the player has not bought, or is harmful. An owner can take it off the list.

## Removing your mod

Open a pull request that deletes your entry from `mods.json`, or use the report form.
