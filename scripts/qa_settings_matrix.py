"""Parallel Settings & Feature QA Matrix for TimeSplitters 2 & 3 Collection."""

import argparse
import concurrent.futures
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

TITLE_HEX = {
    "ts2": "4553000A",
    "tsfp": "45410066",
}


def resolve_exe(title: str) -> Path:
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
        slots.append({"name": path.name, "bytes": len(data), "peak": peak, "rms": rms})
    return slots


def run_title_case(title: str, case_name: str, conf_lines: list[str], extra_env: dict[str, str],
                   checks: dict, seconds: int) -> dict:
    exe = resolve_exe(title)
    game_dir = ROOT / "private" / "games" / title
    if not exe.is_file() or not (game_dir / "default.xbe").is_file():
        return {"group": f"{title}:{case_name}", "passed": False, "detail": "missing exe or game dir", "elapsed": 0.0}

    tmp_dir = Path(tempfile.mkdtemp(prefix=f"ts_matrix_{title}_{case_name}_"))
    user_dir = tmp_dir / "user"
    titles_dir = user_dir / "titles"
    cap_dir = tmp_dir / "audio_cap"
    save_dir = tmp_dir / "save"
    titles_dir.mkdir(parents=True)
    cap_dir.mkdir()
    save_dir.mkdir()

    conf_path = titles_dir / f"{TITLE_HEX[title]}.conf"
    conf_path.write_text("\n".join(conf_lines) + "\n", encoding="utf-8")

    out_log = tmp_dir / "stdout.log"
    err_log = tmp_dir / "stderr.log"

    env = os.environ.copy()
    env["RECOMP_GAME_DIR"] = str(game_dir)
    env["RECOMP_USER_DIR"] = str(user_dir)
    env["RECOMP_SAVE_DIR"] = str(save_dir)
    env["RECOMP_AUDIO_CAPTURE"] = str(cap_dir)
    env["RECOMP_WINDOW_BACKGROUND"] = "1"
    env["RECOMP_MUTE"] = "1"
    env["RECOMP_INPUT_LOG"] = "1"
    env["RECOMP_INPUT_SEQ"] = "4000:start,7000:a,9000:a"
    for k in ("RECOMP_SYSLINK", "RECOMP_SYSLINK_HOST", "RECOMP_SYSLINK_PORT",
              "RECOMP_PAD_API", "RECOMP_AUDIO_GAIN", "RECOMP_UNLOCK_ALL",
              "RECOMP_XLINK_SAFE", "RECOMP_RESTORATIONS", "RECOMP_RES_SCALE", "RECOMP_WIDESCREEN",
              "RECOMP_FRAME_INTERP", "RECOMP_FPS_CAP"):
        env.pop(k, None)
    env.update(extra_env)

    t0 = time.monotonic()
    exited_early = False
    exit_code = 0
    with open(out_log, "w", encoding="utf-8") as fout, open(err_log, "w", encoding="utf-8") as ferr:
        proc = subprocess.Popen([str(exe)], stdout=fout, stderr=ferr, env=env)
        deadline = t0 + seconds
        while time.monotonic() < deadline:
            rc = proc.poll()
            if rc is not None:
                exited_early = True
                exit_code = rc
                break
            time.sleep(0.2)
        if not exited_early:
            proc.terminate()
            try:
                proc.wait(timeout=3)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()

    elapsed = time.monotonic() - t0
    err_text = err_log.read_text(encoding="utf-8", errors="replace")
    pcm_slots = analyze_pcm(cap_dir)
    shutil.rmtree(tmp_dir, ignore_errors=True)

    crashed = exited_early or bool(re.search(r"\[CRASH\]|\[FAULT\].*unhandled|\[ICALL\] unresolved", err_text))
    d3d_created = "Direct3D_CreateDevice" in err_text
    swaps = re.findall(r"\[HLE-D3D8\] shadow:\s+(\d+)\s+swaps", err_text)
    swap_count = int(swaps[-1]) if swaps else (1 if "D3DDevice_Swap" in err_text else 0)
    xa2_ok = "XAudio2 initialized" in err_text
    nonzero_pcm = [s for s in pcm_slots if s["peak"] > 0]
    xinput_open = "XInputOpen port 1" in err_text
    seq_received = bool(re.search(r"\[INPUT\] port 1 (first press|reads buttons)", err_text))

    failures = []
    if crashed:
        failures.append(f"crashed(early={exited_early},rc={exit_code})")
    if not (d3d_created and swap_count > 0):
        failures.append(f"d3d(created={d3d_created},swaps={swap_count})")
    if not (xa2_ok and nonzero_pcm):
        failures.append(f"audio(xa2={xa2_ok},pcm={len(nonzero_pcm)}/{len(pcm_slots)})")
    if not (xinput_open and seq_received):
        failures.append(f"input(open={xinput_open},seq={seq_received})")

    for pat in checks.get("must_contain", []):
        if pat not in err_text:
            failures.append(f"missing:{pat!r}")
    for pat in checks.get("must_not_contain", []):
        if pat in err_text:
            failures.append(f"unexpected:{pat!r}")

    detail = f"swaps={swap_count} pcm={len(nonzero_pcm)}/{len(pcm_slots)}"
    if failures:
        tail = " || ".join(err_text.strip().splitlines()[-4:])
        detail += " | " + ", ".join(failures)
        if tail:
            detail += f" | err_tail: {tail[:220]}"

    return {
        "group": f"{title}:{case_name}",
        "passed": len(failures) == 0,
        "detail": detail,
        "elapsed": elapsed,
    }


def run_cmd_check(name: str, argv: list[str]) -> dict:
    t0 = time.monotonic()
    res = subprocess.run(argv, cwd=str(ROOT), capture_output=True, text=True)
    elapsed = time.monotonic() - t0
    ok = res.returncode == 0
    tail = (res.stdout + "\n" + res.stderr).strip().splitlines()
    summary = tail[-1] if tail else f"rc={res.returncode}"
    return {
        "group": name,
        "passed": ok,
        "detail": summary[:100],
        "elapsed": elapsed,
    }


def build_cases(titles: list[str], seconds: int) -> list[tuple]:
    cases = []
    for title in titles:
        port = 27621 if title == "ts2" else 27622
        unlock_msg = "[COLLECTION] TS2 100% Unlock-All enabled" if title == "ts2" else "[COLLECTION] TSFP 100% Unlock-All enabled"
        cases.extend([
            (
                title, "baseline_default",
                ["resolution_scale = 1", "widescreen = 0", "frame_interp = 1", "anisotropy = 16",
                 "frame_cap = adaptive", "syslink = off", "unlock_all = 0"],
                {"RECOMP_PAD_API": "sdl", "RECOMP_AUDIO_GAIN": "1.00"},
                {"must_contain": ["[CONFIG] settings from", "[INPUT] pads through SDL3", "[RHI] d3d11 adapter:"],
                 "must_not_contain": ["[INTERP] frame interpolation", "[NET] hosting System Link", unlock_msg]},
                seconds,
            ),
            (
                title, "res_scale_2x_wide_16_9",
                ["resolution_scale = 2", "widescreen = 1", "frame_interp = 1", "anisotropy = 16",
                 "frame_cap = adaptive", "syslink = off", "unlock_all = 0"],
                {"RECOMP_PAD_API": "sdl", "RECOMP_AUDIO_GAIN": "1.00"},
                {"must_contain": ["[CONFIG] settings from", "D3D8 display: supersampling 2x", "D3D8 display: widescreen"]},
                seconds,
            ),
            (
                title, "res_scale_4x",
                ["resolution_scale = 4", "widescreen = 1", "frame_interp = 1", "anisotropy = 16",
                 "frame_cap = adaptive", "syslink = off", "unlock_all = 0"],
                {"RECOMP_PAD_API": "sdl", "RECOMP_AUDIO_GAIN": "1.00"},
                {"must_contain": ["[CONFIG] settings from", "D3D8 display: supersampling 4x"]},
                seconds,
            ),
            (
                title, "frame_interp_2x",
                ["resolution_scale = 2", "widescreen = 1", "frame_interp = 2", "anisotropy = 16",
                 "frame_cap = adaptive", "syslink = off", "unlock_all = 0"],
                {"RECOMP_PAD_API": "sdl", "RECOMP_AUDIO_GAIN": "1.00"},
                {"must_contain": ["[INTERP] frame interpolation: 2 frames shown"]},
                seconds,
            ),
            (
                title, "xlink_safe_60hz",
                ["resolution_scale = 2", "widescreen = 1", "frame_interp = 2", "anisotropy = 16",
                 "frame_cap = adaptive", "syslink = host", f"syslink_port = {port}",
                 "xlink_safe = 1", "restorations = 1", "unlock_all = 0"],
                {"RECOMP_PAD_API": "sdl", "RECOMP_AUDIO_GAIN": "1.00",
                 "RECOMP_XLINK_SAFE": "1", "RECOMP_RESTORATIONS": "1"},
                {"must_contain": ["[CONFIG] settings from", "[INTERP] frame interpolation: 2 frames shown"] +
                                 (["[COLLECTION] XLink-Safe Mode active: bypassing xlink_safe=false restorations"] if title == "ts2" else []),
                 "must_not_contain": ["[COLLECTION] TS2 Restoration enabled"]},
                seconds,
            ),
            (
                title, "pad_api_xinput",
                ["resolution_scale = 2", "widescreen = 1", "frame_interp = 1", "anisotropy = 16",
                 "frame_cap = adaptive", "syslink = off", "unlock_all = 0"],
                {"RECOMP_PAD_API": "xinput", "RECOMP_AUDIO_GAIN": "1.00"},
                {"must_not_contain": ["[INPUT] pads through SDL3"]},
                seconds,
            ),
            (
                title, "audio_gain_200",
                ["resolution_scale = 2", "widescreen = 1", "frame_interp = 1", "anisotropy = 16",
                 "frame_cap = adaptive", "syslink = off", "unlock_all = 0"],
                {"RECOMP_PAD_API": "sdl", "RECOMP_AUDIO_GAIN": "2.00"},
                {"must_contain": ["XAudio2 initialized"]},
                seconds,
            ),
            (
                title, "unlock_all_100pct",
                ["resolution_scale = 2", "widescreen = 1", "frame_interp = 1", "anisotropy = 16",
                 "frame_cap = adaptive", "syslink = off", "unlock_all = 1"],
                {"RECOMP_PAD_API": "sdl", "RECOMP_AUDIO_GAIN": "1.00", "RECOMP_UNLOCK_ALL": "1"},
                {"must_contain": [unlock_msg]},
                seconds,
            ),
            (
                title, "widescreen_2d_side_fov",
                ["resolution_scale = 2", "widescreen = 1", "widescreen_2d = side",
                 "fov = 90", "weapon_fov = 60", "frame_interp = 1", "anisotropy = 16",
                 "frame_cap = adaptive", "syslink = off", "unlock_all = 0"],
                {"RECOMP_PAD_API": "sdl", "RECOMP_AUDIO_GAIN": "1.00",
                 "RECOMP_WIDESCREEN_2D": "side", "RECOMP_FOV": "90", "RECOMP_WEAPON_FOV": "60"},
                {"must_contain": ["[CONFIG] settings from", "D3D8 display: widescreen"]},
                seconds,
            ),
            (
                title, "high_fps_120hz",
                ["resolution_scale = 2", "widescreen = 1", "frame_interp = 2", "anisotropy = 16",
                 "frame_cap = 120", "syslink = off", "unlock_all = 0"],
                {"RECOMP_PAD_API": "sdl", "RECOMP_AUDIO_GAIN": "1.00",
                 "RECOMP_FRAME_INTERP": "2", "RECOMP_FPS_CAP": "120"},
                {"must_contain": ["[CONFIG] settings from", "[INTERP] frame interpolation: 2 frames shown"]},
                seconds,
            ),
        ])
        if title == "ts2":
            cases.append((
                "ts2", "restorations_ultimate",
                ["resolution_scale = 2", "widescreen = 1", "frame_interp = 1", "anisotropy = 16",
                 "frame_cap = adaptive", "syslink = off", "restorations = 1", "unlock_all = 0"],
                {"RECOMP_PAD_API": "sdl", "RECOMP_AUDIO_GAIN": "1.00", "RECOMP_RESTORATIONS": "1"},
                {"must_contain": ["[COLLECTION] TS2 Restoration enabled: The Consultant (slot 126, chr 92) unlocked"]},
                seconds,
            ))
    return cases


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--workers", type=int, default=3, help="Parallel lane count (default: 3)")
    ap.add_argument("--seconds", type=int, default=12, help="Per-case run duration in seconds (default: 12)")
    ap.add_argument("--titles", nargs="+", default=["ts2", "tsfp"], choices=["ts2", "tsfp"])
    args = ap.parse_args()

    std_hub = ROOT / "build" / "hub"
    next_hub = ROOT / "build" / "hub-next"
    std_exe = std_hub / "Release" / "hub_config_test.exe"
    next_exe = next_hub / "Release" / "hub_config_test.exe"
    if next_exe.is_file() and (not std_exe.is_file() or next_exe.stat().st_mtime > std_exe.stat().st_mtime):
        hub_dir = next_hub
    else:
        hub_dir = std_hub

    cmd_checks = [
        ("hub:ctest", ["ctest", "--test-dir", str(hub_dir), "-C", "Release", "--output-on-failure"]),
        ("uwp:ctest", ["ctest", "--test-dir", str(ROOT / "build" / "xbox-uwp"), "-C", "Release", "--output-on-failure"]),
        ("xlink:self-test", [sys.executable, str(ROOT / "scripts" / "xlink_udp_bridge.py"), "--self-test"]),
    ]

    title_cases = build_cases(args.titles, args.seconds)
    by_title = {t: [c for c in title_cases if c[0] == t] for t in args.titles}
    results = []
    t_start = time.monotonic()

    def run_cmd_lane():
        out = []
        for name, argv in cmd_checks:
            r = run_cmd_check(name, argv)
            tag = "PASS" if r["passed"] else "FAIL"
            print(f"[{tag}] {r['group']:28s} ({r['elapsed']:4.1f}s) {r['detail']}", flush=True)
            out.append(r)
        return out

    def run_title_lane(cases):
        out = []
        for c in cases:
            r = run_title_case(*c)
            tag = "PASS" if r["passed"] else "FAIL"
            print(f"[{tag}] {r['group']:28s} ({r['elapsed']:4.1f}s) {r['detail']}", flush=True)
            out.append(r)
        return out

    with concurrent.futures.ThreadPoolExecutor(max_workers=args.workers) as pool:
        futs = [pool.submit(run_cmd_lane)]
        for t in args.titles:
            futs.append(pool.submit(run_title_lane, by_title[t]))
        for f in concurrent.futures.as_completed(futs):
            results.extend(f.result())

    total_time = time.monotonic() - t_start
    passed = sum(1 for r in results if r["passed"])
    total = len(results)
    print("\n=== QA SETTINGS MATRIX SUMMARY ===")
    print(f"Passed: {passed}/{total} in {total_time:.1f}s (lanes={len(args.titles) + 1})")
    return 0 if passed == total else 1


if __name__ == "__main__":
    sys.exit(main())
