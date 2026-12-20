#!/usr/bin/env python3
"""Turns rating issue history into hub/ratings/<key>.json and hub/ratings.json. Python 3.11+, standard library only.

    python scripts/rating.py ISSUES RESULTS

ISSUES: a JSON list of {number, title, body, state}. RESULTS gets a list of {number, ok, message}. The workflow commits the changes, then closes
and locks each open issue (a valid one without a comment, an invalid one with the message). The body of a rating is one JSON object:
    {"v":1,"uuid":"<uuid v4>","mod":"<key>","vote":1|-1|0,"launcher":"<version>"}   (0 takes the rating back)
The keys are the ones in hub/resolved.json."""
import datetime
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HUB = os.path.join(ROOT, "hub")
UUID_RE = re.compile(r"^[0-9a-f]{8}-[0-9a-f]{4}-4[0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12}$")
KEY_RE = re.compile(r"^[A-Za-z0-9_.-]{1,200}$")


def load_keys(path):
    with open(path, encoding="utf-8") as f:
        return {m["key"] for m in json.load(f)["mods"]}


def check(issue, keys):
    """(rating, None) or (None, reason)."""
    if (issue.get("title") or "").strip() != "rating":
        return None, "Not a rating: the title must be `rating`."
    body = issue.get("body") or ""
    if len(body) > 1000:
        return None, "Not a rating: the body is too long."
    try:
        r = json.loads(body)
    except ValueError:
        return None, "Not a rating: the body is not JSON."
    if not isinstance(r, dict) or r.get("v") != 1:
        return None, "Not a rating: unknown version."
    if not isinstance(r.get("uuid"), str) or not UUID_RE.match(r["uuid"]):
        return None, "Not a rating: `uuid` is not a version 4 UUID."
    if not isinstance(r.get("mod"), str) or not KEY_RE.match(r["mod"]) or r["mod"] not in keys:
        return None, "Not a rating: the mod is not listed in the hub."
    if r.get("vote") not in (-1, 0, 1) or isinstance(r.get("vote"), bool):
        return None, "Not a rating: `vote` must be -1, 0 or 1."
    return r, None


def write(path, data):
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        json.dump(data, f, indent=1, ensure_ascii=False)
        f.write("\n")


def upsert(hub, r):
    path = os.path.join(hub, "ratings", r["mod"] + ".json")
    try:
        with open(path, encoding="utf-8") as f:
            votes = json.load(f)
    except (OSError, ValueError):
        votes = {}
    if votes.get(r["uuid"], 0) == r["vote"]:
        return
    if r["vote"] == 0:
        votes.pop(r["uuid"], None)
    else:
        votes[r["uuid"]] = r["vote"]
    if votes:
        os.makedirs(os.path.dirname(path), exist_ok=True)
        write(path, dict(sorted(votes.items())))
    elif os.path.exists(path):
        os.remove(path)


def rebuild_summary(hub):
    mods = {}
    folder = os.path.join(hub, "ratings")
    for name in sorted(os.listdir(folder)) if os.path.isdir(folder) else []:
        if not name.endswith(".json"):
            continue
        with open(os.path.join(folder, name), encoding="utf-8") as f:
            votes = list(json.load(f).values())
        mods[name[:-5]] = {"up": votes.count(1), "down": votes.count(-1)}
    path = os.path.join(hub, "ratings.json")
    try:
        with open(path, encoding="utf-8") as f:
            old = json.load(f)
    except (OSError, ValueError):
        old = {}
    if old.get("mods") != mods:
        stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
        write(path, {"schema": 1, "generated": stamp, "mods": mods})


def process(issues, keys, hub=HUB):
    # GitHub lists newest first. An older pending issue must never reverse a later vote or withdrawal.
    results = []
    latest = {}
    for issue in sorted(issues, key=lambda item: item["number"]):
        r, why = check(issue, keys)
        if r:
            latest[r["mod"], r["uuid"]] = r
        if issue.get("state", "open") == "open":
            results.append({"number": issue["number"], "ok": r is not None, "message": why or ""})
    for r in latest.values():
        upsert(hub, r)
    rebuild_summary(hub)
    return results


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    with open(sys.argv[1], encoding="utf-8") as f:
        issues = json.load(f)
    results = process(issues, load_keys(os.path.join(HUB, "resolved.json"))) if issues else []
    with open(sys.argv[2], "w", encoding="utf-8") as f:
        json.dump(results, f)
    for r in results:
        print("#%s %s %s" % (r["number"], "ok" if r["ok"] else "invalid", r["message"]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
