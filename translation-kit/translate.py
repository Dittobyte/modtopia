"""The Fan Translation Kit: translate Pokopia's text and share the translation as a Modtopia mod that holds your words and nothing of
the game's.

    python translate.py extract --game <your game files> --from en --out <work folder>
    python translate.py check <work folder>
    python translate.py export <work folder> <folder to share>
    python translate.py build --game <your game files> --work <work folder> --replace es --game-version 2.0.1
                              --id my_translation --name "Pokopia in my language" --out <mods folder>

<your game files>: the folder that holds LD_C0_R.BIN and LI_C0_R.IDX from your own dump, or a RomFS image a Modtopia host made
(RomFS.img). The game keeps its text there as tables of lines, each table in nine languages (ja, en, fr, it, de, es, zh-hant, ko,
zh-hans).

extract writes one file a table into <work folder>/text: "line <TAB> the game's text <TAB> your translation". Fill in the third column.
build takes every table whose lines are all translated and makes a mod of patches (docs/patches.md) that puts it in place of one of the
game's languages; tables you have not finished stay as the game has them. The player then picks that language in the game.

The work folder holds the game's text: it is yours, from your dump, and not for sharing. export writes your translations alone;
"extract --fill <that folder>" puts them back into a fresh work folder.

Python 3.9 or newer, standard library only. MIT."""
import argparse
import hashlib
import pathlib
import re
import struct
import sys
import zlib

LANGS = ["ja", "en", "fr", "it", "de", "es", "zh-hant", "ko", "zh-hans"]
BANK, INDEX = "LD_C0_R.BIN", "LI_C0_R.IDX"
TAG = re.compile(r"<[^<>]*>")
KIT = "1"


# ---------------------------------------------------------------- the game's files: a folder, or a host's RomFS image
class Game:
    def __init__(self, path):
        p = pathlib.Path(path)
        self.where = {}
        if p.is_dir():
            for name in (BANK, INDEX):
                hits = [p / name] if (p / name).is_file() else sorted(p.rglob(name))
                if not hits:
                    sys.exit(f"{p}: no {name} in this folder")
                self.where[name] = (hits[0], 0, hits[0].stat().st_size)
        else:
            with open(p, "rb") as f:
                head = f.read(32)
                if head[:8] != b"DMROMFS1":
                    sys.exit(f"{p}: not a folder with {BANK} and {INDEX}, and not a RomFS image")
                ioff, isz, n = struct.unpack_from("<QQQ", head, 8)
                f.seek(ioff)
                idx = f.read(isz)
            ents = [struct.unpack_from("<QQIHBB", idx, 24 * k) for k in range(n)]
            names = idx[24 * n:]
            for a, b, nm, nl, is_file, _ in ents:   # the two files sit at the image's top
                name = names[nm:nm + nl].decode("utf-8", "replace")
                if is_file and name in (BANK, INDEX) and name not in self.where:
                    self.where[name] = (p, a, b)
            for name in (BANK, INDEX):
                if name not in self.where:
                    sys.exit(f"{p}: no {name} in this image")
        self._bank = open(self.where[BANK][0], "rb")

    def size(self, name):
        return self.where[name][2]

    def read(self, name, off, n):
        path, base, size = self.where[name]
        f = self._bank if name == BANK else open(path, "rb")
        f.seek(base + off)
        data = f.read(max(0, min(n, size - off)))
        if name != BANK:
            f.close()
        return data

    def sha256(self, name):
        h = hashlib.sha256()
        size = self.size(name)
        for off in range(0, size, 1 << 22):
            h.update(self.read(name, off, 1 << 22))
        return h.hexdigest()

    def index(self):
        x = self.read(INDEX, 0, self.size(INDEX))
        return [list(struct.unpack_from("<QQQQ", x, i)) for i in range(0, len(x) - 31, 32)]

    def entry(self, ent):
        off, usize, csize, packed = ent
        if not csize:
            return b""
        raw = self.read(BANK, off, csize)
        return unpack(raw) if packed else raw[:usize]


# ---------------------------------------------------------------- a bank entry's packing: 64 KiB chunks of zlib, each on a 128-byte line
def unpack(raw):
    chunk, n, total = struct.unpack_from("<III", raw, 0)
    sizes = struct.unpack_from("<%dI" % n, raw, 12)
    o = (12 + 4 * n + 0x7F) & ~0x7F
    out = bytearray()
    for s in sizes:
        clen = struct.unpack_from("<I", raw, o)[0]
        out += zlib.decompress(raw[o + 4:o + 4 + clen])
        o = (o + s + 0x7F) & ~0x7F
    return bytes(out[:total])


def pack(data):
    parts = []
    for i in range(0, max(len(data), 1), 0x10000):
        z = zlib.compress(data[i:i + 0x10000], 9)
        parts.append(struct.pack("<I", len(z)) + z)
    out = bytearray(struct.pack("<III", 0x10000, len(parts), len(data)))
    for p in parts:
        out += struct.pack("<I", len(p))
    out += bytes(-len(out) % 0x80)
    for p in parts:
        out += p + bytes(-len(p) % 0x80)
    return bytes(out)


# ---------------------------------------------------------------- a table of lines: a count, 2, zeros to 0x40, then for each line the
# distance from its own 8-byte slot to its text and a number of flags; the texts follow in order, each ended by a zero byte
def parse_table(d):
    """(texts, flags), or None when d is not such a table or would not be rebuilt as it is"""
    if len(d) < 0x48:
        return None
    n, two = struct.unpack_from("<II", d, 0)
    if two != 2 or n == 0 or 0x40 + 8 * n > len(d) or any(d[8:0x40]):
        return None
    texts, flags = [], []
    for i in range(n):
        p = 0x40 + 8 * i
        rel, fl = struct.unpack_from("<II", d, p)
        a = p + rel
        z = d.find(b"\0", a) if a < len(d) else -1
        if z < 0:
            return None
        try:
            texts.append(d[a:z].decode("utf-8"))
        except UnicodeDecodeError:
            return None
        flags.append(fl)
    return (texts, flags) if build_table(texts, flags) == d else None


def build_table(texts, flags):
    n = len(texts)
    out = bytearray(0x40 + 8 * n)
    struct.pack_into("<II", out, 0, n, 2)
    for i, (t, f) in enumerate(zip(texts, flags)):
        p = 0x40 + 8 * i
        struct.pack_into("<II", out, p, len(out) - p, f)
        out += t.encode("utf-8") + b"\0"
    out += bytes(-len(out) % 8)
    return bytes(out)


def plain(texts):
    return "".join(TAG.sub("", t) for t in texts)


def looks_like_languages(tables):
    """nine tables in the game's order of languages: the second is in Latin letters, and the first or eighth is not"""
    en = plain(tables[1][0])
    if not en.strip():
        return all(not plain(t[0]).strip() for t in tables)   # an empty set: nothing to translate, and nothing against it
    latin = sum(ord(c) < 0x250 for c in en) / len(en)
    far = any(ord(c) >= 0x3000 for c in plain(tables[0][0]) + plain(tables[7][0]))
    return latin > 0.9 and (far or plain(tables[0][0]) == en)


def find_sets(game, index, say=None):
    """the bank entries where a table's nine languages start, with the tables: {first entry: [(texts, flags) x 9]}"""
    tables = {}
    for i, ent in enumerate(index):
        if ent[2] and ent[1] >= 0x48:
            try:
                t = parse_table(game.entry(ent))
            except (zlib.error, struct.error):
                t = None
            if t:
                tables[i] = t
        if say and i % 2000 == 0:
            say(f"  reading the game's data: {i} of {len(index)}")
    sets = {}
    i = 0
    last = len(index) - 8
    while i < last:
        run = [tables.get(i + k) for k in range(9)]
        if all(run) and len({len(t[0]) for t in run}) == 1 and looks_like_languages(run):
            sets[i] = run
            i += 9
        else:
            i += 1
    return sets


# ---------------------------------------------------------------- the work files
def esc(s):
    return s.replace("\\", "\\\\").replace("\n", "\\n").replace("\r", "\\r").replace("\t", "\\t")


def unesc(s):
    out, i = [], 0
    while i < len(s):
        c = s[i]
        if c == "\\" and i + 1 < len(s):
            out.append({"n": "\n", "r": "\r", "t": "\t", "\\": "\\"}.get(s[i + 1], "\\" + s[i + 1]))
            i += 2
        else:
            out.append(c)
            i += 1
    return "".join(out)


EMPTY = "\\e"   # a translation that is empty on purpose


def read_work(path, columns):
    """{line: cell} of the last column (the translation) of a work file (3 columns) or an exported file (2 columns)"""
    out = {}
    for raw in pathlib.Path(path).read_text(encoding="utf-8").split("\n"):
        if not raw or raw.startswith("#"):
            continue
        cells = raw.rstrip("\r").split("\t")
        if len(cells) < columns or not cells[0].isdigit():
            sys.exit(f"{path}: a line that is not {columns} columns starting with a line number: {raw[:60]!r}")
        if cells[columns - 1] != "":
            out[int(cells[0])] = cells[columns - 1]
    return out


def read_sources(path):
    out = {}
    for raw in pathlib.Path(path).read_text(encoding="utf-8").split("\n"):
        if raw and not raw.startswith("#"):
            cells = raw.rstrip("\r").split("\t")
            out[int(cells[0])] = unesc(cells[1])
    return out


def settings(work):
    p = pathlib.Path(work) / "translation.toml"
    if not p.is_file():
        sys.exit(f"{work}: not a work folder (no translation.toml); make one with extract")
    out = {}
    for line in p.read_text(encoding="utf-8").split("\n"):
        m = re.match(r'(\w+) = "(.*)"$', line.strip())
        if m:
            out[m.group(1)] = m.group(2)
    return out


def tags_differ(source, translation):
    return sorted(TAG.findall(source)) != sorted(TAG.findall(translation))


# ---------------------------------------------------------------- the commands
def cmd_extract(a):
    if a.source not in LANGS:
        sys.exit(f"--from is one of: {', '.join(LANGS)}")
    game = Game(a.game)
    out = pathlib.Path(a.out)
    if (out / "text").exists() and any((out / "text").iterdir()):
        sys.exit(f"{out}/text is not empty: extract makes a fresh work folder (keep your work with export first, then --fill it)")
    sets = find_sets(game, game.index(), print)
    (out / "text").mkdir(parents=True, exist_ok=True)
    slot = LANGS.index(a.source)
    fill = pathlib.Path(a.fill) if a.fill else None
    files = lines = filled = 0
    for first, run in sorted(sets.items()):
        texts = run[slot][0]
        if not any(texts):
            continue
        have = read_work(fill / f"{first:05d}.tsv", 2) if fill and (fill / f"{first:05d}.tsv").is_file() else {}
        rows = [f"# Pokopia's text, table {first} ({a.source}). line <TAB> the game's text (leave it) <TAB> your translation.",
                "# \\n is a new line inside a text. Keep every <...> code of the game's text in yours. \\e means: empty on purpose."]
        for i, t in enumerate(texts):
            if t:
                rows.append(f"{i}\t{esc(t)}\t{have.get(i, '')}")
                lines += 1
                filled += i in have
        (out / "text" / f"{first:05d}.tsv").write_text("\n".join(rows) + "\n", encoding="utf-8", newline="\n")
        files += 1
    (out / "translation.toml").write_text(
        "# A Fan Translation Kit work folder. It holds the game's text: do not share it (export your translations instead).\n"
        f'kit = "{KIT}"\nsource = "{a.source}"\nbank_sha256 = "{game.sha256(BANK)}"\nindex_sha256 = "{game.sha256(INDEX)}"\n',
        encoding="utf-8", newline="\n")
    print(f"{files} tables, {lines} lines of {a.source} text in {out / 'text'}" + (f"; {filled} translations filled in" if fill else ""))
    return 0


def progress(work):
    """[(table, lines, translated, [lines whose codes differ])] of a work folder"""
    out = []
    for p in sorted((pathlib.Path(work) / "text").glob("*.tsv")):
        src = read_sources(p)
        tr = read_work(p, 3)
        odd = [i for i, t in tr.items() if i in src and t != EMPTY and tags_differ(src[i], unesc(t))]
        out.append((int(p.stem), len(src), sum(i in tr for i in src), odd))
    return out


def cmd_check(a):
    settings(a.work)
    rows = progress(a.work)
    done = [r for r in rows if r[1] == r[2]]
    for table, n, have, odd in rows:
        if have and have < n:
            print(f"table {table:05d}: {have} of {n} lines")
        for i in odd:
            print(f"table {table:05d} line {i}: the <...> codes are not the same as in the game's text")
    total, got = sum(r[1] for r in rows), sum(r[2] for r in rows)
    print(f"{got} of {total} lines translated; {len(done)} of {len(rows)} tables are complete (only complete tables go into a mod)")
    return 0


def cmd_export(a):
    settings(a.work)
    out = pathlib.Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    files = lines = 0
    for p in sorted((pathlib.Path(a.work) / "text").glob("*.tsv")):
        tr = read_work(p, 3)
        if not tr:
            continue
        rows = [f"# A translation of Pokopia's text, table {int(p.stem)}: line <TAB> translation. Made with Modtopia's Fan Translation Kit."]
        rows += [f"{i}\t{t}" for i, t in sorted(tr.items())]
        (out / p.name).write_text("\n".join(rows) + "\n", encoding="utf-8", newline="\n")
        files += 1
        lines += len(tr)
    print(f"{lines} translated lines of {files} tables in {out} (your words only: this folder can be shared)")
    return 0


def varint(v):
    out = bytearray()
    while True:
        b = v & 0x7F
        v >>= 7
        out.append(b | (0x80 if v else 0))
        if not v:
            return bytes(out)


def patch_block(size):
    b = 32
    while size // b > (1 << 21) and b < (1 << 20):
        b <<= 1
    return b


def write_patch(path, src_size, src_sha, dst_size, dst_sha, ops):
    """MTPATCH1 (docs/patches.md): ops are ("copy", offset, length), ("add", bytes) or ("fill", length, byte)"""
    out = bytearray(b"MTPATCH1" + struct.pack("<QQ", src_size, dst_size) + bytes.fromhex(src_sha) + bytes.fromhex(dst_sha) + struct.pack("<II", patch_block(src_size), 0))
    for op in ops:
        if op[0] == "copy" and op[2]:
            out += b"\x01" + varint(op[1]) + varint(op[2])
        elif op[0] == "add" and op[1]:
            out += b"\x02" + varint(len(op[1])) + op[1]
        elif op[0] == "fill" and op[1]:
            out += b"\x03" + varint(op[1]) + bytes([op[2]])
    out += b"\x00"
    pathlib.Path(path).parent.mkdir(parents=True, exist_ok=True)
    pathlib.Path(path).write_bytes(out)
    return len(out)


def cmd_build(a):
    if a.replace not in LANGS:
        sys.exit(f"--replace is one of: {', '.join(LANGS)}")
    if not re.fullmatch(r"[a-z][a-z0-9_]{1,63}", a.id):
        sys.exit("--id: 2 to 64 lowercase letters, digits or _, starting with a letter")
    if not re.fullmatch(r"\d+\.\d+\.\d+", a.version) or not re.fullmatch(r"[0-9.]+", a.game_version):
        sys.exit("--version is like 1.0.0, --game-version like 2.0.1")
    conf = settings(a.work)
    game = Game(a.game)
    bank_sha, index_sha = game.sha256(BANK), game.sha256(INDEX)
    if (bank_sha, index_sha) != (conf.get("bank_sha256"), conf.get("index_sha256")):
        sys.exit("these game files are not the ones the work folder was made from (another game version?): extract again with --fill")
    source, target = LANGS.index(conf["source"]), LANGS.index(a.replace)
    index = game.index()
    sets = find_sets(game, index, print)
    rows = {r[0]: r for r in progress(a.work)}
    bank_size = game.size(BANK)
    start = (bank_size + 0xFF) & ~0xFF   # entries start on 256-byte lines
    added = bytearray()
    new_index = [list(e) for e in index]
    tables = lines = 0
    skipped = []
    for first, run in sorted(sets.items()):
        r = rows.get(first)
        if not r or not r[2]:
            continue
        if r[1] != r[2]:
            skipped.append(first)
            continue
        tr = read_work(pathlib.Path(a.work) / "text" / f"{first:05d}.tsv", 3)
        src_texts, src_flags = run[source]
        texts = []
        for i, t in enumerate(src_texts):
            if not t:
                texts.append("")
            else:
                texts.append("" if tr[i] == EMPTY else unesc(tr[i]))
                lines += 1
        packed = pack(build_table(texts, src_flags))
        added += bytes(-len(added) % 0x100)
        new_index[first + target] = [start + len(added), len(build_table(texts, src_flags)), len(packed), 1]
        added += packed
        tables += 1
    if not tables:
        sys.exit("no table is complete yet: nothing to build (check shows how far each one is)")
    out = pathlib.Path(a.out) / a.id
    # the bank: all of the player's own, then the new tables
    h = hashlib.sha256()
    for off in range(0, bank_size, 1 << 22):
        h.update(game.read(BANK, off, 1 << 22))
    gap = start - bank_size
    h.update(bytes(gap) + added)
    n1 = write_patch(out / "patches" / (BANK + ".mtpatch"), bank_size, bank_sha, start + len(added), h.hexdigest(),
                     [("copy", 0, bank_size), ("fill", gap, 0), ("add", bytes(added))])
    # the index: the player's own, with the replaced language's entries pointing at the new tables
    old = game.read(INDEX, 0, game.size(INDEX))
    new = bytearray(old)
    ops, kept = [], 0
    for i, (e, ne) in enumerate(zip(index, new_index)):
        if e != ne:
            struct.pack_into("<QQQQ", new, 32 * i, *ne)
            ops += [("copy", kept, 32 * i - kept), ("add", bytes(new[32 * i:32 * i + 32]))]
            kept = 32 * i + 32
    ops.append(("copy", kept, len(old) - kept))
    n2 = write_patch(out / "patches" / (INDEX + ".mtpatch"), len(old), index_sha, len(new), hashlib.sha256(new).hexdigest(), ops)
    q = lambda s: s.replace("\\", "\\\\").replace('"', '\\"')
    authors = ", ".join('"%s"' % q(x.strip()) for x in a.authors.split(",") if x.strip())
    about = a.description or "A translation of the game's text. It takes the place of the game's %s text: choose that language in the game." % a.replace
    (out / "mod.toml").write_text(
        'id = "%s"\nname = "%s"\nversion = "%s"\nauthors = [%s]\ndescription = "%s"\nloader = ">=0.2.0 <1.0.0"\ngame = ["%s"]\naffects = "visual"\n'
        % (a.id, q(a.name), a.version, authors, q(about), a.game_version), encoding="utf-8", newline="\n")
    print(f"{out}: {tables} tables ({lines} lines) in place of the game's {a.replace} text; patches of {n1 + n2} bytes")
    if skipped:
        print(f"{len(skipped)} tables are not complete and stay as the game has them: {', '.join(f'{t:05d}' for t in skipped[:12])}{' ...' if len(skipped) > 12 else ''}")
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description="Modtopia's Fan Translation Kit for Pokopia")
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("extract", help="your game's text into a work folder")
    p.add_argument("--game", required=True), p.add_argument("--from", dest="source", default="en"), p.add_argument("--out", required=True)
    p.add_argument("--fill", help="a folder of exported translations to put into the new work folder")
    p = sub.add_parser("check", help="how far the translation is, and lines whose <...> codes differ")
    p.add_argument("work")
    p = sub.add_parser("export", help="your translations alone, for sharing")
    p.add_argument("work"), p.add_argument("out")
    p = sub.add_parser("build", help="a mod from the complete tables")
    p.add_argument("--game", required=True), p.add_argument("--work", required=True), p.add_argument("--replace", required=True)
    p.add_argument("--game-version", required=True), p.add_argument("--id", required=True), p.add_argument("--name", required=True)
    p.add_argument("--version", default="1.0.0"), p.add_argument("--authors", default=""), p.add_argument("--description", default="")
    p.add_argument("--out", required=True)
    a = ap.parse_args(argv)
    return {"extract": cmd_extract, "check": cmd_check, "export": cmd_export, "build": cmd_build}[a.cmd](a)


if __name__ == "__main__":
    sys.exit(main())
