# Session Handoff — TimeSplitters 2 & 3 Collection

Use this file to resume immediately in a new session or on a different model with zero re-discovery.

---

## 1. Current State & Verified Baseline

- **Architecture:** All-Xbox Unified Stack ([`ARCHITECTURE.md`](ARCHITECTURE.md)) on [`external/DirectXbox-Recomp`](../external/DirectXbox-Recomp) (GPL-3.0, C11, SDL3, D3D11 + Vulkan) + [`external/split2-recomp`](../external/split2-recomp). See [`ULTIMATE_VISION_AND_ROADMAP.md`](ULTIMATE_VISION_AND_ROADMAP.md) for the full 5-pillar public release blueprint (controls, perf, cut content, moddability, multiplayer).
- **Patches Applied to `external/DirectXbox-Recomp`** (reproducible under `patches/directxbox-recomp/`):
  1. [`0001-fix-xaudio2-com-race-and-gain.patch`](../patches/directxbox-recomp/0001-fix-xaudio2-com-race-and-gain.patch) — Fixes ~30% XAudio2 `CoInitializeEx` `RPC_E_CHANGED_MODE` init failure and raises `RECOMP_AUDIO_GAIN` ceiling to `2.0`.
  2. [`0002-winmm-ble-xbox-pad-fallback.patch`](../patches/directxbox-recomp/0002-winmm-ble-xbox-pad-fallback.patch) — Adds Windows `winmm` (`joyGetPosEx`) fallback in `recomp_pad.c` (plus trigger axis fallback & negative `Sint16` SDL trigger clamp) for Bluetooth LE Xbox One controllers (`VID 0x045E, PID 0x0B20`).
  3. [`0001-win32-hidapi-allow-ble-xboxone.patch`](../patches/sdl3/0001-win32-hidapi-allow-ble-xboxone.patch) — Allows SDL3's HIDAPI Xbox One driver to attach to Bluetooth `\\?\HID#` endpoints on Windows (full 6-axis + independent `LT`/`RT` triggers + rumble; verified `pad 1 connected: Xbox One S Controller`).
  4. [`0003-fix-stream-setformat-and-2d-frequency.patch`](../patches/directxbox-recomp/0003-fix-stream-setformat-and-2d-frequency.patch) — Adds `IDirectSoundStream_SetFormat` (`0x00408C2D`→`0x00408BBB`) and fixes `hle_ds3d_mix` skipping 2D `SetFrequency` overrides (verified TSFP 32 kHz music + `+6 ms` steady drift).
  5. [`0004-prefer-dgpu-and-modern-xbox-controls.patch`](../patches/directxbox-recomp/0004-prefer-dgpu-and-modern-xbox-controls.patch) — Selects highest-VRAM hardware DXGI adapter (`NVIDIA RTX A2000 Laptop GPU`, dropping TS2 2x `rest of frame` from `18.28 ms` / `6.68 ms present` on Intel UHD to `11.23 ms` / `0.33 ms present`, ~85 FPS uncapped) and swaps `black` (`RB`) / `white` (`LB`) defaults to match modern Xbox Backward Compatibility.
  6. [`0005-preserve-xbox-clear-channel-mask.patch`](../patches/directxbox-recomp/0005-preserve-xbox-clear-channel-mask.patch) — Preserves NV2A RGBA clear channel masks in `d3d8_clear.c` (committed in `3b2801e`).
  7. [`0006-widescreen-own-2d.patch`](../patches/directxbox-recomp/0006-widescreen-own-2d.patch) — Adds `OWN_2D` option to `recomp_title_widescreen` (`NATIVE OWN_2D` for TSFP, `HOR_PLUS REGISTER 60` for TS2; committed in `3b2801e`).
  8. [`0007-sync-slot-vertex-shader-reload.patch`](../patches/directxbox-recomp/0007-sync-slot-vertex-shader-reload.patch) — Syncs live slot-backed vertex shader selection on `LoadVertexShaderProgram` (committed in `3b2801e`).
  9. [`0008-android-adrenotools-turnip-loader.patch`](../patches/directxbox-recomp/0008-android-adrenotools-turnip-loader.patch) — Integrates `libadrenotools` (`platforms/android/third_party/adrenotools`) into `xbox_d3d8` + `android_main.c` + `rhi_vulkan.c` to load Mesa Turnip (`RECOMP_ADRENO_DRIVER`) + `adrenotools_set_turbo(true)` for Vulkan 1.3 1080p60 on Adreno 650.
  10. [`0009-android-multititle-launcher.patch`](../patches/directxbox-recomp/0009-android-multititle-launcher.patch) — Adds controller-navigable 2-game **TS Collection** picker + `100% Unlock Test Profile` toggle (with isolated `test_saves_100pct/<title>`) to `SetupActivity.java`, `RecompActivity.java`, and `android_main.c`.
  11. [`0010-runtime-widescreen-title-profile.patch`](../patches/directxbox-recomp/0010-runtime-widescreen-title-profile.patch) — Adds `recomp_widescreen_set_title_profile(mode, own_2d, proj_reg)` so split-title Android builds (`libts2.so` / `libtsfp.so`) set their own `HOR_PLUS`/`NATIVE OWN_2D` profile at startup instead of inheriting `libmain.so`'s compile-time defaults.
  12. [`0011-combiners-program-ofog-when-fogenable-off.patch`](../patches/directxbox-recomp/0011-combiners-program-ofog-when-fogenable-off.patch) — Preserves vertex program `oFog` in `d3d8_combiners.c` when `D3DRS_FOGENABLE` is `FALSE` (fixing TSFP's flat/white/tan first-person weapon & hands and black character-select turntable silhouette while keeping fixed-function `fog_enable=0`).
  13. [`0012-async-shader-cache-writer.patch`](../patches/directxbox-recomp/0012-async-shader-cache-writer.patch) — Offloads `rhi_shader_cache_put()` and `rhi_cache_file_write()` (`pcache_save()`) to a background writer thread with `atexit` drain, preventing ARM64 guest-lock stalls during disk writes.
  14. [`0013-radial-deadzone-and-low-latency-d3d11.patch`](../patches/directxbox-recomp/0013-radial-deadzone-and-low-latency-d3d11.patch) — Adds radial stick deadzone rescaling in `input_bindings.c` (`RECOMP_RADIAL_DEADZONE=0` fallback) and `IDXGIDevice1::SetMaximumFrameLatency(1)` in `rhi_d3d11.c` (`RECOMP_MAX_FRAME_LATENCY` override).
  15. [`0014-mouse-wheel-bindings.patch`](../patches/directxbox-recomp/0014-mouse-wheel-bindings.patch) — Adds `mouse:wheel_up` / `mouse:wheel_down` (40 ms pulse latch) across `host_sdl.c`, `hle_d3d8.c`, and `input_bindings.c`, wired to weapon cycling in `configs/input_bindings_pc.json`.
  16. [`0015-stick-curve-and-raw-mouse-look.patch`](../patches/directxbox-recomp/0015-stick-curve-and-raw-mouse-look.patch) — Adds configurable radial stick response curve (`RECOMP_STICK_CURVE` / `stick_curve`, default `1.25`) and 4 ms unsmoothed mouse look (`RECOMP_MOUSE_RAW` / `mouse_raw`, default `1`) in `input_bindings.c`.
- **XMV Cutscene Playback:** [`scripts/fetch_ffmpeg.ps1`](../scripts/fetch_ffmpeg.ps1) installs BtbN FFmpeg LGPL shared build into `external/DirectXbox-Recomp/third_party/ffmpeg` (`xbox_video: XMV movies through FFmpeg`).
- **Disc Cut-Content Audit:** [`scripts/inspect_paks.py`](../scripts/inspect_paks.py) & [`DISC_CUT_CONTENT_AUDIT.md`](DISC_CUT_CONTENT_AUDIT.md) (verified 68 TS2 PAKs / 318 character meshes / 3 Gothic tileset refs; 403 TSFP PAKs / 6 MapMaker tilesets).

### Component Build & Test Status

| Component | Path | Status | Notes |
| :--- | :--- | :--- | :--- |
| **PC Runtime** | `build/pc-runtime/` | **Built & Passed** | `XbSymbolDatabaseCLI.exe` + `xboxrecomp_engine` + `20/20` `ctest` pass. |
| **TimeSplitters 2** | `titles/ts2/`, `scripts/build_ts2.py` | **Built & Passed** | USA (`0x4553000A`, entry `0x001CEF99`); `ts2_main_wrap.c` adds `RECOMP_UNLOCK_ALL`/`unlock_all` (`0x0035F228=1`, `0x0035F22C[0..7]=1`), `RECOMP_RESTORATIONS`/`restorations` (unlocks The Consultant slot 126 / `chr 92` at `0x002BB800`, strictly bypassed when `RECOMP_XLINK_SAFE`/`xlink_safe` is active), + USA table maps (`usa_tables.json`, `usa_restorations.json` tagged `xlink_safe: false`). |
| **TS: Future Perfect** | `titles/tsfp/`, `scripts/build_tsfp.py` | **Built & Passed** | USA (`0x45410066`, entry `0x0038024D`, XDK `5849`); `tsfp_main_wrap.c` adds `RECOMP_UNLOCK_ALL`/`unlock_all` (`0x0075AEF4=1`); `SetFormat` + `SetFrequency` thunks bound; `slot256_32000_2ch_16` + `+6 ms` drift verified; `scripts/map_tsfp_usa_tables.py` -> `titles/tsfp/config/usa_tables.json`. |
| **Collection Hub** | `hub/` | **Built & Passed** | Graphical SDL3 Hub (`build/hub/Release/ts_collection_hub.exe`, `hub_config_test` 1/1 pass); unified `%APPDATA%\xboxrecomp\titles\<ID>.conf` live sync + `RECOMP_*` launch overrides (`mouse_look=1`, `mouse_sensitivity=100`, `anisotropy=16`, `frame_cap=adaptive`, `res_scale=0` AUTO, `RECOMP_MODS` auto-mounted from `mods/<title>/` and cleared in `XLink-Safe Mode`); auto-seeds `configs/input_bindings_pc.json` (`4000` deadzone + Xbox pad & WASD/Mouse FPS) if missing; per-game `100% TEST PROFILE` toggles with isolated `test_saves_100pct/<title>` save dir. |
| **XLink UDP Switch** | `scripts/xlink_udp_bridge.py` | **Self-Tested** | Layer-2 Ethernet-frame UDP learning switch (`--self-test` PASS) for PC/Android/Xbox/xemu cross-play. |
| **Android ARM64 APK** | `platforms/android/scripts/build_apk.ps1`, `deploy_rp5.ps1` | **Built & Verified on RP5** | NDK 29 (`arm64-v8a`, Vulkan+DXC Bionic + `libadrenotools` hooks) `libmain.so`, `libts2.so`, `libtsfp.so` packaged into `build/android-arm64/out/ts_collection_android.apk` (17.8 MB, 16KB aligned, `apksigner` verified). RP5 (`ff152647`) verified 2-game launcher + `100% Unlock Test Profile` + both titles in 16:9 at `3x` (`1920x1440`) on `TurnipZ 0.3.0` + Turbo: TSFP `60.2 fps` (`NATIVE OWN_2D` 16:9 fixed), TS2 `37–60 fps` (`11–27 ms` in open Siberia); `input_bindings_rp5.json` (`3200` dz) + `RECOMP_TOUCH_CONTROLS=off`. |
| **Xbox Dev Mode UWP** | `platforms/xbox-uwp/` | **Built & Tested** | Spike 1 (`spike_mmio_d3d11.msix`), split-title loader (`uwp_split_title`), AppContainer bootstrap (`uwp_bootstrap`: `LocalState`, append logs, `recomp-env.txt`, `.partN` reassembly) + `split_for_device_portal.py` (`2/2` ctest pass). |
| **Parallel QA Matrix** | `scripts/qa_settings_matrix.py` | **22/22 PASS** | Isolated 3-lane parallel verification (`hub:ctest`, `uwp:ctest`, `xlink:self-test`, + TSFP/TS2 config, FOV, 16:9 side-HUD/scope, & restoration modes). |

---

## 2. Prioritized Next-Task Queue

1. **P0 — Completed:**
   - Default `build/hub`, `build/ts2`, and `build/tsfp` builds all synced with latest engine fixes; temporary `-next` directories removed; [`scripts/apply_patches.ps1`](../scripts/apply_patches.ps1) added for idempotent patch verification/application.
   - Pending user feedback on Bluetooth Xbox One (`045E:0B20`) sticks/triggers and TSFP audio speed.
2. **P1 — Completed (PC Audio/Controller/Video/Hub Parity):**
   - Native SDL3 BLE Xbox One HIDAPI + `winmm` fallback (`045E:0B20` full 6-axis + triggers + rumble), FFmpeg XMV movie playback, TSFP `SetFormat` + 2D `SetFrequency` (32 kHz music + `+6 ms` drift), and Hub `.conf` sync all implemented and verified.
3. **P2 — Hardware Spikes (Xbox Dev Mode & Android RP5 APK):**
   - Deploy `build/xbox-spike/spike_mmio_d3d11.msix` to Xbox Series X|S Dev Mode (Green = SEH MMIO works; Red = use lifter-inline MMIO).
   - **RP5 Spike Completed (`ff152647`):** `ts_collection_android.apk` + `libts2.so` deployed via `platforms/android/scripts/deploy_rp5.ps1`, bound `141/141` engine slots, loaded XBE, detected SDL3 `Xbox Wireless Controller`, and streamed DSound audio; stock Adreno 650 driver reports Vulkan 1.1 while `rhi_vulkan.c` requires Vulkan 1.3.
   - **P2b — Completed (RP5 Adreno 650 TurnipZ + Turbo, Dual-Title Launcher & Controls):** Integrated `libadrenotools` (`0008`), dual-title Android launcher + `100% Unlock Test Profile` (`0009`), per-title runtime widescreen profile (`0010`, fixing TSFP 16:9 `NATIVE OWN_2D`), Auto-Native resolution scaling (`0 = AUTO`), and device-tuned controls (`input_bindings_pc.json`, `input_bindings_rp5.json`).
   - **P2c — Completed & Verified on RP5 (`0012` + `0016` + `0017`):**
     - **TSFP Graphics (Fixed in `0011`):** Root-caused via `d3d8_replay.exe` (`r_r0` intact, `fog_factor=1.0` forced by `fog_enable=0` overriding vertex program `oFog`); fixed in `d3d8_combiners.c` and verified textured/lit in `d3d8_replay.exe` + `ts_collection_android.apk` on RP5 (`60.0 fps`).
     - **TS2 RP5 Perf (`0012` + `0016` + `0017-rp5-perf-screencopy-rtv-pbsync-scissor.patch`):** Async shader/pipeline cache writer (`0012`), `PipeKey` unused state normalization (`rhi_vulkan.c`), non-blocking System Link wake (`kernel_bridge.c` / `xbox_GuestLockTryEnter`), controller identity cache (`recomp_pad.c`), `hle_d3d8_push_constants_sync` fast-exit (`1.99 ms` -> `0.77–0.95 ms/f`), `copy_to_texture` RTV caching (eliminating 5x/f `vkCreateImageView`/`vkDestroyImageView`), and `d3d8_GetScissor` inclusive-edge expansion (`639,479` -> `640,480`, verified `x=639` pixel match on `ts2_ig1.d3dcap`). Verified `qa_settings_matrix.py` (`22/22 PASS`), rebuilt Android `.so`/APK (`17.8 MB`), and deployed `-Preset 2x` to RP5 (`ff152647`) with `RECOMP_AUDIO_GAIN=0` safeguard in `deploy_rp5.ps1` (`60.0 fps`, `[AUDIO] health` active).
     - **Ecosystem Audit (2026-12-17):** Audited 7 Xbox-only repos (`phobos665/split2-recomp`, `phobos665/Split-Again-Recomp`, `lmplied/TSFPRecomp`, `NeilSeligmann/tsfp-recomp`, `TheDoffman/timesplitters-future-perfect-pc`, `nemonicicon/ts3FPrecomp`, `Pyro1992/tsfp-xbox-nx2`) in [`REFERENCE_REPOS_AND_PLAN.md`](REFERENCE_REPOS_AND_PLAN.md).
     - **16:9 Side-HUD/Scope, FOV, Viewfinder & Menu-Side Fix (`0018`):** Added 16:9 side-HUD/sniper scope anchoring + independent world/weapon FOV controls (`22/22` `qa_settings_matrix.py` PASS). From RP5 human combat capture (`03120.d3dcap` / `02760.d3dcap`), root-caused and fixed: (1) Sci-Fi Assault Rifle black viewfinder (`d3d8_device.c` / `d3d8_screencopy.c` — pre-clear `CopyBackBufferRectToTexture` draws were squeezed/shifted by 16:9 2D placement), (2) detached gold bullet (`deploy_rp5.ps1` now sets `RECOMP_WIDESCREEN_2D=side`), (3) `4:3` bloom/haze edge (`case XBOX_D3D8_2D_SIDE` checks `d3d8_draw_escapes_squeeze()`), (4) `RECOMP_DYN_RES=1` (`1280x960 <-> 960x720` pre-allocated fallback with hysteresis in `d3d8_device.c`), and (5) Deathmatch/matchmaking menu text misalignment (`two_d_side_anchor` requires `d3d8_display_had_3d()` and `0.25`/`0.75` outer-quarter thresholds so pure 2D menus stay centered). Exported `patches/directxbox-recomp/0018-ts2-viewfinder-unsqueezed-and-dyn-res.patch`, rebuilt Android libs + APK (`17.8 MB`), and deployed `-Preset 2x` to RP5 (`ff152647`).
4. **P3 — XLink Kai & Ultimate Restorations:**
   - Verify `XboxLANKey` + UDP-to-TAP bridge against `xemu`/retail Xbox on XLink Kai.
   - **Phase 4C (Defense-in-Depth `xlink_safe: false`):** `hub/src/collection_config.c`, `ts2_main_wrap.c`, `usa_restorations.json`, and `qa_settings_matrix.py` now enforce and verify `RECOMP_XLINK_SAFE`/`xlink_safe` runtime bypass even if `restorations=1` is set. Continue auditing TS2 & TSFP `.pak` manifests and `default.xbe` tables for additional `xlink_safe: false` cut-content restorations ([`ULTIMATE_RESTORATION_PLAN.md`](ULTIMATE_RESTORATION_PLAN.md)).

---

## 3. Quick-Resume Verification Commands

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\check_env.ps1
python scripts\qa_settings_matrix.py --workers 3 --seconds 12
```
