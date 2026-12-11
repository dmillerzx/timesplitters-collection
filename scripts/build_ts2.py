"""Lift and build TimeSplitters 2 (Xbox) into build/ts2 without dirtying external/ submodules."""

import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from collections import namedtuple
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TOOLKIT = ROOT / "external" / "DirectXbox-Recomp"
SPLIT2 = ROOT / "external" / "split2-recomp"
TITLE_CMAKE_DIR = ROOT / "titles" / "ts2"
BUILD_DIR = ROOT / "build" / "ts2"
GEN_ROOT = BUILD_DIR / "recomp_root"
GEN_DIR = GEN_ROOT / "recomp" / "gen"
REGION_HEADER = GEN_ROOT / "recomp" / "ts2_region.h"
PREBUILT_ENGINE = ROOT / "build" / "pc-runtime"

Release = namedtuple("Release", "region name entry_point sha1 work_dir")
RELEASES = {
    "pal": Release("pal", "PAL", 0x001CF3C9, "2809eb147385723eaa90c425be89ee4db033fc5a", BUILD_DIR / ".pipeline" / "pal"),
    "us":  Release("us",  "USA", 0x001CEF99, "3ec95fe3ae9e7794d83a5b489ad8583f352e0c18", BUILD_DIR / ".pipeline" / "us"),
}
SHA1_TO_REGION = {r.sha1: r for r in RELEASES.values()}
ENTRY_TO_REGION = {r.entry_point: r for r in RELEASES.values()}


def fail(msg: str) -> int:
    print(f"error: {msg}", file=sys.stderr)
    return 1


def run(argv) -> bool:
    print("\n> " + " ".join(str(a) for a in argv), flush=True)
    return subprocess.run([str(a) for a in argv]).returncode == 0


def xbe_entry_point(data: bytes) -> int:
    base = int.from_bytes(data[0x104:0x108], "little")
    size = int.from_bytes(data[0x10C:0x110], "little")
    raw = int.from_bytes(data[0x128:0x12C], "little")
    for key in (0xA8FC57AB, 0x94859D4B):
        if base <= (raw ^ key) < base + size:
            return raw ^ key
    return raw ^ 0xA8FC57AB


def lifted_stamp(name: str):
    if not REGION_HEADER.is_file():
        return None
    m = re.search(r'#define %s\s+"([0-9a-f]{40})"' % name, REGION_HEADER.read_text(encoding="utf-8"))
    return m.group(1) if m else None


def write_region_header(release: Release, digest: str, entry: int, patches) -> None:
    REGION_HEADER.parent.mkdir(parents=True, exist_ok=True)
    REGION_HEADER.write_text(
        "/* Written by scripts/build_ts2.py when lifting TS2 into build/ts2. */\n"
        "#ifndef TS2_REGION_H\n"
        "#define TS2_REGION_H\n"
        f"#define TS2_REGION_{release.region.upper()} 1\n"
        f'#define TS2_REGION_NAME "{release.name}"\n'
        f'#define TS2_XBE_SHA1 "{digest}"\n'
        f"#define TS2_ENTRY_POINT 0x{entry:08X}u\n"
        + (f'#define TS2_XBE_PATCHES_SHA1 "{patches}"\n' if patches else "")
        + "#endif\n",
        encoding="utf-8",
    )


def write_manual_scan(release: Release) -> Path:
    parts = [
        SPLIT2 / "src" / "recomp_manual.c",
        SPLIT2 / "config" / release.region / "overrides.inc",
    ]
    project = release.work_dir / "manual"
    out = project / "src" / "recomp_manual.c"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(
        "".join(f"/* ---- {p.name} ---- */\n" + p.read_text(encoding="utf-8") + "\n" for p in parts),
        encoding="utf-8",
    )
    return project


def symbols_of(path: Path):
    try:
        return json.loads(path.read_text(encoding="utf-8")).get("symbols")
    except (OSError, ValueError):
        return None


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--game", default=str(ROOT / "private" / "games" / "ts2"),
                    help="folder holding TS2 default.xbe (default: private/games/ts2)")
    ap.add_argument("--region", choices=["us", "pal"], help="override region detection")
    ap.add_argument("--relift", action="store_true", help="re-lift even if generated C exists")
    ap.add_argument("--from", dest="start", metavar="STAGE", help="with --relift: parse|disasm|identify|lift")
    ap.add_argument("--no-build", action="store_true", help="lift only")
    ap.add_argument("--config", default="Release", help="CMake build configuration (default: Release)")
    args = ap.parse_args()

    game = Path(args.game).resolve()
    xbe = game / "default.xbe"
    if not xbe.is_file():
        return fail(f"no default.xbe in {game}")
    if not (TOOLKIT / "scripts" / "recompile.py").is_file():
        return fail("external/DirectXbox-Recomp submodule is missing")

    data = xbe.read_bytes()
    digest = hashlib.sha1(data).hexdigest()
    entry = xbe_entry_point(data)

    if args.region:
        release = RELEASES[args.region]
    elif digest in SHA1_TO_REGION:
        release = SHA1_TO_REGION[digest]
        print(f"TimeSplitters 2, {release.name} release (exact SHA-1 {digest})")
    elif entry in ENTRY_TO_REGION:
        release = ENTRY_TO_REGION[entry]
        print(f"warning: default.xbe SHA-1 {digest} differs from retail {release.name} ({release.sha1}), "
              f"but entry point 0x{entry:08X} matches {release.name}; using {release.name} config.",
              file=sys.stderr)
    else:
        return fail(f"unrecognized TS2 default.xbe (SHA-1 {digest}, entry 0x{entry:08X})")

    config = SPLIT2 / "config" / release.region
    patch_file = config / "xbe_patches.json"
    patches = hashlib.sha1(patch_file.read_bytes()).hexdigest() if patch_file.is_file() else None

    symbols = game / "default_xdk_symbols.json"
    wanted = config / "xdk_symbols.json"
    if not symbols.is_file() or symbols_of(symbols) != symbols_of(wanted):
        shutil.copyfile(wanted, symbols)
        print(f"synced XDK symbols -> {symbols}")

    lifted = GEN_DIR.is_dir() and any(GEN_DIR.glob("*.c"))
    relift = args.relift or not lifted
    before = lifted_stamp("TS2_XBE_SHA1")
    if lifted and not relift:
        if before != digest or lifted_stamp("TS2_XBE_PATCHES_SHA1") != patches:
            relift = True
            args.start = None

    if relift:
        REGION_HEADER.unlink(missing_ok=True)
        lift = [
            sys.executable, TOOLKIT / "scripts" / "recompile.py", xbe,
            "--work-dir", release.work_dir,
            "--project", write_manual_scan(release),
            "--gen-dir", GEN_DIR,
            "--seeds", config / "seeds.json",
        ]
        lift += (["--xbe-patches", patch_file] if patches else ["--no-xbe-patches"])
        if args.start:
            lift += ["--from", args.start]
        if not run(lift):
            return fail("lift failed")
        write_region_header(release, digest, entry, patches)
    else:
        print("generated sources exist; skipping lift (--relift to redo)")

    if args.no_build:
        return 0

    cmake_build = BUILD_DIR if os.name == "nt" else BUILD_DIR / args.config
    exe = BUILD_DIR / args.config / ("ts2_recomp.exe" if os.name == "nt" else "ts2_recomp")

    if not (cmake_build / "CMakeCache.txt").is_file():
        configure = [
            "cmake", "-S", TITLE_CMAKE_DIR, "-B", cmake_build,
            f"-DTS2_GEN_ROOT={GEN_ROOT.as_posix()}",
        ]
        if (PREBUILT_ENGINE / "xboxrecomp-engine.cmake").is_file():
            configure.append(f"-DXBOXRECOMP_PREBUILT={PREBUILT_ENGINE.as_posix()}")
        if os.name == "nt":
            configure += ["-G", "Visual Studio 17 2022", "-A", "x64"]
        else:
            configure += ["-G", "Ninja", f"-DCMAKE_BUILD_TYPE={args.config}"]
        if not run(configure):
            return fail("cmake configure failed")

    if not run(["cmake", "--build", cmake_build, "--config", args.config, "--parallel"]):
        return fail("cmake build failed")

    print(f"\nbuilt {exe}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
