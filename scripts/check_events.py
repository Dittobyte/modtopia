#!/usr/bin/env python3
"""Validate events/index.json and every event file with the exact rules of parse.c plus repo checks.

Stdlib only. Exit code 1 on errors, 0 otherwise (warnings about ended events do not fail).
"""
from __future__ import annotations

import datetime
import json
import os
import re
import sys
from pathlib import Path

EV_OK = 0
EV_BAD = -1
EV_NEWER = -2

EV_FORMAT = 2
INDEX_FORMAT = 1  # mod 0.1.0 reads no index above it, so the index stays there
EV_MAX_EVENTS = 32
EV_MAX_GIFTS = 6
EV_MIN_NUMBER = 1024
EV_MAX_NUMBER = 1262
EV_MAX_COUNT = 99
EV_MAX_ITEM = 5999
EV_MAX_FILE = 16384
EV_MAX_DEPTH = 32
EV_MAX_TITLE = 95
EV_MAX_TEXT = 255
EV_MAX_NAME = 95
INT32_MAX = 2147483647

_ID_RE = re.compile(r"^[a-z0-9-]{1,47}$", re.ASCII)
_FILE_RE = re.compile(r"^[a-z0-9-]{1,47}\.json$", re.ASCII)
_DATE_RE = re.compile(r"^([0-9]{4})-([0-9]{2})-([0-9]{2})$", re.ASCII)
_CODE_RE = re.compile(r"^[A-Z0-9]{1,16}$", re.ASCII)
_IGNORED_JSON = {"index.json", "schema.json"}


class _Obj:
    """Preserves raw (key, value) pairs so duplicate known keys are caught while duplicate unknown keys match parse.c."""

    __slots__ = ("pairs",)

    def __init__(self, pairs: list[tuple[str, object]]) -> None:
        self.pairs = pairs


def _reject_constant(val: str) -> None:
    raise ValueError(f"invalid JSON constant: {val}")


def _validate_tree(root: object) -> str | None:
    """Iterative check for nesting depth <= EV_MAX_DEPTH and no lone surrogates anywhere in the JSON document."""
    stack: list[tuple[object, int]] = [(root, 1)]
    while stack:
        node, depth = stack.pop()
        if isinstance(node, _Obj):
            if depth > EV_MAX_DEPTH:
                return "JSON nesting too deep"
            for k, v in node.pairs:
                try:
                    k.encode("utf-8")
                except UnicodeEncodeError:
                    return "invalid surrogate in string"
                if isinstance(v, (_Obj, list)):
                    stack.append((v, depth + 1))
                elif isinstance(v, str):
                    try:
                        v.encode("utf-8")
                    except UnicodeEncodeError:
                        return "invalid surrogate in string"
        elif isinstance(node, list):
            if depth > EV_MAX_DEPTH:
                return "JSON nesting too deep"
            for item in node:
                if isinstance(item, (_Obj, list)):
                    stack.append((item, depth + 1))
                elif isinstance(item, str):
                    try:
                        item.encode("utf-8")
                    except UnicodeEncodeError:
                        return "invalid surrogate in string"
        elif isinstance(node, str):
            try:
                node.encode("utf-8")
            except UnicodeEncodeError:
                return "invalid surrogate in string"
    return None


def _parse_strict_json(raw: bytes) -> tuple[int, _Obj | None, str]:
    """Validate raw bytes as UTF-8 strict JSON object and check top-level 'format' first."""
    if not raw:
        return EV_BAD, None, "empty input"
    if len(raw) > EV_MAX_FILE:
        return EV_BAD, None, "file exceeds maximum size"
    if raw.startswith(b"\xef\xbb\xbf"):
        return EV_BAD, None, "UTF-8 BOM is not allowed"
    try:
        text = raw.decode("utf-8")
    except UnicodeDecodeError:
        return EV_BAD, None, "invalid UTF-8"

    try:
        doc = json.loads(text, object_pairs_hook=_Obj, parse_constant=_reject_constant)
    except RecursionError:
        return EV_BAD, None, "JSON nesting too deep"
    except (json.JSONDecodeError, ValueError) as exc:
        return EV_BAD, None, f"invalid JSON: {exc}"

    if not isinstance(doc, _Obj):
        return EV_BAD, None, "expected top-level object"

    err = _validate_tree(doc)
    if err:
        return EV_BAD, None, err

    seen_fmt = False
    fmt_val: int | None = None
    for k, v in doc.pairs:
        if k == "format":
            if seen_fmt:
                return EV_BAD, None, "duplicate key: format"
            seen_fmt = True
            if type(v) is not int:
                return EV_BAD, None, "expected integer for format"
            if v < 1 or v > INT32_MAX:
                return EV_BAD, None, "format out of range"
            fmt_val = v

    if not seen_fmt or fmt_val is None:
        return EV_BAD, None, "missing format"
    if fmt_val > EV_FORMAT:
        return EV_NEWER, None, f"format {fmt_val} is newer than supported ({EV_FORMAT})"
    return EV_OK, doc, ""


def _check_shown_text(val: object, max_bytes: int, field: str) -> str | None:
    if not isinstance(val, str):
        return f"{field} must be a string"
    for ch in val:
        cp = ord(ch)
        if cp < 0x20 or (0x7F <= cp <= 0x9F):
            return f"control character in {field}"
    encoded = val.encode("utf-8")
    if len(encoded) > max_bytes:
        return f"{field} too long ({len(encoded)} > {max_bytes} bytes)"
    if len(encoded) == 0 or all(ch == " " for ch in val):
        return f"{field} is empty"
    return None


def _parse_date(val: object, field: str) -> tuple[datetime.date | None, str]:
    if not isinstance(val, str):
        return None, f"{field} must be a string"
    m = _DATE_RE.fullmatch(val)
    if not m:
        return None, f"invalid {field} date"
    y, mo, d = int(m.group(1)), int(m.group(2)), int(m.group(3))
    try:
        return datetime.date(y, mo, d), ""
    except ValueError:
        return None, f"invalid {field} date"


def check_index_bytes(raw: bytes) -> tuple[int, list[str] | None, str]:
    rc, doc, why = _parse_strict_json(raw)
    if rc != EV_OK or doc is None:
        return rc, None, why

    seen_events = False
    events_val: object = None
    for k, v in doc.pairs:
        if k == "events":
            if seen_events:
                return EV_BAD, None, "duplicate key: events"
            seen_events = True
            events_val = v

    if not seen_events:
        return EV_BAD, None, "missing events"
    if not isinstance(events_val, list):
        return EV_BAD, None, "events must be an array"
    if len(events_val) > EV_MAX_EVENTS:
        return EV_BAD, None, "too many events in index"

    out: list[str] = []
    seen_names: set[str] = set()
    for item in events_val:
        if not isinstance(item, str) or not _FILE_RE.fullmatch(item):
            return EV_BAD, None, "invalid event filename"
        if item in seen_names:
            return EV_BAD, None, f"duplicate event in index: {item}"
        seen_names.add(item)
        out.append(item)
    return EV_OK, out, ""


def check_event_bytes(raw: bytes, filename: str, *, require_name: bool = True) -> tuple[int, dict | None, str]:
    rc, doc, why = _parse_strict_json(raw)
    if rc != EV_OK or doc is None:
        return rc, None, why

    if not isinstance(filename, str) or not _FILE_RE.fullmatch(filename):
        return EV_BAD, None, "invalid filename"

    known = ("id", "number", "title", "text", "starts", "ends", "gifts")
    optional = ("code", "quiet")
    fields: dict[str, object] = {}
    for k, v in doc.pairs:
        if k in known or k in optional:
            if k in fields:
                return EV_BAD, None, f"duplicate key: {k}"
            fields[k] = v

    for k in known:
        if k not in fields:
            return EV_BAD, None, f"missing {k}"

    ev_id = fields["id"]
    if not isinstance(ev_id, str) or not _ID_RE.fullmatch(ev_id):
        return EV_BAD, None, "invalid id"
    if f"{ev_id}.json" != filename:
        return EV_BAD, None, "id does not match filename"

    number = fields["number"]
    if type(number) is not int or number < EV_MIN_NUMBER or number > EV_MAX_NUMBER:
        return EV_BAD, None, "number out of range"

    err = _check_shown_text(fields["title"], EV_MAX_TITLE, "title")
    if err:
        return EV_BAD, None, err
    if "<" in fields["title"] or ">" in fields["title"]:
        return EV_BAD, None, "title has < or >"
    err = _check_shown_text(fields["text"], EV_MAX_TEXT, "text")
    if err:
        return EV_BAD, None, err

    starts, err = _parse_date(fields["starts"], "starts")
    if err or starts is None:
        return EV_BAD, None, err
    ends, err = _parse_date(fields["ends"], "ends")
    if err or ends is None:
        return EV_BAD, None, err
    if ends < starts:
        return EV_BAD, None, "ends is before starts"

    code = fields.get("code", "")
    if "code" in fields and (not isinstance(code, str) or not _CODE_RE.fullmatch(code)):
        return EV_BAD, None, "invalid code"
    if "quiet" in fields and type(fields["quiet"]) is not bool:
        return EV_BAD, None, "quiet must be true or false"
    if ("code" in fields or "quiet" in fields) and dict(doc.pairs)["format"] < 2:
        return EV_BAD, None, "code and quiet need format 2"

    gifts_val = fields["gifts"]
    if not isinstance(gifts_val, list):
        return EV_BAD, None, "gifts must be an array"
    if len(gifts_val) == 0:
        return EV_BAD, None, "gifts cannot be empty"
    if len(gifts_val) > EV_MAX_GIFTS:
        return EV_BAD, None, "too many gifts"

    gifts_out: list[dict] = []
    for g in gifts_val:
        if not isinstance(g, _Obj):
            return EV_BAD, None, "gift must be an object"
        gfields: dict[str, object] = {}
        for k, v in g.pairs:
            if k in ("item", "count", "name"):
                if k in gfields:
                    return EV_BAD, None, f"duplicate key in gift: {k}"
                gfields[k] = v
        if "item" not in gfields:
            return EV_BAD, None, "gift missing item"
        if "count" not in gfields:
            return EV_BAD, None, "gift missing count"
        item_v = gfields["item"]
        count_v = gfields["count"]
        if type(item_v) is not int or item_v < 1 or item_v > EV_MAX_ITEM:
            return EV_BAD, None, "gift item out of range"
        if type(count_v) is not int or count_v < 1 or count_v > EV_MAX_COUNT:
            return EV_BAD, None, "gift count out of range"
        if "name" in gfields:
            err = _check_shown_text(gfields["name"], EV_MAX_NAME, "gift name")
            if err:
                return EV_BAD, None, err
        elif require_name:
            return EV_BAD, None, "gift missing name"
        gifts_out.append({"item": item_v, "count": count_v, "name": gfields.get("name")})

    return EV_OK, {
        "id": ev_id,
        "number": number,
        "code": code,
        "title": fields["title"],
        "text": fields["text"],
        "starts": starts,
        "ends": ends,
        "gifts": gifts_out,
    }, ""


def check_folder(events_dir: Path, *, today: datetime.date | None = None) -> tuple[list[str], list[str]]:
    errors: list[str] = []
    warnings: list[str] = []
    if today is None:
        today = datetime.date.today()

    if not events_dir.is_dir():
        return [f"events directory not found: {events_dir}"], warnings

    index_path = events_dir / "index.json"
    if not index_path.is_file():
        return [f"missing {index_path}"], warnings

    rc, listed, why = check_index_bytes(index_path.read_bytes())
    if rc != EV_OK or listed is None:
        return [f"index.json: {why}"], warnings

    if json.loads(index_path.read_bytes())["format"] != INDEX_FORMAT:
        errors.append(f"index.json: format must stay {INDEX_FORMAT}")

    listed_set = set(listed)
    disk_json = sorted(p.name for p in events_dir.iterdir() if p.is_file() and p.suffix == ".json" and p.name not in _IGNORED_JSON)

    for fname in disk_json:
        if fname not in listed_set:
            errors.append(f"{fname}: present in events/ but not listed in index.json")

    numbers: dict[int, str] = {}
    codes: dict[str, str] = {}
    for fname in listed:
        fpath = events_dir / fname
        if not fpath.is_file():
            errors.append(f"{fname}: listed in index.json but file does not exist")
            continue
        erc, ev, ewhy = check_event_bytes(fpath.read_bytes(), fname, require_name=True)
        if erc != EV_OK or ev is None:
            errors.append(f"{fname}: {ewhy}")
            continue
        if ev["number"] in numbers:
            errors.append(f"{fname}: number {ev['number']} is already used by {numbers[ev['number']]}")
        numbers.setdefault(ev["number"], fname)
        if ev["code"] and ev["code"] in codes:
            errors.append(f"{fname}: code {ev['code']} is already used by {codes[ev['code']]}")
        codes.setdefault(ev["code"], fname)
        if ev["ends"] < today:
            warnings.append(f"{fname}: event ended on {ev['ends'].isoformat()}")

    schema_path = events_dir / "schema.json"
    if schema_path.is_file():
        try:
            json.loads(schema_path.read_bytes().decode("utf-8"), parse_constant=_reject_constant)
        except Exception as exc:
            errors.append(f"schema.json: invalid JSON: {exc}")

    return errors, warnings


def main(argv: list[str] | None = None) -> int:
    args = sys.argv[1:] if argv is None else argv
    if len(args) > 1:
        print("usage: check_events.py [events_dir]", file=sys.stderr)
        return 1
    root = Path(__file__).resolve().parent.parent
    events_dir = Path(args[0]) if args else root / "events"
    errors, warnings = check_folder(events_dir)
    for w in warnings:
        print(f"warning: {w}", file=sys.stderr)
    for e in errors:
        print(f"error: {e}", file=sys.stderr)
    if errors:
        return 1
    idx = json.loads((events_dir / "index.json").read_bytes().decode("utf-8"))
    n = len(idx.get("events", []))
    w_note = f", {len(warnings)} warning(s)" if warnings else ""
    print(f"events ok ({n} event(s){w_note})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
