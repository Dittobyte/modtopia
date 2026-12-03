"""Tests of the Modtopia installer on stand-in game folders (nothing of a real game). python -m unittest installer/test_install.py. MIT."""
import json
import pathlib
import subprocess
import sys
import tempfile
import unittest
import zipfile

HERE = pathlib.Path(__file__).resolve().parent
TOOL = HERE / 'modtopia_install.py'
FOV = 'field_of_view-1.1.0.pkmod'
ACH = 'community_achievements-0.3.0.pkmod'
SHIPPED = sorted([FOV, ACH])   # every package in bundled/


def run(*args):
    return subprocess.run([sys.executable, '-I', str(TOOL), *map(str, args)], capture_output=True, text=True)


def fake_build(root, aware=True, linux=False):
    game = root / ('linux' if linux else 'windows')
    (game / 'runtime').mkdir(parents=True)
    (root / 'version.txt').write_text('2.0.1\n')
    (game / 'play.json').write_text(json.dumps({'pokopia_native': '1.5.0', 'game_version': '2.0.1', 'save': 'C:/somewhere/save'}))
    if aware:
        (game / 'runtime' / 'modtopia' / 'mappings').mkdir(parents=True)
        (game / 'runtime' / 'modtopia' / ('modtopia' if linux else 'modtopia.exe')).write_text('stand-in')
    return game / 'play.json'


class InstallTest(unittest.TestCase):
    def test_install_and_uninstall(self):
        with tempfile.TemporaryDirectory() as d:
            root = pathlib.Path(d)
            cfg = fake_build(root)
            r = run(root)
            self.assertEqual(r.returncode, 0, r.stderr)
            self.assertTrue((root / 'mods').is_dir() and (root / 'config').is_dir() and (root / 'modtopia.json').is_file())
            c = json.loads(cfg.read_text())
            self.assertEqual(c['mods'], '..\\mods')
            self.assertEqual(c['save'], 'C:/somewhere/save')   # the rest of play.json is as it was
            (root / 'mods' / 'keep.pkmod').write_text('x')
            r = run(root, '--uninstall')
            self.assertEqual(r.returncode, 0, r.stderr)
            self.assertNotIn('mods', json.loads(cfg.read_text()))
            self.assertTrue((root / 'mods' / 'keep.pkmod').is_file())   # the player's mods stay
            self.assertFalse((root / 'modtopia.json').exists())

    def test_linux_build(self):
        with tempfile.TemporaryDirectory() as d:
            root = pathlib.Path(d)
            cfg = fake_build(root, linux=True)
            self.assertEqual(run(root).returncode, 0)
            self.assertEqual(json.loads(cfg.read_text())['mods'], '../mods')

    def test_old_runtime_refused(self):
        with tempfile.TemporaryDirectory() as d:
            root = pathlib.Path(d)
            cfg = fake_build(root, aware=False)
            r = run(root)
            self.assertEqual(r.returncode, 1)
            self.assertIn('update Pokopia Native', r.stderr)
            self.assertNotIn('mods', json.loads(cfg.read_text()))
            self.assertFalse((root / 'mods').exists())

    def test_not_a_game(self):
        with tempfile.TemporaryDirectory() as d:
            r = run(d)
            self.assertEqual(r.returncode, 1)
            self.assertIn('not a game Modtopia knows', r.stderr)

    def test_bundled_mods(self):
        with tempfile.TemporaryDirectory() as d:
            root = pathlib.Path(d)
            fake_build(root)
            r = run(root)
            self.assertEqual(r.returncode, 0, r.stderr)
            for p in SHIPPED:
                self.assertIn(f'added {p}', r.stdout)
                self.assertEqual((root / 'mods' / p).read_bytes(), (HERE.parent / 'bundled' / p).read_bytes())
            r = run(root)   # installing again adds no second copy
            self.assertNotIn('added', r.stdout)
            self.assertEqual(sorted(p.name for p in (root / 'mods').glob('*.pkmod')), SHIPPED)

    def test_older_bundled_replaced(self):
        with tempfile.TemporaryDirectory() as d:
            root = pathlib.Path(d)
            fake_build(root)
            (root / 'mods').mkdir()
            with zipfile.ZipFile(root / 'mods' / 'field_of_view-1.0.0.pkmod', 'w') as z:
                z.writestr('mod.toml', 'id = "field_of_view"\nversion = "1.0.0"\n')
            r = run(root)
            self.assertEqual(r.returncode, 0, r.stderr)
            self.assertIn(f'updated field_of_view-1.0.0.pkmod -> {FOV}', r.stdout)
            self.assertEqual(sorted(p.name for p in (root / 'mods').glob('*.pkmod')), SHIPPED)

    def test_players_own_copy_kept(self):
        with tempfile.TemporaryDirectory() as d:
            root = pathlib.Path(d)
            fake_build(root)
            own = root / 'mods' / 'my-fov'
            own.mkdir(parents=True)
            (own / 'mod.toml').write_text('id = "field_of_view"\nversion = "1.0.0"\n\n[[settings]]\nkey = "on"\n')
            r = run(root)
            self.assertEqual(r.returncode, 0, r.stderr)
            self.assertEqual([p.name for p in (root / 'mods').glob('*.pkmod')], [ACH])   # no second Field of View; the other one still comes
            self.assertTrue((own / 'mod.toml').is_file())


if __name__ == '__main__':
    unittest.main()
