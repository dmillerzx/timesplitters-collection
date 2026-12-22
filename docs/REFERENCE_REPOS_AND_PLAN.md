# Reference Repositories & Engineering Roadmap Alignment

This document captures actionable techniques from related static recompilation, UWP Xbox Dev Mode, and TimeSplitters projects, mapped directly onto our open milestones in [`SESSION_HANDOFF.md`](SESSION_HANDOFF.md).

---

## 1. DirectXbox-Recomp & ARM64/Vulkan Peers

### `Joshspeakman/recompose` (DirectXbox-Recomp fork — active ARM64/TSFP fixes)
- **Async Shader Cache Writer (`154b174`, `src/d3d/rhi_shader_cache.c`):** On ARM hosts, the drawing guest thread holds the guest lock during draws; synchronous `fclose()` / disk writes in `rhi_shader_cache` stall the vblank interrupt and DPCs for up to ~1s on first draws. Offloading shader/pipeline cache writes to a dedicated writer thread directly addresses ARM64 frame hitches (and applies equally to `pcache_save()` in `rhi_vulkan.c`).
- **System Link Non-Blocking Wake (`7a42593`, `src/kernel/kernel_bridge.c`):** Avoid waiting on the guest lock from the timer/NIC wake thread mid-frame, preventing 100 ms stalls on ARM64 hosts (explicitly observed in *TimeSplitters: Future Perfect*).
- **Online Session Browser & Relay (`118e019`, `4871de1`, `1d6af90`):** Public/named/passworded session listing in the launcher with Edgegap/Fly.io relay support alongside direct UDP/XLink.

### `vyanhursky/DefJamFFNY-recomp` (DirectXbox-Recomp title — performance & Stream 2)
- **Packet Batching & Fence Waiting (`0cb5607`, `d56e8f4`, `d3f8ed1`):** Batches NV2A pushbuffer/packet submissions and optimizes fence waits + Stream 2 caches across platforms — high-value reference for **P2c (TS2 RP5 Siberia perf)**.

### `TypingTurtle/red_three` & `gminustwo/red_two` (GameCube / Aurora — Vulkan & Widescreen)
- **Pipeline Key Normalization (`red_three` `0019-pipeline-key-unused-konst.patch`):** Zeroing unused stage/register fields in the pipeline key reduced Rogue Leader's cached pipelines ~3x (6,132 -> 2,123). Applicable to `d3d8_combiners.c` and `PipeKey` in `rhi_vulkan.c` to cut Adreno Turnip shader/pipeline permutations.
- **Multi-Threaded Pipeline Workers & Hybrid Ubershaders (`red_three` `0020`, `0021`, `0028`):** Replaces synchronous render-thread `build_pipeline()` calls with a worker pool + fallback ubershader so first-visit draws never hitch or pop in.
- **Controller Identity Cache (`red_three` `0025-controller-identity-cache.patch`):** Caches SDL gamepad identity/port assignments instead of taking SDL's joystick lock on every poll/event (avoids hundreds-of-ms stalls during background device scans). Applicable to `recomp_pad.c`.
- **Widescreen HUD Anchoring & Letterbox Fill (`red_three` `0009`, `0010`, `0011`, `0015`, `0017`, `0026`):** Automatic edge-anchoring for 2D HUD draws near left/right edges of 4:3 space + letterboxed cutscene zoom.
- **Forced Anisotropy (`red_three` `0030`) & Texture Prefetch (`0022`):** `rhi_vulkan.c` already wires `max_anisotropy` in sampler creation; exposing a `1x–16x` AF toggle in Collection Hub is straightforward.
- **Launcher & Android UX (`red_two`):** `recomplauncher.json` metadata and controller-friendly in-app disc browser.

---

## 2. Xbox Dev Mode (UWP) Peers

### `jajdp/melee-xbox` & `ikevik/sms-xbox-uwp`
- **AppContainer Bootstrap (Adopted):** Implemented in [`uwp_bootstrap.h`](../platforms/xbox-uwp/src/uwp_bootstrap.h) and [`uwp_bootstrap.c`](../platforms/xbox-uwp/src/uwp_bootstrap.c):
  - `LocalState` resolution from `GetTempPathW()` (`<pkg>\AC\Temp\` -> `..\..\LocalState\`).
  - Append-mode (`"a"`) unbuffered `stdout`/`stderr` redirection.
  - `recomp-env.txt` -> `_putenv_s()` so `RECOMP_*` variables work when `getenv()` would otherwise return `NULL`.
  - Chunked `.part1..N` reassembly paired with [`split_for_device_portal.py`](../platforms/xbox-uwp/scripts/split_for_device_portal.py) to bypass Device Portal's >900 MiB HTTP 500 upload limit.
- **Next UWP Enhancements to Borrow:**
  - **`{LocalState}` token expansion in `recomp-env.txt` (`sms-xbox-uwp` `9e1aa18`):** Allow `RECOMP_SAVE_DIR={LocalState}\saves` and `RECOMP_GAME_DIR={LocalState}\games\ts2` without hardcoding package family names, plus logging the console's LAN IP addresses on boot for System Link.
  - **UWP SDL3 Guards (`melee-xbox` `aurora-uwp.patch`):** Omit `SDL_INIT_HAPTIC` in `SDL_Init` under `WINAPI_FAMILY_APP` (fails fatally in UWP SDL3), and ensure recursive parent directory creation around `SDL_CreateDirectory`.
  - **AppContainer File Mapping & Capabilities:** `CreateFile2` + `CreateFileMappingFromApp` + `MapViewOfFileFromApp` for XISO/PAK reads; declare `internetClient`, `internetClientServer`, and `privateNetworkClientServer` in the UWP manifest for XLink/UDP System Link.
  - **Automated `.msix` Packager (`melee-xbox` `empaquetar_uwp.py`):** Automate `makeappx.exe` + `signtool.exe` with auto-incrementing manifest versions.

---

## 3. TimeSplitters Ecosystem Peers

### `Destinity13/TimeSplitters-2-Native-Recomp-Windows-Linux-SteamDeck` (*Crystal Cut*)
- **Renderer Perf:** Zero-copy picture path (shared Vulkan memory) and conditional post-effect passes (only run post-FX pass when an effect is enabled, for Steam Deck / handheld speed).
- **Cut-Content Reference:** Cross-reference restored PS2 *Crystal Cut* maps, characters, modes, and Gothic tileset findings against our NTSC-U Xbox disc manifest (`DISC_CUT_CONTENT_AUDIT.md`) under `xlink_safe: false`.

### `TheDoffman/timesplitters-future-perfect-pc`
- **TSFP Integration Reference:** Texture pack injection tooling, launcher/chat overlay UX, and experimental Story Co-op findings for **P3 (Ultimate Restorations)**.

---

## 4. Updated Priority Plan

1. **P2c — RP5 & ARM64 Perf (High Impact, Ready Now):**
   - Port/adapt **async shader & Vulkan pipeline cache writer** (`recompose` `154b174` pattern) into `rhi_shader_cache.c` and `rhi_vulkan.c`.
   - Audit `d3d8_combiners.c` + `rhi_vulkan.c` (`PipeKey`) for **unused state normalization** (`red_three` `0019` pattern) and **non-blocking System Link wake** (`recompose` `7a42593` pattern).
   - Add **controller identity caching** in `recomp_pad.c` (`red_three` `0025` pattern) and expose `1x–16x` **Anisotropic Filtering** in Collection Hub (`red_three` `0030` pattern).
   - Benchmark TS2 Siberia on connected RP5 (`ff152647`).
2. **P2 — Xbox Dev Mode (UWP) Completion:**
   - Add `{LocalState}` token expansion + LAN IP logging to `uwp_bootstrap.c` (`sms-xbox-uwp` `9e1aa18`).
   - Guard `SDL_INIT_HAPTIC` under `WINAPI_FAMILY_APP` (`melee-xbox`).
   - Deploy `build/xbox-spike/spike_mmio_d3d11.msix` on Xbox Series X|S Dev Mode and build the automated `.msix` packager (`makeappx` + `signtool`).
3. **P3 — XLink Kai & Ultimate Restorations:**
   - Verify `XboxLANKey` + `xlink_udp_bridge.py` against `xemu`/retail Xbox.
   - Continue auditing TS2/TSFP `.pak` manifests and `default.xbe` tables (`xlink_safe: false`) using *Crystal Cut* and *TSFP-PC* as cross-references.

---

## 5. Original Xbox TimeSplitters Ecosystem Deep-Dive (2026-12-17)

Focused audit of active **Original Xbox** static recompilation projects (PS2/GameCube recomps excluded). **Native Android TSFP status:** None of the 7 audited repos ship a working native Android TSFP port; `projects/timesplitters-collection` is currently the only unified native Android ARM64 TS2 + TSFP collection.

| Priority | Repo & Latest Activity | License | Key Xbox Architecture & Solved Problems | Action for Our TS2 + TSFP Ultimate |
| :---: | :--- | :--- | :--- | :--- |
| **1** | **[`lmplied/TSFPRecomp`](https://github.com/lmplied/TSFPRecomp)** (pushed `2026-10-22`, 5★) | GPL-3.0 | Xbox TSFP feel: world FOV (`cam+0x388u`), weapon FOV (`FP_MEMF(0x0047E298u) = weapon/45/view`), frame interpolation (incl. vertex-decl snapshot fix in `5eb36d3`), true mouse aim, menu mouse, FXAA (`d3d8_display.c` resolve), unordered float compare lifter fix (`d90c929` preventing TSFP NaN ray-walk hangs), 2-PC co-op + invite codes. Desktop-only. | **Adopted/Adapting:** World & weapon FOV hook in `tsfp_main_wrap.c`; `RECOMP_FRAME_INTERP` + `RECOMP_FPS_CAP` exposed in Android launcher & `qa_settings_matrix.py`. Next: port `d90c929` lifter NaN fix on next re-lift, evaluate FXAA resolve & co-op invite-code UX. |
| **2** | **[`TheDoffman/timesplitters-future-perfect-pc`](https://github.com/TheDoffman/timesplitters-future-perfect-pc)** (pushed `2026-12-04`, 180★) | GPL-3.0 | Most active TSFP PC integration (`launcher-1.8.5`, `chat-usability` sliders): 120/180/240 Hz high-FPS beta, relay-based Community Online without port forwarding, enhanced texture pack injection, F1 dev tools. Desktop-only. | **Borrow/Adapt:** `120 Hz` high-FPS + frame interpolation verified in `qa_settings_matrix.py`; relay-based Community Online (zero port-forwarding) and texture-pack injection patterns queued for P3. |
| **3** | **[`Pyro1992/tsfp-xbox-nx2`](https://github.com/Pyro1992/tsfp-xbox-nx2)** (pushed `2026-12-14`, 2★) | MIT | Active ARM64 console port (Switch 2 `libounce`/`OunceVK`): GPU-scaled movie overlay (`c1ab250`), dynamic resolution + 120Hz VRR (`930116f`), 6-core thread spreading (`e17ea8b`, Switch-specific), 4-controller support (`82eb450`). | **Audited:** GPU movie overlay already covered by `d3d8_movie.c`; `RECOMP_DYN_RES` + `1.5x` preset exposed in Android launcher. Switch 6-core pinning (`e17ea8b`) is Switch-only (Android EAS schedules Snapdragon 865). |
| **4** | **[`phobos665/split2-recomp`](https://github.com/phobos665/split2-recomp)** (pushed `2026-11-02`, 85★) | GPL-3.0 | Xbox TS2 on `DirectXbox-Recomp` (`a316171`) with Android APK CI (`b352129`, `8034e7c`, `5c37994`), frame interpolation, `ts2_menus=43`, UPnP System Link. TS2-only (no TSFP). | **Track/Compare:** Monitor Android CI, `ts2_menus=43` menu detection, and UPnP System Link ideas against our `DirectXbox-Recomp` fork. |
| **5** | **[`nemonicicon/ts3FPrecomp`](https://github.com/nemonicicon/ts3FPrecomp)** (pushed `2026-10-03`, 2★) | GPL-3.0 | Foundational TSFP Xbox recomp fixes: `oFog` (`b15d2d7`), `SetFormat`/`SetFrequency` (`57adbcd`), 3D voice distance (`89f4047`), EEPROM (`5f2c76a`), `Swap` (`b0f05bd`), alpha-only clear (`a6ba629`). Desktop-only. | **Audit:** Cross-check `oFog`, alpha-only clear, and 3D voice distance against our `DirectXbox-Recomp` runtime for any remaining TSFP edge cases. |
| **6** | **[`NeilSeligmann/tsfp-recomp`](https://github.com/NeilSeligmann/tsfp-recomp)** (pushed `2026-10-09`, 8★) | GPL-3.0 | TSFP Xbox recomp snapshot (`dd3f062`) with NV2A-to-Vulkan + SDL3. Desktop-only. | **Reference:** Secondary reference for NV2A-to-Vulkan TSFP shader/combiner edge cases. |
| **7** | **[`phobos665/Split-Again-Recomp`](https://github.com/phobos665/Split-Again-Recomp)** (pushed `2026-09-21`, 2★) | No license file | TS2 import from `split2-recomp`. | **Reference only** (no explicit license file; use `split2-recomp` GPL-3.0 instead). |
| **Dolphin / PCSX2 / Xemu TS2 & TSFP Notes** | N/A (Reference) | Naive widescreen hacks cause edge culling pop-in (our `HOR_PLUS` reg-60 & `NATIVE OWN_2D` avoid this); NeoTokyo cloaking/scope alpha layers & NV2A combiner blending remain key visual QA checkpoints. |
