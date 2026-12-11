# Spike 2: Android ARM64 Multi-Title Surface Audit

**Goal:** Audit [`external/DirectXbox-Recomp`](../external/DirectXbox-Recomp)'s existing Android pipeline and define the exact changes needed to ship a single copyright-free **TimeSplitters Collection APK** (`libmain.so` + on-device or PC-built `libts2.so` / `libtsfp.so`) for Snapdragon/Adreno (e.g., Retroid Pocket 5) and Mali handhelds.

---

## 1. What `DirectXbox-Recomp` Already Solves

Per [`docs/technical/android.md`](../external/DirectXbox-Recomp/docs/technical/android.md), [`cmake/android.cmake`](../external/DirectXbox-Recomp/cmake/android.cmake), and [`src/host/android_title.c`](../external/DirectXbox-Recomp/src/host/android_title.c):

- **Zero-Game-Code Split Architecture (`XBOXRECOMP_SPLIT_TITLE`):**
  - `libmain.so`: Links all engine static libraries (`WHOLE_ARCHIVE`: `xbox_kernel`, `xbox_d3d8`, `xbox_dsound`, `xbox_input`, `xbox_usb`, `xbox_apu`, `xbox_nv2a`, `xbox_video`, `xbox_hle`, `xbox_host`, `platform`, `xbox_config`, `xbox_net`) + `SDL3::SDL3` + `android` + `log`.
  - `libgame.so`: Lifted title C compiled on-device (or on PC) with `-fno-semantic-interposition` and linked with `-Wl,-Bsymbolic` against `libmain.so`.
  - `android_title.c` binds HLE function/variable slots (`hle_split_note`, `recomp_lookup`, `recomp_lookup_manual`, `recomp_title_symbol`, `recomp_title_main`) at `dlopen` time.
- **ARM64 Fault & Performance Engineering:**
  - `src/platform/mmio_decode_a64.h` handles ARM64 NV2A/APU/NIC MMIO fault decoding.
  - `RECOMP_GUEST_ONE_CPU=1` pins guest threads to the prime core (`cpu_capacity 1024`) while `w32_thread_unpin` frees host render/audio threads; `SDL_HINT_POLL_SENTINEL` is disabled to eliminate 70% idle loop spin.
- **On-Device Build Toolchain:**
  - `tools/android/fetch_deps.py` + `build_apk.py` bundles CPython 3.14.8, Zig 0.17.0 (`libzig.so`), `libxbsdbcli.so`, `libcapstone.so`, `libdxcompiler.so`, and `assets/buildkit.zip` (no Gradle required; builds with `javac`/`d8`/`aapt2`).
  - Proven 60 FPS on Snapdragon 8 Gen 3 (Adreno 750) for *TimeSplitters 2* (`split2-recomp/release/split2.json`).

---

## 2. Gaps & Changes Required for Multi-Title Collection

| Area | Current Single-Title Behavior | Collection Target Behavior |
| :--- | :--- | :--- |
| **Title Library Naming** | Hardcodes single `libgame.so` | Support `libts2.so` and `libtsfp.so` in app-private storage (`filesDir/titles/ts2/libgame.so`, `filesDir/titles/tsfp/libgame.so`). |
| **Clean Game Switching** | Single Activity, single `dlopen` lifetime | Run the game `SDLActivity` in a dedicated Android process (`android:process=":ts_game"`). Exiting a game terminates `:ts_game`, guaranteeing a 100% clean 64 MB guest RAM & static-global reset before returning to the Hub. |
| **Dual Recipe BuildKit** | `build_apk.py` packs one title recipe (`split2.json`) | Pack both `ts2.json` and `tsfp.json` recipes (seeds, `45410066.json` extra symbols, `tsfp` manual overrides) into `assets/buildkit.zip`. |
| **NDK 29 Compatibility** | Tested on NDK r26/r27 era | Local environment has **Android NDK `29.0.14206865`**; verify `fetch_deps.py` / `build_apk.py` CMake flags (`-DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26+`) and 16 KB page alignment (`-Wl,-z,max-page-size=16384`). |
| **Adreno 650 / Turnip Vulkan** | Tested on Adreno 750 | Validate `rhi_vulkan.c` on Snapdragon 865 / Adreno 650 (both stock Qualcomm Vulkan and Mesa Turnip): descriptor pool limits, scissor rect clamping (non-negative, within render target bounds), and persistent Vulkan pipeline cache (`rhi_shader_cache.c`) to prevent shader-compile stutter. |
| **PC-to-Android Builder** | On-device Zig build only | Add an optional PC script that cross-compiles `libts2.so` / `libtsfp.so` using NDK 29 on Windows and pushes via `adb push` to `<files>/libgame.so` (supported natively by `android_build.c`) for fast dev iteration and low-RAM devices. |
| **XLink Kai Bridge** | `RECOMP_SYSLINK=udp` | Expose `RECOMP_SYSLINK=udp` + remote LAN IP in the Android Hub so handhelds connect to a PC/Pi UDP-to-TAP XLink Kai bridge with zero root/VPN hacks. |
