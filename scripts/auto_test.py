"""Autonomous non-intrusive QA & debug harness for TimeSplitters 2 & 3 Collection."""

import argparse
import math
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def default_exe(title: str) -> Path:
    next_exe = ROOT / "build" / f"{title}-next" / "Release" / f"{title}_recomp.exe"
    std_exe = ROOT / "build" / title / "Release" / f"{title}_recomp.exe"
    if next_exe.is_file() and (not std_exe.is_file() or next_exe.stat().st_mtime > std_exe.stat().st_mtime):
        return next_exe
    return std_exe


def analyze_pcm(cap_dir: Path) -> list[dict]:
    slots = []
    for path in sorted(cap_dir.glob("*.raw")):
        data = path.read_bytes()
        n = len(data) // 2
        if n == 0:
            continue
        samples = struct.unpack(f"<{n}h", data[: n * 2])
        peak = max(abs(x) for x in samples)
        rms = math.sqrt(sum(x * x for x in samples) / n)
        slots.append({"name": path.name, "bytes": len(data), "samples": n, "peak": peak, "rms": rms})
    return slots


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--title", required=True, choices=["ts2", "tsfp"], help="Title to test")
    ap.add_argument("--exe", help="Override executable path")
    ap.add_argument("--game", help="Override game data directory")
    ap.add_argument("--seconds", type=int, default=15, help="Run duration in seconds (default: 15)")
    ap.add_argument("--seq", default="5000:start,8000:a,10000:a", help="RECOMP_INPUT_SEQ script")
    ap.add_argument("--ds3d-trace", action="store_true", help="Enable RECOMP_DS3D_TRACE=1")
    args = ap.parse_args()

    exe = Path(args.exe).resolve() if args.exe else default_exe(args.title)
    game_dir = Path(args.game).resolve() if args.game else (ROOT / "private" / "games" / args.title)

    if not exe.is_file():
        print(f"FAIL: executable not found: {exe}", file=sys.stderr)
        return 1
    if not (game_dir / "default.xbe").is_file():
        print(f"FAIL: default.xbe not found in: {game_dir}", file=sys.stderr)
        return 1

    tmp_dir = Path(tempfile.mkdtemp(prefix=f"ts_qa_{args.title}_"))
    cap_dir = tmp_dir / "audio_cap"
    save_dir = tmp_dir / "save"
    cap_dir.mkdir()
    save_dir.mkdir()
    out_log = tmp_dir / "stdout.log"
    err_log = tmp_dir / "stderr.log"

    env = os.environ.copy()
    env["RECOMP_GAME_DIR"] = str(game_dir)
    env["RECOMP_WINDOW_BACKGROUND"] = "1"
    env["RECOMP_MUTE"] = "1"
    env["RECOMP_INPUT_LOG"] = "1"
    env["RECOMP_INPUT_SEQ"] = args.seq
    env["RECOMP_AUDIO_CAPTURE"] = str(cap_dir)
    env["RECOMP_SAVE_DIR"] = str(save_dir)
    if args.ds3d_trace:
        env["RECOMP_DS3D_TRACE"] = "1"

    print(f"=== Autonomous QA: {args.title.upper()} ({args.seconds}s) ===")
    print(f"Exe:  {exe}")
    print(f"Game: {game_dir}")
    print(f"Seq:  {args.seq}")

    exited_early = False
    exit_code = 0
    with open(out_log, "w", encoding="utf-8") as fout, open(err_log, "w", encoding="utf-8") as ferr:
        proc = subprocess.Popen([str(exe)], stdout=fout, stderr=ferr, env=env)
        deadline = time.monotonic() + args.seconds
        while time.monotonic() < deadline:
            rc = proc.poll()
            if rc is not None:
                exited_early = True
                exit_code = rc
                break
            time.sleep(0.25)
        if not exited_early:
            proc.terminate()
            try:
                proc.wait(timeout=3)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()

    err_text = err_log.read_text(encoding="utf-8", errors="replace")
    out_text = out_log.read_text(encoding="utf-8", errors="replace")
    pcm_slots = analyze_pcm(cap_dir)

    # Clean up temp artifacts before reporting
    shutil.rmtree(tmp_dir, ignore_errors=True)

    # 1. Stability
    crashed = exited_early or bool(re.search(r"\[CRASH\]|\[FAULT\].*unhandled|\[ICALL\] unresolved", err_text))
    # 2. Renderer
    d3d_created = "Direct3D_CreateDevice" in err_text
    swaps = re.findall(r"\[HLE-D3D8\] shadow:\s+(\d+)\s+swaps", err_text)
    swap_count = int(swaps[-1]) if swaps else (1 if "D3DDevice_Swap" in err_text else 0)
    # 3. Input
    xinput_open = "XInputOpen port 1" in err_text
    getstate_calls = re.findall(r"XInputGetState:\s+(\d+)\s+calls", err_text)
    polled = sum(int(x) for x in getstate_calls)
    seq_received = bool(re.search(r"\[INPUT\] port 1 (first press|reads buttons)", err_text))
    # 4. Audio
    xa2_ok = "XAudio2 initialized" in err_text
    nonzero_pcm = [s for s in pcm_slots if s["peak"] > 0]
    drifts = re.findall(r"\[DSOUND\] stream ([0-9A-Fa-f]+):.*?, ([+-]?\d+) ms in total", err_text)
    set_freq_bound = "SetFrequency" in err_text or len(pcm_slots) > 0

    print("\n--- QA Report ---")
    print(f"1. Stability : {'PASS' if not crashed else 'FAIL'} (exited_early={exited_early}, exit_code={exit_code})")
    print(f"2. Renderer  : {'PASS' if (d3d_created and swap_count > 0) else 'FAIL'} (d3d_created={d3d_created}, swaps>={swap_count})")
    print(f"3. Input     : {'PASS' if (xinput_open and seq_received) else 'FAIL'} (open={xinput_open}, polls={polled}, seq_received={seq_received})")
    print(f"4. Audio     : {'PASS' if (xa2_ok and len(nonzero_pcm) > 0) else 'FAIL'} (xa2={xa2_ok}, nonzero_slots={len(nonzero_pcm)}/{len(pcm_slots)})")
    for s in nonzero_pcm:
        print(f"     PCM {s['name']}: bytes={s['bytes']} peak={s['peak']} ({s['peak']/32768.0:.3f}) rms={s['rms']:.1f}")
    if drifts:
        print(f"     Stream drift samples: {drifts[-3:]}")

    overall = (not crashed) and d3d_created and (swap_count > 0) and xinput_open and seq_received and xa2_ok and (len(nonzero_pcm) > 0)
    print(f"\nOVERALL: {'PASS' if overall else 'FAIL'}")
    return 0 if overall else 1


if __name__ == "__main__":
    sys.exit(main())
