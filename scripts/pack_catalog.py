"""Pack all first-party catalog mods from Windows and Linux CMake staging directories."""
import argparse
import pathlib
import subprocess
import sys
import tomllib
import zipfile

ROOT = pathlib.Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("windows", type=pathlib.Path)
    parser.add_argument("linux", type=pathlib.Path)
    parser.add_argument("--out", type=pathlib.Path, required=True)
    args = parser.parse_args()
    expected = set()
    for path in sorted((ROOT / "catalog").glob("*/mod.toml")):
        mod = tomllib.loads(path.read_text(encoding="utf-8"))
        name = f'{mod["id"]}-{mod["version"]}.pkmod'
        if name in expected:
            sys.exit(f"Duplicate package {name}")
        expected.add(name)
        stages = [base / path.parent.name for base in (args.windows, args.linux)]
        files = {"mod.toml"}
        for folder in ("assets", "patches", "images"):
            files.update(p.relative_to(path.parent).as_posix() for p in (path.parent / folder).rglob("*") if p.is_file())
        for stage in stages:
            for file in files:
                if (stage / file).read_bytes() != (path.parent / file).read_bytes():
                    sys.exit(f"Stale {stage / file}")
        if (path.parent / "src/mod.c").exists():
            for stage, binary in zip(stages, ("bin/windows-x64/mod.dll", "bin/linux-x64/mod.so")):
                if not (stage / binary).is_file():
                    sys.exit(f"Missing {stage / binary}")
                files.add(binary)
        subprocess.run([sys.executable, ROOT / "mdk/tools/pack.py", *stages, "--out", args.out], check=True)
        with zipfile.ZipFile(args.out / name) as package:
            if set(package.namelist()) != files or package.testzip():
                sys.exit(f"Unexpected or missing files in {name}: {set(package.namelist()) ^ files}")
    if expected != {p.name for p in args.out.glob("*.pkmod")}:
        sys.exit("Output directory contains other packages")


if __name__ == "__main__":
    main()
