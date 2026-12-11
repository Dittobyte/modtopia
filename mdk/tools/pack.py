"""Packs a staged mod (mod.toml at its top, bin/<platform>/, assets/, patches/) into <id>-<version>.pkmod, checking the manifest on the way.

    python tools/pack.py <stage folder> [<more stage folders> ...] [--out <folder>]

Several stage folders (one per platform, from CI) are merged: their bin/<platform>/ folders go side by side; everything else must be the same.
Prints the package's sha256: put it in your release notes, so players can check what they downloaded. Python 3.11+, standard library only. MIT."""
import argparse
import hashlib
import pathlib
import re
import sys
import tomllib
import zipfile


KNOWN_TAGS = {
    'gameplay': 'all',
    'camera': 'client',
    'visual': 'client',
    'texture': 'client',
    'model': 'client',
    'audio': 'client',
    'ui': 'client',
    'hud': 'client',
    'time': 'all',
    'weather': 'all',
    'inventory': 'all',
    'economy': 'all',
    'map': 'all',
    'dialogue': 'client',
    'data': 'all',
    'save': 'client',
    'progress': 'client',
    'net': 'client',
    'integration': 'client',
}


def _tag_list(manifest, key, errors):
    if key not in manifest:
        return []
    val = manifest[key]
    if isinstance(val, str):
        items = [val]
    elif isinstance(val, list) and all(isinstance(x, str) for x in val):
        items = val
    else:
        errors.append(f'{key}: must be a string or a list of strings')
        return []
    if any(not x for x in items):
        errors.append(f'{key}: cannot contain an empty tag')
    return items


def check(manifest):
    errors = []
    if not re.fullmatch(r'[a-z][a-z0-9_-]{1,63}', manifest.get('id', '')):
        errors.append('id: 2-64 lowercase letters, digits, _ or -, starting with a letter')
    if not re.fullmatch(r'\d+\.\d+\.\d+(-[0-9A-Za-z.-]+)?(\+[0-9A-Za-z.-]+)?', manifest.get('version', '')):
        errors.append('version: a semantic version like 1.0.0')
    if 'scope' in manifest and manifest['scope'] not in ('all', 'host', 'client'):
        errors.append('scope: "all", "host" or "client"')
    _tag_list(manifest, 'affects', errors)
    _tag_list(manifest, 'tags', errors)
    conflicts = _tag_list(manifest, 'conflicts', errors)
    for c in conflicts:
        if not re.fullmatch(r'[a-z][a-z0-9_-]{1,63}', c):
            errors.append(f"conflicts: names mod ids: '{c}' is not one")
        elif c == manifest.get('id'):
            errors.append('conflicts: the mod conflicts with itself')
    for d in manifest.get('dependencies', []):
        if isinstance(d, dict) and d.get('required', True) and d.get('id') in conflicts:
            errors.append(f"conflicts: the mod both needs and conflicts with {d['id']}")
    for game, points in manifest.get('hooks', {}).items():
        for p in points:
            if '+' in p.get('target', '') and 'word' not in p:
                errors.append(f'hooks.{game}.{p.get("name")}: a module+offset target needs word = 0x...')
            if p.get('kind') not in ('observe', 'take_over', 'replace'):
                errors.append(f'hooks.{game}.{p.get("name")}: kind is observe, take_over or replace')
    return errors


def tag_warnings(manifest):
    aff = _tag_list(manifest, 'affects', [])
    raw_tags = _tag_list(manifest, 'tags', [])
    merged = []
    if len(aff) == 1 and aff[0] in ('gameplay', 'visual', 'local'):
        if not raw_tags:
            merged.append('visual' if aff[0] == 'visual' else 'gameplay')
    else:
        for t in aff:
            if t and t not in merged:
                merged.append(t)
    for t in raw_tags:
        if t and t not in merged:
            merged.append(t)
    return [f"unknown tag '{t}' (kept; update Modtopia for newer tags)" for t in merged if t not in KNOWN_TAGS]


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('stages', nargs='+', type=pathlib.Path)
    ap.add_argument('--out', type=pathlib.Path, default=pathlib.Path('.'))
    a = ap.parse_args()
    manifest = tomllib.loads((a.stages[0] / 'mod.toml').read_text(encoding='utf-8'))
    errors = check(manifest)
    if errors:
        sys.exit('mod.toml:\n  ' + '\n  '.join(errors))
    for w in tag_warnings(manifest):
        print(f'warning: {w}', file=sys.stderr)
    files = {}
    for stage in a.stages:
        for f in sorted(stage.rglob('*')):
            if not f.is_file() or any(part.startswith('.') for part in f.relative_to(stage).parts):
                continue
            rel = f.relative_to(stage).as_posix()
            data = f.read_bytes()
            if rel in files and files[rel] != data and not rel.startswith('bin/'):
                sys.exit(f'{rel} differs between the stage folders')
            files[rel] = data
    if not any(r.startswith(('bin/', 'patches/', manifest.get('data', 'assets') + '/')) for r in files):
        print('note: the package has no code (bin/), no files (assets/) and no patches (patches/)')
    a.out.mkdir(parents=True, exist_ok=True)
    out = a.out / f'{manifest["id"]}-{manifest["version"]}.pkmod'
    with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for rel in sorted(files):
            info = zipfile.ZipInfo(rel, date_time=(1980, 1, 1, 0, 0, 0))   # the same bytes every time
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, files[rel])
    print(f'{out}: {len(files)} files, sha256 {hashlib.sha256(out.read_bytes()).hexdigest()}')


if __name__ == '__main__':
    main()
