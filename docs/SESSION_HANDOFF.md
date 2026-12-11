# Session Handoff — TimeSplitters 2 & 3 Collection

Use this file to resume immediately in a new session or on a different model with zero re-discovery.

---

## 1. Current State & Verified Baseline

- **Architecture:** All-Xbox Unified Stack ([`ARCHITECTURE.md`](ARCHITECTURE.md)) on [`external/DirectXbox-Recomp`](../external/DirectXbox-Recomp) (GPL-3.0, C11, SDL3, D3D11 + Vulkan) + [`external/split2-recomp`](../external/split2-recomp).
- **Patches Applied to `external/DirectXbox-Recomp`** (reproducible under `patches/directxbox-recomp/`):
  1. [`0001-fix-xaudio2-com-race-and-gain.patch`](../patches/directxbox-recomp/0001-fix-xaudio2-com-race-and-gain.patch) — Fixes ~30% XAudio2 `CoInitializeEx` `RPC_E_CHANGED_MODE` init failure and raises `RECOMP_AUDIO_GAIN` ceiling to `2.0`.
  2. [`0002-winmm-ble-xbox-pad-fallback.patch`](../patches/directxbox-recomp/0002-winmm-ble-xbox-pad-fallback.patch) — Adds Windows `winmm` (`joyGetPosEx`) fallback in `recomp_pad.c` for Bluetooth LE Xbox One controllers (`VID 0x045E, PID 0x0B20`) skipped by SDL3 HIDAPI/XInput.
  3. [`0001-win32-hidapi-allow-ble-xboxone.patch`](../patches/sdl3/0001-win32-hidapi-allow-ble-xboxone.patch) — Allows SDL3's HIDAPI Xbox One driver to attach to Bluetooth `\\?\HID#` endpoints on Windows (full 6-axis + independent `LT`/`RT` triggers + rumble; verified `pad 1 connected: Xbox One S Controller`).
  4. [`0003-fix-stream-setformat-and-2d-frequency.patch`](../patches/directxbox-recomp/0003-fix-stream-setformat-and-2d-frequency.patch) — Adds `IDirectSoundStream_SetFormat` (`0x00408C2D`→`0x00408BBB`) and fixes `hle_ds3d_mix` skipping 2D `SetFrequency` overrides (verified TSFP 32 kHz music + `+6 ms` steady drift).
- **XMV Cutscene Playback:** [`scripts/fetch_ffmpeg.ps1`](../scripts/fetch_ffmpeg.ps1) installs BtbN FFmpeg LGPL shared build into `external/DirectXbox-Recomp/third_party/ffmpeg` (`xbox_video: XMV movies through FFmpeg`).
- **Disc Cut-Content Audit:** [`scripts/inspect_paks.py`](../scripts/inspect_paks.py) & [`DISC_CUT_CONTENT_AUDIT.md`](DISC_CUT_CONTENT_AUDIT.md) (verified 68 TS2 PAKs / 318 character meshes / 3 Gothic tileset refs; 403 TSFP PAKs / 6 MapMaker tilesets).

### Component Build & Test Status

| Component | Path | Status | Notes |
| :--- | :--- | :--- | :--- |
| **PC Runtime** | `build/pc-runtime/` | **Built & Passed** | `XbSymbolDatabaseCLI.exe` + `xboxrecomp_engine` + `20/20` `ctest` pass. |
| **TimeSplitters 2** | `titles/ts2/`, `scripts/build_ts2.py` | **Built & Passed** | USA (`0x4553000A`, entry `0x001CEF99`); `build/ts2/Release/ts2_recomp.exe` synced with latest engine fixes. |
| **TS: Future Perfect** | `titles/tsfp/`, `scripts/build_tsfp.py` | **Built & Passed** | USA (`0x45410066`, entry `0x0038024D`, XDK `5849`); `SetFormat` + `SetFrequency` thunks bound; `slot256_32000_2ch_16` + `+6 ms` drift verified. |
| **Collection Hub** | `hub/` | **Built & Passed** | Graphical SDL3 Hub (`hub_config_test` 1/1 pass); writes `<RECOMP_USER_DIR>/titles/<ID>.conf` on launch (`build/hub-next` verified while user Hub open). |
| **XLink UDP Switch** | `scripts/xlink_udp_bridge.py` | **Self-Tested** | Layer-2 Ethernet-frame UDP learning switch (`--self-test` PASS) for PC/Android/Xbox/xemu cross-play. |
| **Android ARM64 Libs** | `platforms/android/scripts/build_android_libs.ps1` | **Built & Verified** | NDK 29 (`arm64-v8a`, Vulkan+DXC, 16KB aligned) `libmain.so`, `libts2.so`, `libtsfp.so` (`AArch64` ELF64 + `recomp_title_main`/`recomp_lookup` verified). |
| **Xbox Dev Mode Spike 1** | `platforms/xbox-uwp/spike_mmio_d3d11/` | **MSIX Built** | `build/xbox-spike/spike_mmio_d3d11.msix` tests `VirtualAllocFromApp(PAGE_NOACCESS)` + SEH MMIO + D3D11 `CreateSwapChainForCoreWindow`. |
| **Autonomous QA** | `scripts/auto_test.py` | **Active** | Non-intrusive background runner (`RECOMP_WINDOW_BACKGROUND=1`, `RECOMP_MUTE=1`, `RECOMP_INPUT_SEQ`, `RECOMP_AUDIO_CAPTURE`). |

---

## 2. Prioritized Next-Task Queue

1. **P0 — Completed:**
   - Default `build/hub`, `build/ts2`, and `build/tsfp` builds all synced with latest engine fixes; temporary `-next` directories removed; [`scripts/apply_patches.ps1`](../scripts/apply_patches.ps1) added for idempotent patch verification/application.
   - Pending user feedback on Bluetooth Xbox One (`045E:0B20`) sticks/triggers and TSFP audio speed.
2. **P1 — Completed (PC Audio/Controller/Video/Hub Parity):**
   - Native SDL3 BLE Xbox One HIDAPI + `winmm` fallback (`045E:0B20` full 6-axis + triggers + rumble), FFmpeg XMV movie playback, TSFP `SetFormat` + 2D `SetFrequency` (32 kHz music + `+6 ms` drift), and Hub `.conf` sync all implemented and verified.
3. **P2 — Hardware Spikes (Xbox Dev Mode & Android RP5 APK):**
   - Deploy `build/xbox-spike/spike_mmio_d3d11.msix` to Xbox Series X|S Dev Mode (Green = SEH MMIO works; Red = use lifter-inline MMIO).
   - Wrap `libmain.so` + `libts2.so`/`libtsfp.so` into a multi-title Android APK (`DirectXbox-Recomp/tools/android/build_apk.py`) and test on connected Retroid Pocket 5 (`adb`).
4. **P3 — XLink Kai & Ultimate Restorations:**
   - Verify `XboxLANKey` + UDP-to-TAP bridge against `xemu`/retail Xbox on XLink Kai.
   - Audit TS2 & TSFP `.pak` manifests and implement `xlink_safe: false` cut-content restorations ([`ULTIMATE_RESTORATION_PLAN.md`](ULTIMATE_RESTORATION_PLAN.md)).

---

## 3. Quick-Resume Verification Commands

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\check_env.ps1
python scripts\auto_test.py --title tsfp --seconds 12 --seq "5000:start,8000:a"
python scripts\auto_test.py --title ts2 --seconds 12 --seq "5000:start,8000:a"
```
