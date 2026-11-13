"""The Modtopia installer: Modtopia, the mod loader, into a ported Pokopia game.

    python modtopia_install.py [<game folder>] [--uninstall]

Without a folder it asks for one (a window when Tk is there). It finds which game it is (docs/HOST.md, "Hosts"), checks that its runtime has
Modtopia, then adds a mods folder and a config folder and tells the game's launcher where they are. Nothing of the game itself changes.
--uninstall takes the mods folder out of the launcher's settings again (the mods and their settings stay where they are).

Modtopia ships with the mods in bundled/ (beside this file, or in the repository's top folder): each goes into the mods folder unless a mod with
its id is already there. An older .pkmod of the same mod is replaced; the player's settings for it are kept by its id, so they carry over.

Hosts:
- Pokopia Native: a build folder (version.txt, windows/play.json or linux/play.json). Its runtime has Modtopia from the release that ships it;
  an older build is asked to update first.
- Recompia: needs no installer. Modtopia is part of it, and its launcher sets the mods folder up itself.

Python 3.9 or newer, standard library only. MIT."""
import json
import pathlib
import re
import shutil
import sys
import time
import zipfile

HERE = pathlib.Path(__file__).resolve().parent
MARK = 'modtopia.json'
README = ('Put Modtopia mods here: .pkmod files, mod folders, or LayeredFS folders and zips made for emulators.\n'
          "Start the game from its launcher: it reads this folder each time and, when the mods' hook points change, updates the game first.\n"
          'In the game, F1 > Mods switches them on and off and changes their settings.\n'
          'Mods with code run with your rights, as any program does: only use mods from people you trust.\n')


class Refused(Exception):
    pass


# ---------------------------------------------------------------- the mods Modtopia ships with
def manifest_ids(text):
    """(id, version) from a mod.toml's top-level keys (before its first table); missing ones are ''"""
    head = re.split(r'(?m)^\s*\[', text, maxsplit=1)[0]
    get = lambda k: (re.search(rf'(?m)^\s*{k}\s*=\s*"([^"]*)"', head) or [None, ''])[1]
    return get('id'), get('version')


def mod_identity(p):
    """(id, version) of a .pkmod or a mod folder; None when it is neither"""
    try:
        if p.is_file() and p.suffix == '.pkmod':
            with zipfile.ZipFile(p) as z:
                return manifest_ids(z.read('mod.toml').decode('utf-8'))
        if p.is_dir() and (p / 'mod.toml').is_file():
            return manifest_ids((p / 'mod.toml').read_text(encoding='utf-8'))
    except (OSError, KeyError, UnicodeDecodeError, zipfile.BadZipFile):
        pass
    return None


def version_key(v):
    return tuple(int(n) for n in re.findall(r'\d+', v.split('-')[0].split('+')[0])[:3])


def bundled_dir():
    for d in (HERE / 'bundled', HERE.parent / 'bundled'):
        if d.is_dir():
            return d
    return None


def add_bundled(mods):
    """the bundled mods into the mods folder: (added, replaced) lists of file names"""
    added, replaced, d = [], [], bundled_dir()
    if not d:
        return added, replaced
    have = {}
    for p in mods.iterdir():
        ident = mod_identity(p)
        if ident and ident[0]:
            have.setdefault(ident[0], []).append((p, ident[1]))
    for pkg in sorted(d.glob('*.pkmod')):
        ident = mod_identity(pkg)
        if not ident or not ident[0]:
            continue
        there = have.get(ident[0], [])
        if not there:
            shutil.copy2(pkg, mods / pkg.name)
            added.append(pkg.name)
        elif len(there) == 1 and there[0][0].suffix == '.pkmod' and version_key(there[0][1]) < version_key(ident[1]):
            there[0][0].unlink()
            shutil.copy2(pkg, mods / pkg.name)
            replaced.append(f'{there[0][0].name} -> {pkg.name}')
    return added, replaced


# ---------------------------------------------------------------- Pokopia Native
def pokopia_native(root):
    """(name, the play.json files) when root is a Pokopia Native build folder, else None"""
    cfgs = [p for p in (root / 'windows' / 'play.json', root / 'linux' / 'play.json') if p.is_file()]
    if not cfgs or not (root / 'version.txt').is_file():
        return None
    return 'Pokopia Native', cfgs


def pn_ready(cfgs):
    """Has the runtime beside each play.json Modtopia? (a build made by a Modtopia-aware builder copies the modtopia tool beside nxrt)"""
    for cfg in cfgs:
        rt = cfg.parent / 'runtime' / 'modtopia'
        if not any((rt / n).is_file() for n in ('modtopia.exe', 'modtopia')) or not (rt / 'mappings').is_dir():
            raise Refused(f'this build\'s runtime ({cfg.parent.name}) has no Modtopia yet: update Pokopia Native, use "Update my game" in its builder, '
                          'then run this again')


def pn_install(root, cfgs):
    pn_ready(cfgs)
    for d in ('mods', 'config'):
        (root / d).mkdir(exist_ok=True)
    (root / 'mods' / 'README.txt').write_text(README, encoding='utf-8')
    added, replaced = add_bundled(root / 'mods')
    for n in added:
        print(f'added {n} (it ships with Modtopia)')
    for n in replaced:
        print(f'updated {n}')
    (root / MARK).write_text(json.dumps({'modtopia': 1, 'host': 'pokopia-native', 'mods': 'mods', 'config': 'config',
                                         'installed': time.strftime('%Y-%m-%d %H:%M:%S'), 'by': 'modtopia_install.py'}, indent=1) + '\n', encoding='utf-8')
    for cfg in cfgs:
        c = json.loads(cfg.read_text(encoding='utf-8'))
        c['mods'] = '..\\mods' if cfg.parent.name == 'windows' else '../mods'
        cfg.write_text(json.dumps(c, indent=1) + '\n', encoding='utf-8')


def pn_uninstall(root, cfgs):
    (root / MARK).unlink(missing_ok=True)
    for cfg in cfgs:
        c = json.loads(cfg.read_text(encoding='utf-8'))
        if c.pop('mods', None) is not None:
            cfg.write_text(json.dumps(c, indent=1) + '\n', encoding='utf-8')


HOSTS = [(pokopia_native, pn_install, pn_uninstall)]


def find_host(root):
    for detect, install, uninstall in HOSTS:
        found = detect(root)
        if found:
            return found[0], found[1], install, uninstall
    raise Refused(f'{root} is not a game Modtopia knows: choose a Pokopia Native build folder (it has version.txt and a windows or linux folder)')


def ask_folder():
    try:
        import tkinter
        from tkinter import filedialog
        tk = tkinter.Tk()
        tk.withdraw()
        d = filedialog.askdirectory(title='Your Pokopia Native build folder')
        tk.destroy()
        return d or None
    except Exception:
        return input('Your game folder (a Pokopia Native build folder): ').strip() or None


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    uninstall = '--uninstall' in sys.argv
    if '-h' in sys.argv or '--help' in sys.argv:
        print(__doc__)
        return 0
    folder = args[0] if args else ask_folder()
    if not folder:
        print('no folder chosen')
        return 2
    root = pathlib.Path(folder).expanduser().resolve()
    try:
        name, cfgs, install, remove = find_host(root)
        if uninstall:
            remove(root, cfgs)
            print(f'Modtopia is off for this {name} game: it starts without mods ({root / "mods"} and {root / "config"} are kept).')
        else:
            install(root, cfgs)
            print(f'Modtopia is installed in this {name} game.\nPut mods in {root / "mods"} and start the game from its launcher.')
        return 0
    except Refused as e:
        print(f'Modtopia: {e}', file=sys.stderr)
        return 1


if __name__ == '__main__':
    sys.exit(main())
