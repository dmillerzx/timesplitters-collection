"""Lift and build TimeSplitters: Future Perfect (Xbox) into build/tsfp without dirtying external/."""

import argparse
import json
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TOOLKIT = ROOT / "external" / "DirectXbox-Recomp"
TITLE_SRC_DIR = TOOLKIT / "titles" / "futureperfect"
TITLE_CMAKE_DIR = ROOT / "titles" / "tsfp"
BUILD_DIR = ROOT / "build" / "tsfp"
GEN_ROOT = BUILD_DIR / "recomp_root"
GEN_DIR = GEN_ROOT / "recomp" / "gen"
PREBUILT_ENGINE = ROOT / "build" / "pc-runtime"
SEEDS_FILE = TOOLKIT / "config" / "seeds" / "45410066.json"
EXTRA_SYMS_FILE = TOOLKIT / "config" / "extra_symbols" / "45410066.json"


def fail(msg: str) -> int:
    print(f"error: {msg}", file=sys.stderr)
    return 1


def run(argv) -> bool:
    print("\n> " + " ".join(str(a) for a in argv), flush=True)
    return subprocess.run([str(a) for a in argv]).returncode == 0


THUNK_STREAM_SYMBOLS = {
    "IDirectSoundStream_SetFormat",
    "IDirectSoundStream_SetFrequency",
    "IDirectSoundStream_SetMixBins",
    "IDirectSoundStream_SetMixBinVolumes_8",
    "IDirectSoundStream_SetRolloffCurve",
    "IDirectSoundStream_SetI3DL2Source",
}


def find_xbsdb_cli() -> Path | None:
    base = TOOLKIT / "third_party" / "XbSymbolDatabase" / "build"
    for p in base.rglob("XbSymbolDatabaseCLI.exe"):
        return p
    return None


def resolve_dsound_stream_thunks(xbe: Path, sym_json: Path) -> bool:
    """Resolve 5-byte E9 rel32 tail-jump thunks on IDirectSoundStream_* to their
    CDirectSoundStream_* targets inside the DSOUND section so hle.py binds them."""
    xbe_bytes = xbe.read_bytes()
    base = int.from_bytes(xbe_bytes[0x104:0x108], "little")
    num_sec = int.from_bytes(xbe_bytes[0x11C:0x120], "little")
    sec_hdr_off = int.from_bytes(xbe_bytes[0x120:0x124], "little") - base
    dsound_sec = None
    for i in range(num_sec):
        o = sec_hdr_off + i * 0x38
        vaddr = int.from_bytes(xbe_bytes[o + 4 : o + 8], "little")
        raddr = int.from_bytes(xbe_bytes[o + 12 : o + 16], "little")
        rsize = int.from_bytes(xbe_bytes[o + 16 : o + 20], "little")
        name_off = int.from_bytes(xbe_bytes[o + 20 : o + 24], "little") - base
        if 0 <= name_off < len(xbe_bytes):
            end = xbe_bytes.find(b"\x00", name_off, name_off + 32)
            sname = xbe_bytes[name_off : (end if end != -1 else name_off + 32)].decode("ascii", "ignore")
            if sname == "DSOUND":
                dsound_sec = (vaddr, raddr, rsize)
                break
    if not dsound_sec:
        return False
    ds_va, ds_raw, ds_size = dsound_sec

    data = json.loads(sym_json.read_text(encoding="utf-8"))
    syms = data.get("symbols", [])
    changed = 0
    for s in syms:
        name = s.get("name")
        if name not in THUNK_STREAM_SYMBOLS:
            continue
        va = s.get("address", 0)
        if not (ds_va <= va < ds_va + ds_size - 5):
            continue
        off = ds_raw + (va - ds_va)
        if xbe_bytes[off] == 0xE9:
            rel32 = int.from_bytes(xbe_bytes[off + 1 : off + 5], "little", signed=True)
            target = va + 5 + rel32
            if ds_va <= target < ds_va + ds_size:
                print(f"resolved 5-byte thunk {name}: 0x{va:08X} -> 0x{target:08X}")
                s["address"] = target
                changed += 1
    if changed:
        sym_json.write_text(json.dumps(data, indent=2), encoding="utf-8")
    return changed > 0


def ensure_xdk_symbols(xbe: Path, refresh: bool = False) -> bool:
    out_json = xbe.with_name("default_xdk_symbols.json")
    if out_json.is_file() and not refresh:
        return resolve_dsound_stream_thunks(xbe, out_json) or True
    cli = find_xbsdb_cli()
    if not cli:
        print("error: XbSymbolDatabaseCLI.exe not found; build XbSymbolDatabase first.", file=sys.stderr)
        return False
    cmd = [sys.executable, "-m", "tools.xdk_symbols", "--cli", cli, "--out", out_json]
    if EXTRA_SYMS_FILE.is_file():
        cmd += ["--extra", EXTRA_SYMS_FILE]
    cmd.append(xbe)
    if not run(cmd):
        return False
    resolve_dsound_stream_thunks(xbe, out_json)
    print(f"wrote XDK + XMV symbols -> {out_json}")
    return True


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--game", default=str(ROOT / "private" / "games" / "tsfp"),
                    help="folder holding TSFP default.xbe (default: private/games/tsfp)")
    ap.add_argument("--relift", action="store_true", help="re-lift even if generated C exists")
    ap.add_argument("--refresh-symbols", action="store_true", help="re-scan XDK symbols before lifting")
    ap.add_argument("--no-build", action="store_true", help="lift only")
    ap.add_argument("--config", default="Release", help="CMake build configuration (default: Release)")
    args = ap.parse_args()

    game = Path(args.game).resolve()
    xbe = game / "default.xbe"
    if not xbe.is_file():
        return fail(f"no default.xbe in {game}")
    if not (TOOLKIT / "scripts" / "recompile.py").is_file():
        return fail("external/DirectXbox-Recomp submodule is missing")

    if str(TOOLKIT) not in sys.path:
        sys.path.insert(0, str(TOOLKIT))
    os.environ["PYTHONPATH"] = str(TOOLKIT) + os.pathsep + os.environ.get("PYTHONPATH", "")
    if not ensure_xdk_symbols(xbe, refresh=args.refresh_symbols):
        return 1

    lifted = GEN_DIR.is_dir() and any(GEN_DIR.glob("*.c"))
    if args.relift or not lifted:
        lift = [
            sys.executable, TOOLKIT / "scripts" / "recompile.py", xbe,
            "--work-dir", BUILD_DIR / ".pipeline",
            "--project", TITLE_SRC_DIR,
            "--gen-dir", GEN_DIR,
            "--seeds", SEEDS_FILE,
            "--no-xbe-patches",
        ]
        if not run(lift):
            return fail("lift failed")
    else:
        print("generated sources exist; skipping lift (--relift to redo)")

    if args.no_build:
        return 0

    cmake_build = BUILD_DIR if os.name == "nt" else BUILD_DIR / args.config
    exe = BUILD_DIR / args.config / ("tsfp_recomp.exe" if os.name == "nt" else "tsfp_recomp")

    if not (cmake_build / "CMakeCache.txt").is_file():
        configure = [
            "cmake", "-S", TITLE_CMAKE_DIR, "-B", cmake_build,
            f"-DTSFP_GEN_ROOT={GEN_ROOT.as_posix()}",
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
