#!/usr/bin/env python3
"""Cut a new Modtopia release from the current state of `main`.

Bumps `CMakeLists.txt` and `sdk/include/modtopia/modtopia_host.h`, commits and
tags `vX.Y.Z`, pushes `main` + the tag to `origin`, creates an initial GitHub
Release (which `.github/workflows/release.yml` populates with platform binaries),
and uploads `modtopia-data.zip` immediately so launcher auto-updates work right away.
"""

from __future__ import annotations

import argparse
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
CMAKE_PATH = ROOT / "CMakeLists.txt"
HOST_H_PATH = ROOT / "sdk" / "include" / "modtopia" / "modtopia_host.h"
PACKAGE_SCRIPT = ROOT / "scripts" / "package_release.py"


def run(cmd: list[str], *, check: bool = True, capture: bool = True) -> subprocess.CompletedProcess:
    res = subprocess.run(cmd, cwd=ROOT, capture_output=capture, text=True)
    if check and res.returncode != 0:
        detail = (res.stderr or res.stdout or "").strip() if capture else ""
        raise RuntimeError(f"Command {' '.join(cmd)} failed ({res.returncode}): {detail}")
    return res


def read_current_version() -> tuple[int, int, int]:
    cmake = CMAKE_PATH.read_text(encoding="utf-8")
    m = re.search(r"project\s*\(\s*modtopia\s+VERSION\s+(\d+)\.(\d+)\.(\d+)", cmake)
    if not m:
        raise RuntimeError(f"Could not find project(modtopia VERSION X.Y.Z) in {CMAKE_PATH}")
    return int(m.group(1)), int(m.group(2)), int(m.group(3))


def bump_version(cur: tuple[int, int, int], kind: str) -> str:
    maj, min_, pat = cur
    if kind == "major":
        return f"{maj + 1}.0.0"
    if kind == "minor":
        return f"{maj}.{min_ + 1}.0"
    return f"{maj}.{min_}.{pat + 1}"


def update_version_files(version: str) -> None:
    cmake_raw = CMAKE_PATH.read_bytes()
    cmake_nl = "\r\n" if b"\r\n" in cmake_raw else "\n"
    cmake = cmake_raw.replace(b"\r\n", b"\n").decode("utf-8")
    cmake_next, n1 = re.subn(
        r"(project\s*\(\s*modtopia\s+VERSION\s+)\d+\.\d+\.\d+",
        rf"\g<1>{version}",
        cmake,
        count=1,
    )
    if n1 != 1:
        raise RuntimeError(f"Failed to update VERSION in {CMAKE_PATH}")

    host_raw = HOST_H_PATH.read_bytes()
    host_nl = "\r\n" if b"\r\n" in host_raw else "\n"
    host = host_raw.replace(b"\r\n", b"\n").decode("utf-8")
    host_next, n2 = re.subn(
        r'(#define\s+MT_CORE_VERSION\s+")[^"]+"',
        rf'\g<1>{version}"',
        host,
        count=1,
    )
    if n2 != 1:
        raise RuntimeError(f"Failed to update MT_CORE_VERSION in {HOST_H_PATH}")

    CMAKE_PATH.write_bytes(cmake_next.replace("\n", cmake_nl).encode("utf-8"))
    HOST_H_PATH.write_bytes(host_next.replace("\n", host_nl).encode("utf-8"))


def find_local_library() -> tuple[str, Path] | None:
    if sys.platform.startswith("win"):
        candidates = (
            ROOT / "build" / "Release" / "bin" / "modtopia.dll",
            ROOT / "build" / "bin" / "Release" / "modtopia.dll",
            ROOT / "build" / "bin" / "modtopia.dll",
        )
        plat = "windows-x64"
    elif sys.platform == "darwin":
        candidates = (
            ROOT / "build" / "Release" / "lib" / "libmodtopia.dylib",
            ROOT / "build" / "lib" / "Release" / "libmodtopia.dylib",
            ROOT / "build" / "lib" / "libmodtopia.dylib",
        )
        plat = "macos-arm64"
    else:
        candidates = (
            ROOT / "build" / "Release" / "lib" / "libmodtopia.so",
            ROOT / "build" / "lib" / "libmodtopia.so",
        )
        plat = "linux-x64"
    for p in candidates:
        if p.is_file():
            return plat, p
    return None


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    p = argparse.ArgumentParser(description="Release the current state of Modtopia `main` as a new version.")
    p.add_argument("--bump", choices=("patch", "minor", "major"), default="patch", help="Semver bump when --version is omitted (default: patch).")
    p.add_argument("--version", help="Explicit X.Y.Z release version.")
    p.add_argument("--notes", help="Custom GitHub release notes (default: GitHub auto-generated notes).")
    p.add_argument("--skip-checks", action="store_true", help="Skip hub_resolve.py and test_tags_sync.py checks.")
    p.add_argument("--include-local-lib", action="store_true", help="Also package local build/Release shared library if already built.")
    p.add_argument("--dry-run", action="store_true", help="Validate checks and print planned release steps without mutating git or GitHub.")
    return p.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)
    cur = read_current_version()
    if args.version:
        ver = args.version.lstrip("v")
        if not re.fullmatch(r"\d+\.\d+\.\d+", ver):
            print(f"error: --version must be X.Y.Z, got {args.version!r}", file=sys.stderr)
            return 1
    else:
        ver = bump_version(cur, args.bump)
    tag = f"v{ver}"

    branch = run(["git", "rev-parse", "--abbrev-ref", "HEAD"]).stdout.strip()
    dirty = run(["git", "status", "--porcelain"]).stdout.strip()
    if not args.dry_run:
        if branch != "main":
            print(f"error: release must run from branch 'main' (current: {branch!r})", file=sys.stderr)
            return 1
        if dirty:
            print("error: working tree is not clean; commit or stash changes first.", file=sys.stderr)
            return 1
        run(["git", "fetch", "origin"])
        head_sha = run(["git", "rev-parse", "HEAD"]).stdout.strip()
        main_sha = run(["git", "rev-parse", "origin/main"]).stdout.strip()
        if head_sha != main_sha:
            print(f"error: local main ({head_sha[:8]}) does not match origin/main ({main_sha[:8]}).", file=sys.stderr)
            return 1

    existing_local = run(["git", "tag", "-l", tag]).stdout.strip()
    existing_remote = run(["git", "ls-remote", "--tags", "origin", f"refs/tags/{tag}"], check=False).stdout.strip()
    if existing_local or existing_remote:
        print(f"error: tag {tag} already exists.", file=sys.stderr)
        return 1

    if not args.skip_checks:
        print("Running pre-release checks...")
        run([sys.executable, str(ROOT / "scripts" / "hub_resolve.py"), "--check"], capture=False)
        run([sys.executable, str(ROOT / "tests" / "test_tags_sync.py")], capture=False)

    print(f"Planned release: {cur[0]}.{cur[1]}.{cur[2]} -> {ver} (tag {tag})")
    if args.dry_run:
        if branch != "main" or dirty:
            print(f"Dry-run note: current branch={branch!r}, clean={not dirty}")
        print("Dry run complete; no files, tags, or releases were created.")
        return 0

    update_version_files(ver)
    run(["git", "add", "CMakeLists.txt", "sdk/include/modtopia/modtopia_host.h"])
    run(["git", "commit", "-m", f"Release {tag}"])
    run(["git", "tag", "-a", tag, "-m", f"Modtopia {tag}"])
    run(["git", "push", "origin", "main", tag], capture=False)

    with tempfile.TemporaryDirectory() as dist_dir:
        dist = Path(dist_dir)
        run([sys.executable, str(PACKAGE_SCRIPT), "--platform", "data", "--version", ver, "--tag", tag, "--out-dir", str(dist)], capture=False)
        assets = [str(dist / "modtopia-data.zip")]
        if args.include_local_lib:
            found = find_local_library()
            if found:
                plat, lib = found
                ext = "zip" if plat == "windows-x64" else "tar.gz"
                run([sys.executable, str(PACKAGE_SCRIPT), "--platform", plat, "--library", str(lib), "--version", ver, "--tag", tag, "--out-dir", str(dist)], capture=False)
                assets.append(str(dist / f"modtopia-{plat}.{ext}"))

        gh_cmd = ["gh", "release", "create", tag, *assets, "--latest", "--title", f"Modtopia {tag}"]
        if args.notes:
            gh_cmd.extend(["--notes", args.notes])
        else:
            gh_cmd.append("--generate-notes")
        run(gh_cmd, capture=False)

    print(f"Released Modtopia {tag}. CI (.github/workflows/release.yml) will upload OS shared-library packages shortly.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
