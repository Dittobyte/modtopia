"""The Fan Translation Kit (translation-kit/translate.py) on a made-up data bank: extract, check, export and fill, build, then the
patches applied by the modtopia tool as a game would, and the result read back. No game files. Usage: <modtopia tool> <work folder>"""
import pathlib
import shutil
import struct
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "translation-kit"))
import translate as T   # noqa: E402

tool, work = str(pathlib.Path(sys.argv[1]).resolve()), pathlib.Path(sys.argv[2]).resolve()
shutil.rmtree(work, ignore_errors=True)
game = work / "game"
game.mkdir(parents=True)


def langs(lines):
    """a table in the nine languages: en as given, the others marked"""
    out = []
    for lang in T.LANGS:
        mark = {"ja": "\u3042", "ko": "\ud55c", "zh-hant": "\u6a39", "zh-hans": "\u6811"}.get(lang, lang + ":")
        out.append(([l and (l if lang == "en" else mark + l) for l in lines], [1 if l else 0 for l in lines]))
    return out


set_a = langs(["", "Water Gun", "<$voice(1,2)>Hello there!<br>How are you?", "Rock Smash"])
set_b = langs(["One", "Two"])
entries = [(b"\x01\x02\x03 not a table" * 9, 0)]
entries += [(T.build_table(*t), 1) for t in set_a]
entries += [(bytes(range(256)) * 300, 1), (b"", 0)]
entries += [(T.build_table(*t), 1) for t in set_b]
bank, index = bytearray(), bytearray()
for data, packed in entries:
    bank += bytes(-len(bank) % 0x100)
    stored = T.pack(data) if packed else data
    index += struct.pack("<QQQQ", len(bank), len(data), len(stored), packed)
    bank += stored
(game / T.BANK).write_bytes(bank)
(game / T.INDEX).write_bytes(index)
A, B = 1, 12   # the bank entries where the two tables start

# the packing and the table format go round
assert T.unpack(T.pack(b"x" * 200000)) == b"x" * 200000
assert T.parse_table(T.build_table(*set_a[1])) == set_a[1]
assert T.parse_table(b"\x01\x02\x03 not a table" * 9) is None

# extract: one file a table, the empty line left out
w = work / "w"
assert T.main(["extract", "--game", str(game), "--from", "en", "--out", str(w)]) == 0
files = sorted(p.name for p in (w / "text").iterdir())
assert files == ["%05d.tsv" % A, "%05d.tsv" % B], files
text = (w / "text" / ("%05d.tsv" % A)).read_text(encoding="utf-8")
assert "1\tWater Gun\t\n" in text and "\n0\t" not in text and "<$voice(1,2)>Hello there!<br>How are you?" in text


def translate(table, lines):
    p = w / "text" / ("%05d.tsv" % table)
    out = []
    for raw in p.read_text(encoding="utf-8").split("\n"):
        cells = raw.split("\t")
        if len(cells) == 3 and int(cells[0]) in lines:
            cells[2] = lines[int(cells[0])]
        out.append("\t".join(cells))
    p.write_text("\n".join(out), encoding="utf-8", newline="\n")


# table A all of it (one line with a new line in it, one empty on purpose), table B half
translate(A, {1: "Pistola de agua", 2: "<$voice(1,2)>Ola!<br>Tudo\\nbem?", 3: "\\e"})
translate(B, {0: "Um"})
assert [(r[0], r[1], r[2], r[3]) for r in T.progress(w)] == [(A, 3, 3, []), (B, 2, 1, [])]
translate(A, {2: "Ola! Tudo bem?"})   # the codes dropped: check says so
assert T.progress(w)[0][3] == [2]
translate(A, {2: "<$voice(1,2)>Ola!<br>Tudo\\nbem?"})

# export holds the translations and none of the game's text; a fresh extract takes them back
shared = work / "shared"
assert T.main(["export", str(w), str(shared)]) == 0
for p in shared.iterdir():
    assert "Water Gun" not in p.read_text(encoding="utf-8") and "Rock Smash" not in p.read_text(encoding="utf-8")
w2 = work / "w2"
assert T.main(["extract", "--game", str(game), "--from", "en", "--out", str(w2), "--fill", str(shared)]) == 0
assert [(r[1], r[2]) for r in T.progress(w2)] == [(3, 3), (2, 1)]

# build: the complete table only, as two patches
mods = work / "mods"
assert T.main(["build", "--game", str(game), "--work", str(w2), "--replace", "es", "--game-version", "2.0.1", "--id", "kit_test",
               "--name", 'A "test" translation', "--authors", "One, Two", "--out", str(mods)]) == 0
mod = mods / "kit_test"
assert 'name = "A \\"test\\" translation"' in (mod / "mod.toml").read_text(encoding="utf-8")
out = subprocess.run([tool, "check", str(mod)], capture_output=True, text=True)
assert out.returncode == 0 and "2 patches" in out.stdout, out.stdout + out.stderr
for part in ((mod / "patches" / (T.BANK + ".mtpatch")).read_bytes(), (mod / "patches" / (T.INDEX + ".mtpatch")).read_bytes()):
    assert b"Water Gun" not in part and b"Rock Smash" not in part   # nothing of the game's text in the mod

# the patches applied as a game would: the es table is the translation, everything else is as it was
patched = work / "patched"
patched.mkdir()
for name in (T.BANK, T.INDEX):
    r = subprocess.run([tool, "patch", str(game / name), str(mod / "patches" / (name + ".mtpatch")), str(patched / name)], capture_output=True, text=True)
    assert r.returncode == 0, r.stdout + r.stderr
g = T.Game(patched)
idx = g.index()
es = T.LANGS.index("es")
assert T.parse_table(g.entry(idx[A + es]))[0] == ["", "Pistola de agua", "<$voice(1,2)>Ola!<br>Tudo\nbem?", ""]
old = T.Game(game)
for i, e in enumerate(old.index()):
    if i != A + es:
        assert g.entry(idx[i]) == old.entry(e), i
assert T.parse_table(g.entry(idx[B + es]))[0] == ["es:One", "es:Two"]

# other game files than the work folder was made from: refused
(game / T.BANK).write_bytes(bank + b"\0" * 256)
try:
    T.main(["build", "--game", str(game), "--work", str(w2), "--replace", "es", "--game-version", "2.0.1", "--id", "kit_test", "--name", "x", "--out", str(mods)])
    raise AssertionError("built from other game files")
except SystemExit as e:
    assert "not the ones" in str(e)
print("translation kit: ok")
