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


def check(manifest):
    errors = []
    if not re.fullmatch(r'[a-z][a-z0-9_-]{1,63}', manifest.get('id', '')):
        errors.append('id: 2-64 lowercase letters, digits, _ or -, starting with a letter')
    if not re.fullmatch(r'\d+\.\d+\.\d+(-[0-9A-Za-z.-]+)?(\+[0-9A-Za-z.-]+)?', manifest.get('version', '')):
        errors.append('version: a semantic version like 1.0.0')
    if manifest.get('affects', 'gameplay') not in ('gameplay', 'visual'):
        errors.append('affects: "gameplay" or "visual"')
    for game, points in manifest.get('hooks', {}).items():
        for p in points:
            if '+' in p.get('target', '') and 'word' not in p:
                errors.append(f'hooks.{game}.{p.get("name")}: a module+offset target needs word = 0x...')
            if p.get('kind') not in ('observe', 'take_over', 'replace'):
                errors.append(f'hooks.{game}.{p.get("name")}: kind is observe, take_over or replace')
    return errors


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('stages', nargs='+', type=pathlib.Path)
    ap.add_argument('--out', type=pathlib.Path, default=pathlib.Path('.'))
    a = ap.parse_args()
    manifest = tomllib.loads((a.stages[0] / 'mod.toml').read_text(encoding='utf-8'))
    errors = check(manifest)
    if errors:
        sys.exit('mod.toml:\n  ' + '\n  '.join(errors))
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
