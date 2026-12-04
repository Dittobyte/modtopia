# Plan: the mod list moves into this repository

Draft. Nothing here is built yet. This file is the plan we work through together; tick items off as they land.

The companion plan on the launcher side is the Recompia draft PR "Plan: the launcher reads the mod list from the Modtopia repository".

## Why

The Pokopia Native project, which hosts the mod hub today, is being archived. Everything a player's Browse tab, Install and Achievements
page depend on lives on its hosts:

| What | Today |
|---|---|
| The list (`catalog.json`, schema 1: 22 mods, 7 groups, 51 achievements) | `https://pokopia-native.vercel.app/mods/catalog.json` |
| Mod pages, the submit form, achievement pictures | `https://pokopia-native.vercel.app/` |
| Every `.pkmod` download | `https://downloads.pokopia-native.workers.dev/mods/<folder>/<version>/<file>` |
| The achievement counting service | `https://achievements.pokopia-native.workers.dev` (its source is `catalog/community-achievements/service/`) |

When those go away, players keep their last copy of the list but can no longer install, update or see counts. The goal: this repository
becomes the hub. The list lives here, is changed by pull request, and every download is a GitHub release asset.

## The end state

```
hub/
  PLAN.md                this file (removed when done)
  README.md              how the list works, how to submit a mod, the listing rules
  groups.toml            the filter chips (key, label), in order
  mods/<id>.toml         one file per listed mod: everything of its catalog entry
  achievements.toml      the achievements block (list, picture names, stats address)
  catalog.json           generated from the files above, committed; what launchers read
scripts/hub_build.py     builds catalog.json from hub/ and checks it (below)
.github/workflows/hub.yml   runs hub_build.py --check on every PR that touches hub/
```

- **One file per mod.** A new mod or a new version is a small PR touching one file, easy to review. `catalog.json` is generated, never edited
  by hand, and committed so the launcher reads a plain file.
- **The format stays schema 1.** Same field names as the hub's list, so the launcher's reader barely changes. New fields are only added
  (schema 1 readers ignore what they don't know).
- **Where launchers read it:** `https://raw.githubusercontent.com/Dittobyte/modtopia/main/hub/catalog.json`. No server to run; GitHub serves
  it. (Alternative: GitHub Pages. Raw is simpler and needs nothing set up; it is cached about 5 minutes, which is fine for a mod list.)

### A mod entry (`hub/mods/<id>.toml`)

```toml
id = "auto_run"
name = "Auto-Run"
version = "1.0.0"
summary = "Tap once to keep running; you still steer."
description = """..."""
group = "qol"
affects = "visual"
network = false
game = ["2.0.1"]
needs = ">=0.2.0 <1.0.0"
authors = ["The Modtopia contributors"]
license = "MIT"
settings = ["..."]
tested = true
source = "https://github.com/Dittobyte/modtopia/tree/main/catalog/auto-run"
page = "https://github.com/Dittobyte/modtopia/releases/tag/auto-run-v1.0.0"
platforms = ["windows-x64", "linux-x64"]   # new, optional: absent = every platform

[download]
url = "https://github.com/Dittobyte/modtopia/releases/download/auto-run-v1.0.0/auto_run-1.0.0.pkmod"
file = "auto_run-1.0.0.pkmod"
size = 0
sha256 = "..."
```

- `page` is the mod's **release page** on GitHub (a mod by someone else: its own repo's release page).
- `download.url` is the exact release asset, never a `latest` link. `size` and `sha256` pin the file.
- No `download` = "Coming soon", as today.

### What `hub_build.py --check` refuses

- a field the launcher needs missing or of the wrong type; an id that is not the file name; two entries with one id;
- a `group` that `groups.toml` does not have;
- a download that is not `https://github.com/<owner>/<repo>/releases/download/<tag>/<file>`, or whose `file` is not its last path part,
  or not `<id>-<version>.pkmod`;
- a download whose real size or SHA-256 is not the entry's (the check downloads every changed entry's file);
- a package whose own `mod.toml` (id, version, game, loader) disagrees with the entry (read with `tools/modtopia check`);
- a `catalog.json` that is not what the files build (someone edited it by hand, or forgot to rebuild).

## Releases of the catalog mods

Today the 20 catalog mods exist as packages only on the hub's download server; this repository has no releases.

- **Tag per mod:** `<folder>-v<version>`, e.g. `auto-run-v1.0.0`. One release per mod version, its `.pkmod` attached, its SHA-256 in the
  notes (as docs/publishing.md asks of every modder).
- **A release workflow** (`.github/workflows/release-mod.yml`, run by hand with the folder name): builds the mod on Windows and Linux, packs one
  `.pkmod` with both (`mdk/tools/pack.py`), runs `modtopia check`, makes the release, and opens a PR bumping `hub/mods/<id>.toml` to it.
- **First releases:** the versions the hub lists today. Check each package we build against the hub's file (same id, version and code
  behaviour); where our build differs byte for byte, that is expected (other compiler), the hub's SHA-256 is not carried over.

## Mods by other people

Two community mods are on the hub today, plus one listed only by Recompia (`hub-additions.json`, already a GitHub release asset).

- Ask each author to publish the package as a release on their own GitHub repo; the entry then points at it.
- An author with no GitHub repo: with their permission (and a licence that allows it), the package goes in a release here, tagged
  `community-<id>-v<version>`.
- Until a mod has a release, its entry has no `download` ("Coming soon") rather than a file we cannot point to.

### Listing rules (for hub/README.md)

- the legal line ([docs/legal-line.md](../docs/legal-line.md)): only the author's own work, patches against the player's own files;
- no third-party media (voice clips, music, art the author doesn't own), no mods that unlock paid content;
- names and summaries in plain text, no franchise trademarks in a mod's name or summary (Recompia shows this list in its launcher);
- the package passes `modtopia check`, and the entry passes `hub_build.py --check`.

## Community Achievements

The mod, the launcher's Achievements page and the counting service all point at Pokopia Native hosts.

1. **Pictures:** `catalog/community-achievements/images/*.png` are here already. The `achievements.toml` entries name them; `catalog.json`
   gets raw.githubusercontent.com addresses. (The hub serves `.webp`; the launcher reads png too.)
2. **The counting service:** deploy `service/` to a Cloudflare account of ours (the Worker + its D1 database, `wrangler.toml`). The new
   address goes in `achievements.toml` (`stats`) and in the mod.
3. **The counts so far:** ask the Pokopia Native team for an export of the D1 database before the old host goes; import it into ours.
   Without one, counts start again from zero (the players' own unlocks are in their own files and are not lost).
4. **The mod:** a new version (0.5.0) with `SERVICE` and `mod.toml`'s `network` list on the new host. Players who keep the old version
   simply stop being counted when the old host goes.

## Steps, in order

- [ ] 1. `hub/` with `groups.toml`, `achievements.toml`, one `mods/<id>.toml` per mod, read from today's hub list (downloads still the hub's)
- [ ] 2. `scripts/hub_build.py` (build + `--check`) and `.github/workflows/hub.yml`; the generated `catalog.json` matches today's list
- [ ] 3. `release-mod.yml`; first release of each catalog mod; entries moved to the release assets
- [ ] 4. Community mods: authors asked; entries moved as releases appear
- [ ] 5. Counting service on our account; counts imported if we get the export
- [ ] 6. Community Achievements 0.5.0 on the new service; pictures from this repo
- [ ] 7. Recompia's launcher reads `hub/catalog.json` (the Recompia PR); its own additions list is folded in here
- [ ] 8. `hub/README.md` (submitting a mod, the listing rules); README.md and docs/publishing.md say where the list is; this file removed

Steps 1-2 can land while the old hub still runs; nothing reads the new list until step 7.

## Open questions

- Who besides us may merge list PRs (reviewers for community submissions)?
- Cloudflare account for the counting service: an existing one, or a new one for the project?
- Pokopia Native (the other host): do we keep `catalog.json` readable for it too, or is it archived for good? (It changes nothing in the format.)
- Old Recompia launchers only download from the old download server: after it goes, their Browse shows the last list with Install off. A
  launcher update fixes it; is that enough, or do we ask the Pokopia Native team to keep the old list frozen until most players updated?
