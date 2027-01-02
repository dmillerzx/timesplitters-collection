# ⏱️ TimeSplitters Collection — Community Android & Handheld Port (Very Early Alpha)

<p align="center">
  <a href="https://github.com/dmillerzx/timesplitters-collection/releases">
    <img src="https://img.shields.io/github/v/release/dmillerzx/timesplitters-collection?include_prereleases&label=Early%20Alpha%20APK&color=orange&style=for-the-badge" alt="Early Alpha APK">
  </a>
  <img src="https://img.shields.io/badge/Status-Very%20Early%20Alpha-critical?style=for-the-badge" alt="Status: Very Early Alpha">
  <a href="https://github.com/dmillerzx/timesplitters-collection/releases">
    <img src="https://img.shields.io/badge/Platform-Android%20arm64--v8a-blue?style=for-the-badge&logo=android" alt="Platform: Android arm64-v8a">
  </a>
  <img src="https://img.shields.io/badge/Graphics-Vulkan%201.3%20(Turnip)%201080p%2060FPS-red?style=for-the-badge&logo=vulkan" alt="Vulkan 1.3 (Turnip) 1080p 60FPS">
  <a href="https://apps.obtainium.imranr.dev/redirect?r=obtainium://add/https://github.com/dmillerzx/timesplitters-collection">
    <img src="https://img.shields.io/badge/Updates-Obtainium%20Ready-purple?style=for-the-badge" alt="Obtainium Ready">
  </a>
  <img src="https://img.shields.io/badge/Tested%20On-Retroid%20Pocket%205-blueviolet?style=for-the-badge" alt="Tested on Retroid Pocket 5">
  <a href="https://github.com/dmillerzx/timesplitters-collection/blob/main/LICENSE">
    <img src="https://img.shields.io/github/license/dmillerzx/timesplitters-collection?style=for-the-badge&color=lightgrey" alt="License: GPL-3.0">
  </a>
  <img src="https://img.shields.io/badge/Game%20Data-BYOD%20Required-blue?style=for-the-badge" alt="BYOD Required">
  <a href="https://github.com/sponsors/dmillerzx">
    <img src="https://img.shields.io/badge/Sponsor-%40dmillerzx-pink?style=for-the-badge&logo=githubsponsors" alt="Sponsor @dmillerzx">
  </a>
  <a href="https://github.com/dmillerzx/timesplitters-collection/issues">
    <img src="https://img.shields.io/github/issues/dmillerzx/timesplitters-collection?style=for-the-badge&color=orange" alt="GitHub Issues">
  </a>
  <a href="https://github.com/dmillerzx/timesplitters-collection/releases">
    <img src="https://img.shields.io/github/downloads/dmillerzx/timesplitters-collection/total?style=for-the-badge&color=teal" alt="Total Downloads">
  </a>
  <a href="https://github.com/dmillerzx/timesplitters-collection/actions/workflows/android-ci.yml">
    <img src="https://img.shields.io/github/actions/workflow/status/dmillerzx/timesplitters-collection/android-ci.yml?branch=main&style=for-the-badge&label=Android%20CI" alt="Android CI">
  </a>
</p>

> [!CAUTION]
> **VERY EARLY ALPHA (Developer Preview Only):** This project is under heavy active development and is **not** a plug-and-play release yet. If you're looking for a finished Android port you can install and drop an ISO into, wait for a later beta.
>
> * **Shell APK Only (PC Build Still Required)**: The pre-release `ts_collection_android.apk` only packages the shared runtime shell (`libmain.so`, `libdxcompiler.so`, and AdrenoTools hooks). Because of strict BYOD rules, lifted game libraries (`libts2.so` and `libtsfp.so`) aren't distributed here. Today you must lift and cross-compile your own Original Xbox USA discs on a Windows PC and push them via ADB (`deploy_rp5.ps1`).
> * **Narrow Hardware Testing**: Android builds are tuned and tested almost exclusively on the **Retroid Pocket 5** (Snapdragon 865 / Adreno 650 running **Mesa TurnipZ 0.3.0** for Vulkan 1.3). Stock Vulkan 1.1 drivers, Mali GPUs, and other handhelds are untested or unsupported right now.
> * **Expect Rough Edges & Breaking Changes**: Touch controls are off by default in the RP5 preset, visual glitches still turn up in specific levels, and config, cache, or save layouts can change between alpha tags without migration.

> [!NOTE]
> **Unified All-Xbox Stack & Strict BYOD**: Maintained by [dmillerzx](https://github.com/dmillerzx), this GPL-3.0 collection brings **TimeSplitters 2** and **TimeSplitters: Future Perfect** (Original Xbox USA editions) onto a shared [`DirectXbox-Recomp`](external/DirectXbox-Recomp) runtime (C11, SDL3, Direct3D 11 + Vulkan) targeting **PC (Windows)**, **Android (`arm64-v8a`)**, and experimental **Xbox Series X|S Dev Mode (UWP)**.
>
> * **Android Focus**: Pre-release tags (`v0.1.x-rp5`) are developer snapshots for Android (`arm64-v8a`) on the Retroid Pocket 5.
> * **Issue Reporting**: Report collection or Android bugs on [dmillerzx/timesplitters-collection/issues](https://github.com/dmillerzx/timesplitters-collection/issues) and include your device, GPU driver, and `adb logcat -s SDL xboxrecomp` output.
> * **Zero Game Assets**: This repo and its releases ship **zero** copyrighted game code, lifted C/shared libraries, disc assets, or keys. Everything builds and unpacks locally from your own legally owned Original Xbox USA disc dumps.

> [!TIP]
> **Device Paths, Logs & Checksum Verification**: Game data, split title libraries, saves, `recomp_env.txt`, `gpu_driver/`, and `user/input_bindings.json` live under `/sdcard/Android/data/org.tscollection.app/files/`. Watch live runtime logs with `adb logcat -s SDL xboxrecomp`. Every pre-release includes a `.sha256` file (`sha256sum -c ts_collection_android.apk.sha256`).

---

### What's Working Today vs. What's Still Alpha

| Area | Current Alpha Status |
| :--- | :--- |
| **Dual-Title Android Shell** | Controller-navigable 2-game launcher (`org.tscollection.app`) with isolated `:ts_game` process loading `ts2/libgame.so` or `tsfp/libgame.so`, plus an optional `100% Unlock Test Profile` toggle with separate save storage |
| **Vulkan 1.3 + AdrenoTools Turnip Loader** | Built-in `libadrenotools` loader (`RECOMP_ADRENO_DRIVER`) with Adreno Turbo mode, worker-thread async Vulkan PSO compilation (`RECOMP_ASYNC_PSO=1` Adreno default, `0` keeping Mali/PowerVR/Xclipse guarded), async shader/pipeline cache writer, 2048-slot D3D8 texture cache, and verified 1080p 60 FPS gameplay on Retroid Pocket 5 (`TurnipZ 0.3.0`) |
| **Widescreen, HUD & NV2A Fixes** | True `16:9` widescreen (`HOR_PLUS` for TS2, `NATIVE OWN_2D` for TSFP), side-anchored HUD/scopes, unsqueezed rifle viewfinders, vertex-program `oFog`, polygon offset/mip LOD bias, and `CLIPPLANE` pixel discard |
| **Controls & Audio** | Physical gamepad support (P1–P4 mappings, radial deadzone/curve tuning, `bumpers_as_triggers`, opt-in SDL3 gyro aim, UI button-prompt glyph styles: `Xbox` / `RP5 Classic` / `PlayStation`) and 48 kHz audio streaming; PC builds also include raw mouse look, scroll-wheel weapon switching, and BLE Xbox One controller support |
| **Still Alpha / In Progress** | No on-device ISO lifter yet (PC cross-compile + ADB push required), touch controls aren't finished, non-Adreno/non-Turnip Android GPUs are untested, XLink Kai LAN cross-play (`xlink_safe`) is still experimental, and Xbox Dev Mode UWP is still at the hardware-spike stage |

---

### Exact Required Files & Supported Editions

Only unmodified **Original Xbox (USA)** disc dumps are supported right now. PAL, GameCube, and PS2 editions aren't supported.

| Component | Required? | Exact Spec | Android Device Path |
| :--- | :--- | :--- | :--- |
| **TimeSplitters 2 (USA)** | **Required for TS2** | Original Xbox USA (`Title ID 0x4553000A`, `default.xbe` + disc assets) + locally built `libts2.so` | `/sdcard/Android/data/org.tscollection.app/files/ts2/game/` & `ts2/libgame.so` |
| **TimeSplitters: Future Perfect (USA)** | **Required for TSFP** | Original Xbox USA (`Title ID 0x45410066`, `default.xbe` + disc assets) + locally built `libtsfp.so` | `/sdcard/Android/data/org.tscollection.app/files/tsfp/game/` & `tsfp/libgame.so` |
| **Mesa Turnip Vulkan 1.3 Driver** | **Required on Adreno 650** | AdrenoTools-compatible driver (tested with `TurnipZ 0.3.0` / `turnip_v24.3.0_R9v2`) | `/sdcard/Android/data/org.tscollection.app/files/gpu_driver/<driver>.so` |
| **Runtime Config & Bindings** | Auto-pushed by `deploy_rp5.ps1` | `recomp_env.txt` and `input_bindings_rp5.json` | `/sdcard/Android/data/org.tscollection.app/files/recomp_env.txt` & `user/input_bindings.json` |

---

### 🎮 Android Developer Quick Start (PC Build + ADB Deploy)

Until an on-device workflow exists, getting the Android alpha running takes a Windows PC with the Android SDK/NDK, Ninja, CMake, and your own dumped Xbox USA files:

1. **Check Your Environment**: Clone with submodules (`git clone --recursive https://github.com/dmillerzx/timesplitters-collection.git`) and run:
   ```powershell
   powershell -ExecutionPolicy Bypass -File .\scripts\check_env.ps1
   ```
2. **Stage & Lift Your Discs Locally**: Place your dumped Original Xbox USA game files under `private\games\ts2\` and `private\games\tsfp\` (each containing `default.xbe` and disc assets), then lift them with `scripts\build_ts2.py` and `scripts\build_tsfp.py`.
3. **Cross-Compile & Package**: Build `libmain.so`, `libts2.so`, and `libtsfp.so` (`arm64-v8a`), then sign the shell APK (or grab a matching pre-release shell APK from [GitHub Releases](https://github.com/dmillerzx/timesplitters-collection/releases)):
   ```powershell
   .\platforms\android\scripts\build_android_libs.ps1
   .\platforms\android\scripts\build_apk.ps1
   ```
4. **Deploy to Retroid Pocket 5 via ADB**: Installs the APK, pushes `libts2.so`/`libtsfp.so` as `libgame.so`, configures `recomp_env.txt` + `input_bindings_rp5.json`, installs the Turnip driver, and syncs your BYOD game files:
   ```powershell
   .\platforms\android\scripts\deploy_rp5.ps1 -Title all -Preset 2x
   ```
5. **Obtainium Auto-Updates (Testers Only)**: If you track shell APK pre-releases in Obtainium, add `https://github.com/dmillerzx/timesplitters-collection`, enable **Include pre-releases**, and set APK filter `ts_collection_android\.apk$`.

---

### Repository Layout

- `external/DirectXbox-Recomp/`: Shared Xbox static recompilation toolkit and runtime (`rhi_d3d11`, `rhi_vulkan`, `xbox_kernel`, `xbox_apu`, `xbox_nv2a`, `xbox_net`, Android split-library pipeline).
- `external/split2-recomp/`: Reference TimeSplitters 2 static recompilation title project.
- `docs/`: [Session Handoff](docs/SESSION_HANDOFF.md), [Architecture Blueprint](docs/ARCHITECTURE.md), [Ultimate Restoration Plan](docs/ULTIMATE_RESTORATION_PLAN.md), and Phase 0 audits ([TSFP Convergence](docs/AUDIT_TSFP_CONVERGENCE.md), [Xbox Dev Mode UWP](docs/AUDIT_XBOX_UWP_SURFACE.md), [Android Multi-Title](docs/AUDIT_ANDROID_MULTI_TITLE.md)).
- `hub/`: Unified controller-first PC Collection Hub / Launcher (SDL3).
- `titles/ts2/` & `titles/tsfp/`: Title-specific integrations, patches, and enhancement layers.
- `platforms/android/` & `platforms/xbox-uwp/`: Platform host wrappers, packagers, and deployment scripts.
- `scripts/`: Environment verification, title lifters, QA matrix (`scripts/qa_settings_matrix.py`), and XLink UDP bridge (`scripts/xlink_udp_bridge.py`).

---

## Upstream Projects & Credits

Built on top of **[DirectXbox-Recomp (`dmillerzx/xboxrecomp`)](https://github.com/dmillerzx/xboxrecomp)**, **[phobos665/split2-recomp](https://github.com/phobos665/split2-recomp)**, and **[bylaws/libadrenotools](https://github.com/bylaws/libadrenotools)**. *TimeSplitters 2* and *TimeSplitters: Future Perfect* are original works by Free Radical Design (published by Eidos Interactive and Electronic Arts). Licensed under **GPL-3.0**—see [LICENSE](LICENSE).

---

## More Android Ports

Check out my other native Android ports on [github.com/dmillerzx](https://github.com/dmillerzx) (**OutRun 2006**, **Castlevania: SotN**, **Diddy Kong Racing**, **Banjo-Kazooie**, **SSX 3**), or track automatic APK updates with [Obtainium-Emulation-Pack](https://github.com/dmillerzx/Obtainium-Emulation-Pack).

---

## Support

Every port I maintain stays free and open source. If this build saved you some tinkering or brought a favorite game back to your handheld, you can toss a tip toward my AI dev usage and extra Mali/Snapdragon test hardware on [GitHub Sponsors](https://github.com/sponsors/dmillerzx), [Ko-fi](https://ko-fi.com/dmillerzx), or [Buy Me a Coffee](https://buymeacoffee.com/dmillerzx). Zero pressure—just playing it and filing bug reports helps plenty.
