#!/usr/bin/env python3
"""Package a Modtopia shared-library or data release archive.

Produces a single-top-folder archive (`modtopia-<tag>/`) containing
`manifest.json`, `mappings/*.toml`, `hub/tags.json`, and optionally the platform
shared library (`modtopia.dll`, `libmodtopia.so`, or `libmodtopia.dylib`).
"""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import re
import shutil
import sys
import tarfile
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
CMAKE_PATH = ROOT / "CMakeLists.txt"
MT_H_PATH = ROOT / "sdk" / "include" / "modtopia" / "modtopia.h"
HOST_H_PATH = ROOT / "sdk" / "include" / "modtopia" / "modtopia_host.h"
MAPPINGS_DIR = ROOT / "mappings"
TAGS_PATH = ROOT / "hub" / "tags.json"

PLATFORM_ARCHIVE_EXT = {
    "windows-x64": "zip",
    "data": "zip",
    "linux-x64": "tar.gz",
    "macos-arm64": "tar.gz",
}


def read_versions() -> tuple[str, str, int]:
    mt_h = MT_H_PATH.read_text(encoding="utf-8")
    host_h = HOST_H_PATH.read_text(encoding="utf-8")
    cmake = CMAKE_PATH.read_text(encoding="utf-8")

    maj = re.search(r"#define\s+MT_API_VERSION_MAJOR\s+(\d+)", mt_h)
    min_ = re.search(r"#define\s+MT_API_VERSION_MINOR\s+(\d+)", mt_h)
    if not maj or not min_:
        raise RuntimeError(f"Could not read MT_API_VERSION from {MT_H_PATH}")
    api_ver = f"{maj.group(1)}.{min_.group(1)}"

    core_m = re.search(r'#define\s+MT_CORE_VERSION\s+"([^"]+)"', host_h)
    if not core_m:
        cm_ver = re.search(r"project\s*\(\s*modtopia\s+VERSION\s+(\d+\.\d+\.\d+)", cmake)
        if not cm_ver:
            raise RuntimeError("Could not read core version from header or CMakeLists.txt")
        core_ver = cm_ver.group(1)
    else:
        core_ver = core_m.group(1)

    abi_m = re.search(r"#define\s+MT_HOST_ABI_VERSION\s+(\d+)u?", host_h)
    host_abi = int(abi_m.group(1)) if abi_m else 1
    return core_ver, api_ver, host_abi


def stage_tree(
    stage_dir: Path,
    *,
    tag: str,
    core_version: str,
    api_version: str,
    host_abi: int,
    platform: str,
    library: Path | None,
) -> Path:
    top = stage_dir / f"modtopia-{tag}"
    maps_out = top / "mappings"
    hub_out = top / "hub"
    maps_out.mkdir(parents=True, exist_ok=True)
    hub_out.mkdir(parents=True, exist_ok=True)

    for toml in sorted(MAPPINGS_DIR.glob("*.toml")):
        data = toml.read_bytes().replace(b"\r\n", b"\n")
        (maps_out / toml.name).write_bytes(data)

    if TAGS_PATH.is_file():
        (hub_out / "tags.json").write_bytes(TAGS_PATH.read_bytes().replace(b"\r\n", b"\n"))

    lib_name: str | None = None
    if library is not None:
        if not library.is_file():
            raise RuntimeError(f"Library not found: {library}")
        lib_name = library.name
        dst = top / lib_name
        shutil.copy2(library, dst)
        if platform != "windows-x64":
            dst.chmod(0o755)

    manifest = {
        "tag": tag,
        "core_version": core_version,
        "api_version": api_version,
        "host_abi": host_abi,
        "platform": platform,
        "library": lib_name,
    }
    (top / "manifest.json").write_bytes((json.dumps(manifest, indent=2) + "\n").encode("utf-8"))
    return top


def write_zip(top: Path, out_path: Path) -> None:
    out_path.parent.mkdir(parents=True, exist_ok=True)
    root = top.parent
    with zipfile.ZipFile(out_path, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
        for item in sorted(top.rglob("*")):
            if item.is_file():
                zf.write(item, item.relative_to(root).as_posix())


def write_tar_gz(top: Path, out_path: Path) -> None:
    out_path.parent.mkdir(parents=True, exist_ok=True)
    root = top.parent
    with tarfile.open(out_path, "w:gz") as tf:
        for item in sorted(top.rglob("*")):
            arc = item.relative_to(root).as_posix()
            tf.add(item, arcname=arc, recursive=False)


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    p = argparse.ArgumentParser(description="Package a Modtopia release archive.")
    p.add_argument("--platform", required=True, choices=sorted(PLATFORM_ARCHIVE_EXT))
    p.add_argument("--library", type=Path, help="Path to compiled shared library (required unless --platform data).")
    p.add_argument("--version", help="Override core_version (default: MT_CORE_VERSION).")
    p.add_argument("--tag", help="Release tag inside manifest.json (default: v<version>).")
    p.add_argument("--out-dir", type=Path, default=ROOT / "dist", help="Output directory (default: dist/).")
    return p.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)
    if args.platform != "data" and args.library is None:
        print("error: --library is required unless --platform data", file=sys.stderr)
        return 1

    core_ver, api_ver, host_abi = read_versions()
    if args.version:
        core_ver = args.version.lstrip("v")
    tag = args.tag or f"v{core_ver}"
    ext = PLATFORM_ARCHIVE_EXT[args.platform]
    out_file = args.out_dir / f"modtopia-{args.platform}.{ext}"

    with tempfile.TemporaryDirectory() as tmp:
        top = stage_tree(
            Path(tmp),
            tag=tag,
            core_version=core_ver,
            api_version=api_ver,
            host_abi=host_abi,
            platform=args.platform,
            library=args.library,
        )
        if ext == "zip":
            write_zip(top, out_file)
        else:
            write_tar_gz(top, out_file)

    print(f"Packaged {out_file} (tag={tag}, core={core_ver}, api={api_ver}, host_abi={host_abi})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
