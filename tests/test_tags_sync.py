#!/usr/bin/env python3
"""Verify hub/tags.json, core/src/mt_tags.h, mdk/tools/pack.py, and scripts/hub_resolve.py stay in sync."""
import io
import json
import os
import re
import sys
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "scripts"))
sys.path.insert(0, os.path.join(ROOT, "mdk", "tools"))

import hub_resolve
import pack


def parse_mt_tags_h():
    text = open(os.path.join(ROOT, "core", "src", "mt_tags.h"), encoding="utf-8").read()
    scope_map = {"MT_SCOPE_CLIENT": "client", "MT_SCOPE_HOST": "host", "MT_SCOPE_ALL": "all"}
    pairs = re.findall(r'\{\s*"([^"]+)"\s*,\s*(MT_SCOPE_(?:CLIENT|HOST|ALL))\s*\}', text)
    return [(tag, scope_map[sc]) for tag, sc in pairs]


def make_pkmod(mod_toml):
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, "w") as z:
        z.writestr("mod.toml", mod_toml)
    return buf.getvalue()


def main():
    tags_json = json.load(open(os.path.join(ROOT, "hub", "tags.json"), encoding="utf-8"))
    json_pairs = [(t["id"], t["default_scope"]) for t in tags_json["tags"]]
    c_pairs = parse_mt_tags_h()
    assert json_pairs == c_pairs, f"hub/tags.json != core/src/mt_tags.h:\n  {json_pairs}\n  {c_pairs}"

    json_dict = dict(json_pairs)
    assert pack.KNOWN_TAGS == json_dict, f"mdk/tools/pack.py KNOWN_TAGS != hub/tags.json"

    # hub_resolve.py scope + tags + unknown tag warning
    man, _ = hub_resolve.read_package(make_pkmod(
        'id = "t_clock"\nname = "T"\nversion = "1.0.0"\ngame = ["2.0.1"]\n'
        'affects = "gameplay"\nscope = "host"\ntags = ["time", "future_tag"]\n'
    ))
    assert man["_scope"] == "host" and man["_tags"] == ["time", "future_tag"]

    man2, _ = hub_resolve.read_package(make_pkmod(
        'id = "t_snd"\nname = "S"\nversion = "1.0.0"\ngame = ["2.0.1"]\naffects = "audio"\n'
    ))
    assert man2["_scope"] == "client" and man2["_tags"] == ["audio"]

    man3, _ = hub_resolve.read_package(make_pkmod(
        'id = "t_loc"\nname = "L"\nversion = "1.0.0"\ngame = ["2.0.1"]\naffects = "local"\n'
    ))
    assert man3["_scope"] == "client" and man3["_tags"] == ["gameplay"]

    # mdk/tools/pack.py checks + warnings
    assert pack.check({"id": "ab", "version": "1.0.0", "scope": "host", "tags": ["time", "unknown_tag"]}) == []
    assert pack.check({"id": "ab", "version": "1.0.0", "scope": "bad"}) != []
    assert len(pack.tag_warnings({"tags": ["time", "unknown_tag"]})) == 1

    print(f"tags sync and hub_resolve checks passed ({len(json_pairs)} tags)")


if __name__ == "__main__":
    main()
