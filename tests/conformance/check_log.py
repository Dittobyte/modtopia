"""A host's conformance with the example mods, from the log of one game run (README.md beside this says how to make the run).

    python check_log.py <host log> --game 2.0.1 [--expect expect.toml]

Prints each check as ok or FAIL with what it means, and exits 1 when any failed. Python 3.11+, standard library only. MIT."""
import argparse
import pathlib
import re
import sys
import tomllib

HERE = pathlib.Path(__file__).resolve().parent


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('log', type=pathlib.Path)
    ap.add_argument('--game', required=True, help='the game version the run played: 2.0.1 or 1.0.5')
    ap.add_argument('--expect', type=pathlib.Path, default=HERE / 'expect.toml')
    a = ap.parse_args()
    lines = a.log.read_text(encoding='utf-8', errors='replace').splitlines()
    checks = [c for c in tomllib.loads(a.expect.read_text(encoding='utf-8'))['check'] if c.get('game', a.game) == a.game]
    first = {}   # check id -> the line number of its first match
    failed = 0
    for c in checks:
        if 'absent' in c:
            rx = re.compile(c['absent'])
            hit = next((i for i, l in enumerate(lines) if rx.search(l)), None)
            ok = hit is None
            detail = '' if ok else f' (line {hit + 1}: {lines[hit].strip()[:120]})'
        else:
            rx = re.compile(c['match'])
            hit = next((i for i, l in enumerate(lines) if rx.search(l)), None)
            ok = hit is not None
            detail = '' if ok else ' (no such line)'
            if ok:
                first[c['id']] = hit
                if c.get('after'):
                    before = first.get(c['after'])
                    if before is None or before > hit:
                        ok = False
                        detail = f' (line {hit + 1} comes before {c["after"]})' if before is not None else f' ({c["after"]} did not pass)'
        failed += not ok
        print(f'{"ok  " if ok else "FAIL"} {c["id"]}: {c["what"]}{detail}')
    print(f'{len(checks) - failed} of {len(checks)} checks passed for game {a.game}')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
