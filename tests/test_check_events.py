#!/usr/bin/env python3
"""Test scripts/check_events.py and verify it agrees with parse.c on the same good/bad/hostile samples."""
from __future__ import annotations

import datetime
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))

import check_events as ce


def run_c_checker(exe: str, kind: str, raw: bytes, filename: str | None = None) -> int:
    with tempfile.NamedTemporaryFile(delete=False) as tf:
        tf.write(raw)
        tmp_path = tf.name
    try:
        cmd = [exe, "--check-index", tmp_path] if kind == "index" else [exe, "--check-event", filename or "", tmp_path]
        res = subprocess.run(cmd, capture_output=True, text=True)
        if res.returncode == 0:
            return ce.EV_OK
        if res.returncode == 2:
            return ce.EV_NEWER
        if res.returncode == 1:
            return ce.EV_BAD
        raise AssertionError(f"C checker crashed or errored (rc={res.returncode}): {res.stdout} {res.stderr}")
    finally:
        os.unlink(tmp_path)


def test_cross_checker(exe: str) -> int:
    checked = 0

    def ev_json(**overrides) -> bytes:
        base = {
            "format": 1,
            "id": "sample-1",
            "number": 1100,
            "title": "Spring Gift",
            "text": "Enjoy your gift!",
            "starts": "2026-03-01",
            "ends": "2026-03-15",
            "gifts": [{"item": 92, "name": "Star Piece", "count": 3}],
        }
        base.update(overrides)
        return json.dumps(base, ensure_ascii=False).encode("utf-8")

    # Shared index samples: (label, raw_bytes, expected_rc)
    index_samples: list[tuple[str, bytes, int]] = [
        ("empty index", b'{"format": 1, "events": []}', ce.EV_OK),
        ("two events + unknown keys", b'{"format": 1, "events": ["a.json", "b-2.json"], "extra": [1.5, null, true]}', ce.EV_OK),
        ("escaped key format", b'{"\\u0066ormat": 1, "events": ["x.json"]}', ce.EV_OK),
        ("duplicate unknown key", b'{"format": 1, "u": 1, "u": 2, "events": []}', ce.EV_OK),
        ("nesting depth 32 ok", b'{"format":1,"events":[],"d":' + b"[" * 31 + b"]" * 31 + b"}", ce.EV_OK),
        ("nesting depth 33 bad", b'{"format":1,"events":[],"d":' + b"[" * 32 + b"]" * 32 + b"}", ce.EV_BAD),
        ("newer format 3", b'{"future": {"x": 1.25}, "format": 3}', ce.EV_NEWER),
        ("newer format with broken json", b'{"format": 3, "x":', ce.EV_BAD),
        ("newer format duplicated", b'{"format": 3, "format": 3}', ce.EV_BAD),
        ("empty input", b"", ce.EV_BAD),
        ("utf8 bom", b'\xef\xbb\xbf{"format": 1, "events": []}', ce.EV_BAD),
        ("trailing garbage", b'{"format": 1, "events": []} junk', ce.EV_BAD),
        ("format 0", b'{"format": 0, "events": []}', ce.EV_BAD),
        ("format float", b'{"format": 1.0, "events": []}', ce.EV_BAD),
        ("format exp", b'{"format": 1e0, "events": []}', ce.EV_BAD),
        ("format bool", b'{"format": true, "events": []}', ce.EV_BAD),
        ("format overflow", b'{"format": 99999999999999999999, "events": []}', ce.EV_BAD),
        ("dup format", b'{"format": 1, "format": 1, "events": []}', ce.EV_BAD),
        ("dup events", b'{"format": 1, "events": [], "events": []}', ce.EV_BAD),
        ("missing events", b'{"format": 1}', ce.EV_BAD),
        ("duplicate filename", b'{"format": 1, "events": ["a.json", "a.json"]}', ce.EV_BAD),
        ("path traversal", b'{"format": 1, "events": ["../a.json"]}', ce.EV_BAD),
        ("uppercase name", b'{"format": 1, "events": ["A.json"]}', ce.EV_BAD),
        ("33 events", json.dumps({"format": 1, "events": [f"e-{i:02d}.json" for i in range(33)]}).encode(), ce.EV_BAD),
        ("NaN constant", b'{"format": 1, "events": [], "x": NaN}', ce.EV_BAD),
        ("Infinity constant", b'{"format": 1, "events": [], "x": Infinity}', ce.EV_BAD),
        ("lone surrogate in unknown", b'{"format": 1, "events": [], "x": "\\uD800"}', ce.EV_BAD),
        ("invalid utf8", b'{"format": 1, "events": [], "x": "\xff"}', ce.EV_BAD),
        ("over EV_MAX_FILE", b'{"format": 1, "events": []}' + b" " * ce.EV_MAX_FILE, ce.EV_BAD),
    ]

    for label, raw, expected in index_samples:
        py_rc, _, py_why = ce.check_index_bytes(raw)
        c_rc = run_c_checker(exe, "index", raw)
        assert py_rc == expected, f"index [{label}]: python got {py_rc} ({py_why}), expected {expected}"
        assert c_rc == expected, f"index [{label}]: C got {c_rc}, expected {expected}"
        assert py_rc == c_rc, f"index [{label}]: python ({py_rc}) != C ({c_rc})"
        checked += 1

    # Shared event samples (all valid ones include "name" so both checkers agree)
    event_samples: list[tuple[str, str, bytes, int]] = [
        ("basic valid", "sample-1.json", ev_json(), ce.EV_OK),
        ("surrogate pair + unicode", "sample-1.json",
         b'{"format":1,"id":"sample-1","number":1100,"title":"Party \\uD83C\\uDF89 Caf\\u00e9","text":"\\u3042\\u308a\\u304c\\u3068\\u3046",'
         b'"starts":"2024-02-29","ends":"2024-02-29","gifts":[{"item":1,"name":"A","count":1},{"item":5999,"name":"B","count":99}]}',
         ce.EV_OK),
        ("leap year 2000", "sample-1.json", ev_json(starts="2000-02-29", ends="2000-02-29"), ce.EV_OK),
        ("max title 95B & text 255B", "sample-1.json", ev_json(title="T" * 95, text="X" * 255), ce.EV_OK),
        ("newer format 3", "sample-1.json", b'{"quests": [1, 2], "format": 3}', ce.EV_NEWER),
        ("id mismatch", "other.json", ev_json(), ce.EV_BAD),
        ("ends before starts", "sample-1.json", ev_json(starts="2026-05-02", ends="2026-05-01"), ce.EV_BAD),
        ("non-leap 2026-02-29", "sample-1.json", ev_json(starts="2026-02-29", ends="2026-03-01"), ce.EV_BAD),
        ("non-leap 1900-02-29", "sample-1.json", ev_json(starts="1900-02-29", ends="1900-03-01"), ce.EV_BAD),
        ("non-leap 2100-02-29", "sample-1.json", ev_json(starts="2100-02-29", ends="2100-03-01"), ce.EV_BAD),
        ("april 31", "sample-1.json", ev_json(starts="2026-04-31", ends="2026-05-01"), ce.EV_BAD),
        ("title 96B too long", "sample-1.json", ev_json(title="T" * 96), ce.EV_BAD),
        ("title 96B multibyte too long", "sample-1.json", ev_json(title="\u00e9" * 48), ce.EV_BAD),
        ("text 256B too long", "sample-1.json", ev_json(text="X" * 256), ce.EV_BAD),
        ("empty title", "sample-1.json", ev_json(title=""), ce.EV_BAD),
        ("spaces title", "sample-1.json", ev_json(title="   "), ce.EV_BAD),
        ("newline in text", "sample-1.json", ev_json(text="line1\nline2"), ce.EV_BAD),
        ("command in title", "sample-1.json", ev_json(title="a<b"), ce.EV_BAD),
        ("number highest", "sample-1.json", ev_json(number=1262), ce.EV_OK),
        ("number too high", "sample-1.json", ev_json(number=1263), ce.EV_BAD),
        ("number too low", "sample-1.json", ev_json(number=1023), ce.EV_BAD),
        ("7 gifts", "sample-1.json", ev_json(gifts=[{"item": 1, "name": "N", "count": 1}] * 7), ce.EV_BAD),
        ("tab in title", "sample-1.json", ev_json(title="a\tb"), ce.EV_BAD),
        ("nul in title", "sample-1.json", b'{"format":1,"id":"sample-1","number":1100,"title":"a\\u0000b","text":"ok","starts":"2026-01-01","ends":"2026-01-01","gifts":[{"item":1,"name":"N","count":1}]}', ce.EV_BAD),
        ("del in text", "sample-1.json", ev_json(text="a\x7fb"), ce.EV_BAD),
        ("c1 control in title", "sample-1.json", ev_json(title="a\u0085b"), ce.EV_BAD),
        ("empty gifts", "sample-1.json", ev_json(gifts=[]), ce.EV_BAD),
        ("9 gifts", "sample-1.json", ev_json(gifts=[{"item": 1, "name": "N", "count": 1}] * 9), ce.EV_BAD),
        ("item 0", "sample-1.json", ev_json(gifts=[{"item": 0, "name": "N", "count": 1}]), ce.EV_BAD),
        ("item 6000", "sample-1.json", ev_json(gifts=[{"item": 6000, "name": "N", "count": 1}]), ce.EV_BAD),
        ("item float", "sample-1.json", b'{"format":1,"id":"sample-1","number":1100,"title":"T","text":"X","starts":"2026-01-01","ends":"2026-01-01","gifts":[{"item":1.0,"name":"N","count":1}]}', ce.EV_BAD),
        ("count 0", "sample-1.json", ev_json(gifts=[{"item": 1, "name": "N", "count": 0}]), ce.EV_BAD),
        ("count 100", "sample-1.json", ev_json(gifts=[{"item": 1, "name": "N", "count": 100}]), ce.EV_BAD),
        ("code", "sample-1.json", b'{"format":2,"id":"sample-1","code":"AB12","number":1100,"title":"T","text":"X","starts":"2026-01-01","ends":"2026-01-01","gifts":[{"item":1,"name":"N","count":1}]}', ce.EV_OK),
        ("quiet", "sample-1.json", b'{"format":2,"id":"sample-1","quiet":true,"number":1100,"title":"T","text":"X","starts":"2026-01-01","ends":"2026-01-01","gifts":[{"item":1,"name":"N","count":1}]}', ce.EV_OK),
        ("code in format 1", "sample-1.json", b'{"format":1,"id":"sample-1","code":"AB12","number":1100,"title":"T","text":"X","starts":"2026-01-01","ends":"2026-01-01","gifts":[{"item":1,"name":"N","count":1}]}', ce.EV_BAD),
        ("quiet in format 1", "sample-1.json", b'{"format":1,"id":"sample-1","quiet":false,"number":1100,"title":"T","text":"X","starts":"2026-01-01","ends":"2026-01-01","gifts":[{"item":1,"name":"N","count":1}]}', ce.EV_BAD),
        ("code lower case", "sample-1.json", b'{"format":2,"id":"sample-1","code":"ab","number":1100,"title":"T","text":"X","starts":"2026-01-01","ends":"2026-01-01","gifts":[{"item":1,"name":"N","count":1}]}', ce.EV_BAD),
        ("code too long", "sample-1.json", b'{"format":2,"id":"sample-1","code":"ABCDEFGH123456789","number":1100,"title":"T","text":"X","starts":"2026-01-01","ends":"2026-01-01","gifts":[{"item":1,"name":"N","count":1}]}', ce.EV_BAD),
        ("code empty", "sample-1.json", b'{"format":2,"id":"sample-1","code":"","number":1100,"title":"T","text":"X","starts":"2026-01-01","ends":"2026-01-01","gifts":[{"item":1,"name":"N","count":1}]}', ce.EV_BAD),
        ("code twice", "sample-1.json", b'{"format":2,"id":"sample-1","code":"A","code":"A","number":1100,"title":"T","text":"X","starts":"2026-01-01","ends":"2026-01-01","gifts":[{"item":1,"name":"N","count":1}]}', ce.EV_BAD),
        ("quiet number", "sample-1.json", b'{"format":2,"id":"sample-1","quiet":1,"number":1100,"title":"T","text":"X","starts":"2026-01-01","ends":"2026-01-01","gifts":[{"item":1,"name":"N","count":1}]}', ce.EV_BAD),
        ("dup title key", "sample-1.json", b'{"format":1,"id":"sample-1","number":1100,"title":"A","title":"B","text":"X","starts":"2026-01-01","ends":"2026-01-01","gifts":[{"item":1,"name":"N","count":1}]}', ce.EV_BAD),
        ("dup gift item key", "sample-1.json", b'{"format":1,"id":"sample-1","number":1100,"title":"A","text":"X","starts":"2026-01-01","ends":"2026-01-01","gifts":[{"item":1,"item":2,"name":"N","count":1}]}', ce.EV_BAD),
        ("bad gift name ctrl", "sample-1.json", ev_json(gifts=[{"item": 1, "name": "A\x07B", "count": 1}]), ce.EV_BAD),
        ("lone high surrogate", "sample-1.json", b'{"format":1,"id":"sample-1","number":1100,"title":"\\uD800","text":"X","starts":"2026-01-01","ends":"2026-01-01","gifts":[{"item":1,"name":"N","count":1}]}', ce.EV_BAD),
        ("lone low surrogate", "sample-1.json", b'{"format":1,"id":"sample-1","number":1100,"title":"\\uDC00","text":"X","starts":"2026-01-01","ends":"2026-01-01","gifts":[{"item":1,"name":"N","count":1}]}', ce.EV_BAD),
        ("gift nesting 32 ok", "sample-1.json", b'{"format":1,"id":"sample-1","number":1100,"title":"T","text":"X","starts":"2026-01-01","ends":"2026-01-01","gifts":[{"item":1,"name":"N","count":1,"u":' + b"[" * 29 + b"]" * 29 + b'}]}', ce.EV_OK),
        ("gift nesting 33 bad", "sample-1.json", b'{"format":1,"id":"sample-1","number":1100,"title":"T","text":"X","starts":"2026-01-01","ends":"2026-01-01","gifts":[{"item":1,"name":"N","count":1,"u":' + b"[" * 30 + b"]" * 30 + b'}]}', ce.EV_BAD),
    ]

    for label, fname, raw, expected in event_samples:
        py_rc, _, py_why = ce.check_event_bytes(raw, fname, require_name=True)
        c_rc = run_c_checker(exe, "event", raw, fname)
        assert py_rc == expected, f"event [{label}]: python got {py_rc} ({py_why}), expected {expected}"
        assert c_rc == expected, f"event [{label}]: C got {c_rc}, expected {expected}"
        assert py_rc == c_rc, f"event [{label}]: python ({py_rc}) != C ({c_rc})"
        checked += 1

    # Intentional difference: gift "name" is optional to parse.c, required by check_events.py
    no_name = b'{"format":1,"id":"sample-1","number":1100,"title":"T","text":"X","starts":"2026-01-01","ends":"2026-01-01","gifts":[{"item":1,"count":1}]}'
    assert run_c_checker(exe, "event", no_name, "sample-1.json") == ce.EV_OK
    assert ce.check_event_bytes(no_name, "sample-1.json", require_name=False)[0] == ce.EV_OK
    assert ce.check_event_bytes(no_name, "sample-1.json", require_name=True)[0] == ce.EV_BAD
    checked += 1

    return checked


def test_folder_checker() -> None:
    # 1. Repo's own events/ folder passes cleanly
    res = subprocess.run([sys.executable, "-I", str(ROOT / "scripts" / "check_events.py")], capture_output=True, text=True)
    assert res.returncode == 0, f"repo events/ failed: {res.stdout}\n{res.stderr}"

    with tempfile.TemporaryDirectory() as td:
        d = Path(td)
        # Valid active event + schema.json + README.md
        (d / "schema.json").write_text('{"type": "object"}', encoding="utf-8")
        (d / "README.md").write_text("# readme\n", encoding="utf-8")
        (d / "index.json").write_text(json.dumps({"format": 1, "events": ["active.json"]}), encoding="utf-8")
        (d / "active.json").write_text(json.dumps({
            "format": 1, "id": "active", "number": 1106, "title": "Active", "text": "Gift!",
            "starts": "2026-01-01", "ends": "2099-12-31",
            "gifts": [{"item": 92, "name": "Star Piece", "count": 3}],
        }), encoding="utf-8")
        errs, warns = ce.check_folder(d, today=datetime.date(2026, 6, 1))
        assert not errs and not warns, f"unexpected: {errs} {warns}"

        # Ended event: warning only, exit code 0
        (d / "index.json").write_text(json.dumps({"format": 1, "events": ["ended.json"]}), encoding="utf-8")
        (d / "active.json").unlink()
        (d / "ended.json").write_text(json.dumps({
            "format": 1, "id": "ended", "number": 1105, "title": "Past", "text": "Old gift",
            "starts": "2020-01-01", "ends": "2020-01-10",
            "gifts": [{"item": 1, "name": "Potion", "count": 1}],
        }), encoding="utf-8")
        errs, warns = ce.check_folder(d, today=datetime.date(2026, 6, 1))
        assert not errs and len(warns) == 1, f"expected 1 warning: {errs} {warns}"
        cli = subprocess.run([sys.executable, "-I", str(ROOT / "scripts" / "check_events.py"), str(d)], capture_output=True, text=True)
        assert cli.returncode == 0 and "warning:" in cli.stderr

        # The same code twice, and an index that mod 0.1.0 would not read -> errors
        with tempfile.TemporaryDirectory() as td2:
            c = Path(td2)
            for i, name in enumerate(("one", "two")):
                (c / f"{name}.json").write_text(json.dumps({
                    "format": 2, "id": name, "number": 1110 + i, "code": "SAME", "title": "T", "text": "X",
                    "starts": "2026-01-01", "ends": "2099-12-31", "gifts": [{"item": 1, "name": "N", "count": 1}],
                }), encoding="utf-8")
            (c / "index.json").write_text(json.dumps({"format": 2, "events": ["one.json", "two.json"]}), encoding="utf-8")
            errs, _ = ce.check_folder(c, today=datetime.date(2026, 6, 1))
            assert len(errs) == 2 and "format must stay" in errs[0] and "SAME" in errs[1], f"unexpected: {errs}"

        # Unlisted file in folder -> error
        (d / "stray.json").write_text("{}", encoding="utf-8")
        errs, _ = ce.check_folder(d, today=datetime.date(2026, 6, 1))
        assert any("stray.json" in e for e in errs), f"expected stray error: {errs}"
        (d / "stray.json").unlink()

        # Listed file missing on disk -> error
        (d / "index.json").write_text(json.dumps({"format": 1, "events": ["ended.json", "ghost.json"]}), encoding="utf-8")
        errs, _ = ce.check_folder(d, today=datetime.date(2026, 6, 1))
        assert any("ghost.json" in e for e in errs), f"expected missing error: {errs}"

        # Missing gift name -> error in check_events.py (exit 1)
        (d / "index.json").write_text(json.dumps({"format": 1, "events": ["noname.json"]}), encoding="utf-8")
        (d / "ended.json").unlink()
        (d / "noname.json").write_text(json.dumps({
            "format": 1, "id": "noname", "number": 1106, "title": "No Name", "text": "Gift",
            "starts": "2026-01-01", "ends": "2099-12-31",
            "gifts": [{"item": 1, "count": 1}],
        }), encoding="utf-8")
        cli2 = subprocess.run([sys.executable, "-I", str(ROOT / "scripts" / "check_events.py"), str(d)], capture_output=True, text=True)
        assert cli2.returncode == 1 and "name" in cli2.stderr


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: test_check_events.py <test_recompia_events_exe>", file=sys.stderr)
        return 1
    n = test_cross_checker(sys.argv[1])
    test_folder_checker()
    print(f"check_events cross-check and folder tests passed ({n} shared samples)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
