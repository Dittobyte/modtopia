#!/usr/bin/env python3
"""The community mod hub: resolves hub/mods.json into hub/resolved.json, and checks submissions.

    python scripts/hub_resolve.py                 resolve every listed mod (needs the network; GITHUB_TOKEN raises the API limit)
    python scripts/hub_resolve.py --check         check hub/mods.json only (no network)
    python scripts/hub_resolve.py submit ISSUES RESULTS
                                                  ISSUES: a JSON list of {number, title, body}; every accepted one is added to
                                                  hub/mods.json; RESULTS gets a list of {number, accepted, message}

Format: see hub/README.md. Python 3.11+, standard library only."""
import argparse
import datetime
import fnmatch
import hashlib
import io
import json
import os
import re
import sys
import tomllib
import urllib.error
import urllib.request
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MODS = os.path.join(ROOT, "hub", "mods.json")
RESOLVED = os.path.join(ROOT, "hub", "resolved.json")
TAGS_PATH = os.path.join(ROOT, "hub", "tags.json")
API = "https://api.github.com"
REPO_RE = re.compile(r"^[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+$")
ALL_PLATFORMS = ["windows-x64", "linux-x64", "macos-arm64"]
MAX_PACKAGE = 100 * 1024 * 1024
LEGACY_URL = "https://downloads.pokopia-native.workers.dev/mods/"
CHECKS = 3 # the required boxes of the submit form


class Transient(Exception):
    """The network or the API failed; the answer is not known."""


def now():
    return datetime.datetime.now(datetime.timezone.utc)


def stamp(t):
    return t.strftime("%Y-%m-%dT%H:%M:%SZ")


def http(url, accept="application/vnd.github+json"):
    headers = {"User-Agent": "modtopia-hub", "Accept": accept}
    if os.environ.get("GITHUB_TOKEN") and url.startswith(API):
        headers["Authorization"] = "Bearer " + os.environ["GITHUB_TOKEN"]
    for attempt in range(3):
        try:
            with urllib.request.urlopen(urllib.request.Request(url, headers=headers), timeout=60) as r:
                data = r.read(MAX_PACKAGE + 1)
            if len(data) > MAX_PACKAGE:
                raise ValueError("too big")
            return data
        except urllib.error.HTTPError as e:
            if e.code in (403, 429) or e.code >= 500:
                if attempt == 2:
                    raise Transient("%s: HTTP %d" % (url, e.code))
                continue
            raise
        except (urllib.error.URLError, TimeoutError) as e:
            if attempt == 2:
                raise Transient("%s: %s" % (url, e))
    raise Transient(url)


def api(path):
    return json.loads(http(API + path))


# ---------------------------------------------------------------- the list

def slug(text):
    return re.sub(r"[^A-Za-z0-9_.-]+", "-", text)


def key_of(repo, prefix="", asset=""):
    """The ratings key: the repo with / as __. A repo that releases several mods adds its tag prefix, or the asset pattern's
    stem when its mods share one release (`recompia_play_as_pokemon-*.pkmod` -> `recompia_play_as_pokemon`)."""
    stem = re.sub(r"[-_.]*\*.*$", "", asset)
    return repo.replace("/", "__") + ("__" + slug(prefix) if prefix else "") + ("__" + slug(stem) if stem else "")


def load_mods(path=MODS):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def save_json(path, data):
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        json.dump(data, f, indent=2, ensure_ascii=False)
        f.write("\n")


def check_list(data):
    """Errors in a hub/mods.json, as a list of texts."""
    errs = []
    if not isinstance(data, dict) or data.get("schema") != 2 or not isinstance(data.get("mods"), list):
        return ["mods.json must be an object with schema 2 and a list `mods`"]
    seen = set()
    for i, m in enumerate(data["mods"]):
        where = "mods[%d]" % i
        if not isinstance(m, dict):
            errs.append(where + ": not an object")
            continue
        repo = m.get("repo")
        if not isinstance(repo, str) or not REPO_RE.match(repo):
            errs.append(where + ": `repo` must be owner/name")
            continue
        for f in ("tag_prefix", "asset", "added"):
            if f in m and not isinstance(m[f], str):
                errs.append("%s: `%s` must be a text" % (where, f))
        if "issue" in m and not isinstance(m["issue"], int):
            errs.append(where + ": `issue` must be a number")
        if m.get("added") and not re.match(r"^\d{4}-\d\d-\d\d$", m["added"]):
            errs.append(where + ": `added` must be YYYY-MM-DD")
        if "legacy" in m:
            lg = m["legacy"]
            if repo.lower() != "dittobyte/modtopia" or not m.get("tag_prefix"):
                errs.append(where + ": `legacy` is only for this repository's own mods (with a tag_prefix)")
            elif not isinstance(lg, dict) or not all(isinstance(lg.get(f), str) for f in ("url", "file", "sha256", "version")) \
                    or not isinstance(lg.get("size"), int):
                errs.append(where + ": `legacy` needs url, file, size, sha256 and version")
            elif not lg["url"].startswith(LEGACY_URL):
                errs.append(where + ": `legacy.url` must start with " + LEGACY_URL)
        k = (repo.lower(), m.get("tag_prefix", ""), m.get("asset", ""))
        if k in seen:
            errs.append("%s: %s with that tag_prefix and asset is listed twice" % (where, repo))
        seen.add(k)
    return errs


def sort_list(data):
    data["mods"].sort(key=lambda m: (m["repo"].lower(), m.get("tag_prefix", "")))


# ---------------------------------------------------------------- one mod

def find_manifest(names):
    """mod.toml at the top of the package or one folder deep: its path, or None."""
    for n in sorted(names, key=lambda n: n.count("/")):
        if n.count("/") <= 1 and n.split("/")[-1] == "mod.toml" and not n.startswith("__MACOSX"):
            return n
    return None


def load_tag_defaults(path=TAGS_PATH):
    with open(path, encoding="utf-8") as f:
        data = json.load(f)
    return {t["id"]: t["default_scope"] for t in data.get("tags", [])}


def _str_list(man, key):
    if key not in man:
        return []
    val = man[key]
    if isinstance(val, str):
        items = [val]
    elif isinstance(val, list) and all(isinstance(x, str) for x in val):
        items = val
    else:
        raise ValueError("'%s' must be a list of strings" % key)
    if any(not x for x in items):
        raise ValueError("'%s' cannot contain an empty tag" % key)
    return items


def resolve_conflicts(man):
    """The ids of `conflicts`, deduplicated, with the same checks as core/src/mt_manifest.c."""
    out = []
    for c in _str_list(man, "conflicts"):
        if not re.fullmatch(r"[a-z][a-z0-9_-]{1,63}", c):
            raise ValueError("'conflicts' names mod ids: '%s' is not one" % c)
        if c == man.get("id"):
            raise ValueError("the mod conflicts with itself")
        if c not in out:
            out.append(c)
    for d in man.get("dependencies", []) or []:
        if isinstance(d, dict) and d.get("required", True) and d.get("id") in out:
            raise ValueError("the mod both needs and conflicts with %s" % d["id"])
    return out


def resolve_scope_tags(man, tag_defaults=None):
    """Resolve (scope, tags, unknown_tags) using the same rules as core/src/mt_manifest.c."""
    if tag_defaults is None:
        tag_defaults = load_tag_defaults()
    has_scope = "scope" in man
    scope = None
    if has_scope:
        scope = man["scope"]
        if not isinstance(scope, str) or scope not in ("all", "host", "client"):
            raise ValueError('scope must be "all", "host" or "client"')
    aff = _str_list(man, "affects")
    raw_tags = _str_list(man, "tags")
    tags = []
    def add_unique(tag):
        if tag and tag not in tags:
            tags.append(tag)
    has_legacy = False
    legacy_scope = "all"
    if len(aff) == 1 and aff[0] in ("gameplay", "visual", "local"):
        has_legacy = True
        if aff[0] == "local":
            legacy_scope = "client"
            if not raw_tags:
                add_unique("gameplay")
        elif aff[0] == "visual":
            legacy_scope = "client"
            if not raw_tags:
                add_unique("visual")
        else:
            legacy_scope = "all"
            if not raw_tags:
                add_unique("gameplay")
    else:
        for t in aff:
            add_unique(t)
    for t in raw_tags:
        add_unique(t)
    if not aff and not raw_tags:
        add_unique("gameplay")
    unknown = []
    all_client = bool(tags)
    for t in tags:
        if t not in tag_defaults:
            if t not in unknown:
                unknown.append(t)
            all_client = False
        elif tag_defaults[t] != "client":
            all_client = False
    if not has_scope:
        if has_legacy:
            scope = legacy_scope
        else:
            scope = "client" if all_client else "all"
    return scope, tags, unknown


def read_package(blob):
    """(manifest, names under the package folder) or raises ValueError."""
    try:
        z = zipfile.ZipFile(io.BytesIO(blob))
    except zipfile.BadZipFile:
        raise ValueError("not a zip file")
    names = [n for n in z.namelist() if not n.endswith("/")]
    path = find_manifest(names)
    if not path:
        raise ValueError("no mod.toml")
    try:
        man = tomllib.loads(z.read(path).decode("utf-8"))
    except (tomllib.TOMLDecodeError, UnicodeDecodeError) as e:
        raise ValueError("mod.toml is not valid: %s" % e)
    base = path[: -len("mod.toml")]
    inside = [n[len(base):] for n in names if n.startswith(base)]
    for f in ("id", "name", "version"):
        if not isinstance(man.get(f), str) or not man[f]:
            raise ValueError("mod.toml has no `%s`" % f)
    game = man.get("game")
    if not isinstance(game, list) or not game or not all(isinstance(g, str) for g in game):
        raise ValueError("mod.toml has no `game` list")
    scope, tags, unknown = resolve_scope_tags(man)
    for u in unknown:
        print("warning: %s: unknown tag '%s' (kept)" % (man["id"], u), file=sys.stderr)
    man["_scope"] = scope
    man["_tags"] = tags
    man["_conflicts"] = resolve_conflicts(man)
    return man, inside


def package_warnings(man, inside):
    w = []
    if any(n.startswith("bin/") for n in inside):
        w.append("native_code")
    net = man.get("network")
    if isinstance(net, list) and net:
        w.append("network")
    kinds = set()
    hooks = man.get("hooks")
    for lst in (hooks.values() if isinstance(hooks, dict) else []):
        for h in lst if isinstance(lst, list) else []:
            if isinstance(h, dict):
                kinds.add(str(h.get("kind", "")).lower().replace(" ", "_").replace("-", "_"))
    if kinds & {"replace", "take_over", "takeover", "redirect"}:
        w.append("replaces_functions")
    data = man.get("data") if isinstance(man.get("data"), str) and man.get("data") else "assets"
    if any(n.startswith("patches/") or n.startswith(data.strip("/") + "/") for n in inside):
        w.append("patches_game_files")
    if not isinstance(man.get("license"), str) or not man["license"].strip():
        w.append("no_license")
    return w


def repo_warnings(repo, info):
    """no_source and new_repo, from the GitHub API."""
    w = []
    limit = now() - datetime.timedelta(days=30)

    def born(s):
        return datetime.datetime.strptime(s, "%Y-%m-%dT%H:%M:%SZ").replace(tzinfo=datetime.timezone.utc)

    empty = info.get("size", 0) == 0
    if not empty:
        try:
            top = api("/repos/%s/contents/" % repo)
            empty = not any(not re.match(r"(?i)^(readme|license|licence|copying|\.gitignore)", e["name"]) for e in top)
        except urllib.error.HTTPError:
            empty = True
    if empty:
        w.append("no_source")
    try:
        owner = api("/users/" + info["owner"]["login"])
        young = born(owner["created_at"]) > limit
    except urllib.error.HTTPError:
        young = False
    # The project's own repository is not a stranger's new account: its mods never carry new_repo.
    if (born(info["created_at"]) > limit or young) and repo.lower() != "dittobyte/modtopia":
        w.append("new_repo")
    return w


def pick_asset(release, pattern):
    assets = release.get("assets", [])
    if pattern:
        hit = [a for a in assets if fnmatch.fnmatchcase(a["name"], pattern)]
    else:
        hit = [a for a in assets if a["name"].lower().endswith(".pkmod")]
    if len(hit) != 1:
        raise ValueError("%d files in the release match %s; need exactly one" % (len(hit), pattern or "*.pkmod"))
    return hit[0]


def nice(text):
    return re.sub(r"[-_]+", " ", text).strip().title()


def placeholder(entry, info, status):
    """What a listed mod with nothing to install yet shows: a name and a link."""
    prefix = entry.get("tag_prefix", "")
    base = re.sub(r"[-_.]*v?$", "", prefix) or entry["repo"].split("/")[1]
    return {
        "repo": entry["repo"], "key": key_of(entry["repo"], prefix, entry.get("asset", "")),
        "id": re.sub(r"[-.]+", "_", base).lower(), "name": nice(base),
        "source": "https://github.com/" + entry["repo"],
        "page": "https://github.com/%s/releases" % entry["repo"],
        "warnings": [], "status": status,
    }


def resolve_legacy(entry, info, prev):
    """A project mod still served from the old server: a normal ok record from entry["legacy"]."""
    lg, repo, prefix = entry["legacy"], entry["repo"], entry.get("tag_prefix", "")
    if prev and prev.get("legacy") and prev.get("status") == "ok" and prev["download"]["sha256"] == lg["sha256"] and "scope" in prev and "tags" in prev:
        return prev
    try:
        blob = http(lg["url"], "application/octet-stream")
        man, inside = read_package(blob)
    except urllib.error.HTTPError as e:
        raise Transient("legacy download: HTTP %d" % e.code)
    except ValueError as e:
        out = placeholder(entry, info, "bad_package")
        out["reason"] = str(e)
        return out
    folder = re.sub(r"-v$", "", prefix)
    here = "https://github.com/%s/tree/main/catalog/%s" % (repo, folder)
    return {
        "repo": repo, "key": key_of(repo, prefix, entry.get("asset", "")),
        "id": man["id"], "name": man["name"], "version": man["version"],
        "description": man.get("description") or lg.get("description") or lg.get("summary", ""),
        "authors": man.get("authors", []), "license": man.get("license", ""),
        "game": man["game"], "needs": man.get("loader", ""),
        "scope": man["_scope"],
        "tags": man["_tags"],
        "affects": "gameplay" if man["_scope"] == "all" else "visual",
        "platforms": man.get("platforms", ALL_PLATFORMS),
        "network": man.get("network", []),
        "conflicts": man["_conflicts"],
        "tag": "", "published": "",
        "download": {"url": lg["url"], "file": lg["file"], "size": len(blob), "sha256": hashlib.sha256(blob).hexdigest()},
        "source": here, "page": here,
        "warnings": package_warnings(man, inside) + repo_warnings(repo, info),
        "status": "ok", "legacy": True,
    }


def resolve_entry(entry, prev=None):
    """One resolved.json record for one mods.json entry. Raises Transient when GitHub can't be reached."""
    repo, prefix = entry["repo"], entry.get("tag_prefix", "")
    try:
        info = api("/repos/" + repo)
    except urllib.error.HTTPError as e:
        raise ValueError("the repository %s cannot be read (HTTP %d); it must be public" % (repo, e.code))
    releases = api("/repos/%s/releases?per_page=100" % repo)
    latest = next((r for r in releases if not r["draft"] and not r["prerelease"] and r["tag_name"].startswith(prefix)), None)
    if latest is None and entry.get("legacy"):
        return resolve_legacy(entry, info, prev)
    if latest is None:
        return placeholder(entry, info, "no_release")
    try:
        asset = pick_asset(latest, entry.get("asset", ""))
        blob = http(asset["browser_download_url"], "application/octet-stream")
        man, inside = read_package(blob)
    except urllib.error.HTTPError as e:
        raise Transient("download: HTTP %d" % e.code)
    except ValueError as e:
        out = placeholder(entry, info, "bad_package")
        out["reason"] = str(e)
        out["tag"] = latest["tag_name"]
        out["page"] = latest["html_url"]
        return out
    return {
        "repo": repo, "key": key_of(repo, prefix, entry.get("asset", "")),
        "id": man["id"], "name": man["name"], "version": man["version"],
        "description": man.get("description", ""),
        "authors": man.get("authors", []), "license": man.get("license", ""),
        "game": man["game"], "needs": man.get("loader", ""),
        "scope": man["_scope"],
        "tags": man["_tags"],
        "affects": "gameplay" if man["_scope"] == "all" else "visual",
        "platforms": man.get("platforms", ALL_PLATFORMS),
        "network": man.get("network", []),
        "conflicts": man["_conflicts"],
        "tag": latest["tag_name"], "published": latest.get("published_at") or "",
        "download": {"url": asset["browser_download_url"], "file": asset["name"], "size": len(blob),
                     "sha256": hashlib.sha256(blob).hexdigest()},
        "source": "https://github.com/" + repo, "page": latest["html_url"],
        "warnings": package_warnings(man, inside) + repo_warnings(repo, info),
        "status": "ok",
    }


# ---------------------------------------------------------------- resolve all

def read_resolved(path=RESOLVED):
    try:
        with open(path, encoding="utf-8") as f:
            return json.load(f)
    except (OSError, ValueError):
        return {"schema": 2, "generated": "", "mods": []}


def resolve_all(mods, old):
    """Records for every entry. An entry whose lookup fails now keeps its earlier record."""
    prev = {m["key"]: m for m in old.get("mods", [])}
    out = []
    for e in mods["mods"]:
        k = key_of(e["repo"], e.get("tag_prefix", ""))
        try:
            rec = resolve_entry(e, prev.get(k))
        except Transient as ex:
            print("%s: %s (kept the earlier record)" % (e["repo"], ex), file=sys.stderr)
            rec = prev.get(k)
        except ValueError as ex:
            print("%s: %s" % (e["repo"], ex), file=sys.stderr)
            rec = placeholder(e, {}, "bad_package")
            rec["reason"] = str(ex)
        if rec:
            print("%-50s %s" % (k, rec["status"]), file=sys.stderr)
            out.append(rec)
    out.sort(key=lambda m: m["key"].lower())
    return out


def write_resolved(records, path=RESOLVED):
    old = read_resolved(path)
    if old.get("mods") == records and old.get("schema") == 2:
        return False
    save_json(path, {"schema": 2, "generated": stamp(now()), "mods": records})
    return True


# ---------------------------------------------------------------- submissions

def parse_form(body):
    """The sections of a GitHub issue form body: {heading: text}."""
    parts = re.split(r"(?m)^### +(.+?)\s*$", body.replace("\r\n", "\n"))
    return {parts[i].strip(): parts[i + 1].strip() for i in range(1, len(parts) - 1, 2)}


def repo_from_url(text):
    m = re.match(r"^(?:https?://)?(?:www\.)?github\.com/([A-Za-z0-9_.-]+)/([A-Za-z0-9_.-]+?)(?:\.git)?/?(?:[/#?].*)?$", text.strip())
    return "%s/%s" % m.groups() if m else None


def check_submission(form, mods, resolver=resolve_entry):
    """(entry, None) for an accepted form, or (None, reason). `mods` is the loaded mods.json (not changed)."""
    boxes = form.get("Confirmations", "")
    if len(re.findall(r"(?m)^- \[[xX]\]", boxes)) < CHECKS or re.search(r"(?m)^- \[ \]", boxes):
        return None, "All three boxes must be ticked."
    repo = repo_from_url(form.get("Repository", ""))
    if not repo:
        return None, "The repository must be a GitHub address such as https://github.com/owner/name."
    asset = form.get("Asset pattern (optional)", "")
    asset = "" if asset.startswith("_No response_") else asset.strip()
    try:
        repo = api("/repos/" + repo)["full_name"]
    except urllib.error.HTTPError:
        return None, "The repository %s cannot be read. It must exist and be public." % repo
    same_repo = [m for m in mods["mods"] if m["repo"].lower() == repo.lower()]
    if same_repo and not asset:
        return None, ("%s is already listed. If its releases carry several mods, submit again with the asset pattern of this "
                      "mod's .pkmod (such as `my_mod-*.pkmod`)." % repo)
    if any(m.get("asset", "") == asset for m in same_repo):
        return None, "%s is already listed with that asset pattern." % repo
    entry = {"repo": repo, "tag_prefix": "", "asset": asset, "added": now().strftime("%Y-%m-%d")}
    try:
        rec = resolver(entry)
    except Transient as e:
        return None, "GitHub could not be reached just now (%s). Please submit again later." % e
    except ValueError as e:
        return None, str(e)
    if rec["status"] == "no_release":
        return None, "%s has no release yet. Publish a release with the .pkmod attached, then submit it." % repo
    if rec["status"] != "ok":
        return None, "The latest release has no valid package: %s." % rec.get("reason", "see docs/mod-toml.md")
    listed = {m["id"] for m in read_resolved().get("mods", []) if m.get("status") == "ok"}
    if rec["id"] in listed:
        return None, "A listed mod already has the id `%s`. A mod id is unique." % rec["id"]
    return entry, None


def submit(issues_path, results_path):
    mods = load_mods()
    results = []
    for issue in json.load(open(issues_path, encoding="utf-8")):
        entry, why = check_submission(parse_form(issue.get("body") or ""), mods)
        if entry:
            entry["issue"] = issue["number"]
            mods["mods"].append(entry)
            msg = "Listed: %s. It shows in the launcher and on the site within a minute or so." % entry["repo"]
        else:
            msg = "Not listed. " + why
        print("#%s: %s" % (issue["number"], msg), file=sys.stderr)
        results.append({"number": issue["number"], "accepted": bool(entry), "message": msg})
    sort_list(mods)
    save_json(MODS, mods)
    save_json(results_path, results)


# ---------------------------------------------------------------- main

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true", help="check hub/mods.json only")
    ap.add_argument("--mods", default=MODS, help="the list (default hub/mods.json)")
    ap.add_argument("--out", default=RESOLVED, help="the output (default hub/resolved.json)")
    ap.add_argument("command", nargs="*", help="submit ISSUES RESULTS")
    a = ap.parse_args()
    if a.command[:1] == ["submit"] and len(a.command) == 3:
        submit(a.command[1], a.command[2])
        return 0
    mods = load_mods(a.mods)
    errs = check_list(mods)
    for e in errs:
        print("error:", e, file=sys.stderr)
    if errs:
        return 1
    if a.check:
        print("hub/mods.json: %d mods, fine" % len(mods["mods"]))
        return 0
    changed = write_resolved(resolve_all(mods, read_resolved(a.out)), a.out)
    print("resolved.json %s" % ("written" if changed else "unchanged"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
