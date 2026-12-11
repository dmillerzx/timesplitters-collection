# Spike 3: TimeSplitters: Future Perfect Convergence Audit

**Goal:** Evaluate converging *TimeSplitters: Future Perfect* (`0x45410066`, NTSC-U Xbox, XDK 5849, plain D3D8) onto the shared [`external/DirectXbox-Recomp`](../external/DirectXbox-Recomp) runtime alongside *TimeSplitters 2* (`0x4553000A`, [`external/split2-recomp`](../external/split2-recomp)), cherry-picking high-value title-level enhancements from [`TheDoffman/timesplitters-future-perfect-pc`](https://github.com/TheDoffman/timesplitters-future-perfect-pc) (GPL-3.0).

---

## 1. Current Baseline in `external/DirectXbox-Recomp/titles/futureperfect`

Contrary to being an empty stub, `DirectXbox-Recomp` already carries a **substantial TSFP bring-up scaffold**:

| Artifact | Location | Observed State |
| :--- | :--- | :--- |
| **Title Entry & Boot** | [`titles/futureperfect/src/main.c`](../external/DirectXbox-Recomp/titles/futureperfect/src/main.c) | Entry point `0x0038024D`, full memory layout, kernel bridge, APU interrupt hook, fault handler setup. |
| **Manual Overrides** | [`titles/futureperfect/src/recomp_manual.c`](../external/DirectXbox-Recomp/titles/futureperfect/src/recomp_manual.c) | Hand-written replacement for `sub_000245C0` (MMX `memcpy` with computed `add ecx, imm; jmp ecx` slides). |
| **XMV Video Symbols** | [`config/extra_symbols/45410066.json`](../external/DirectXbox-Recomp/config/extra_symbols/45410066.json) | 5+ manually identified XMV playback symbols (`XMVPlaybackCreate` `0x00444A2D`, `XMVPlaybackDestroy`, `XMVPlaybackGetStreamInfo`, `XMVPlaybackCreateAudioStream`, `XMVPlaybackStart`) for `src/hle/hle_xmv.c`. |
| **ICALL / Thread Seeds** | [`config/seeds/45410066.json`](../external/DirectXbox-Recomp/config/seeds/45410066.json) | 9 verified runtime seeds (threads spawned after intro movie, object callbacks during 2401 intro cutscene). |
| **CMake Target** | [`titles/futureperfect/CMakeLists.txt`](../external/DirectXbox-Recomp/titles/futureperfect/CMakeLists.txt) | Links `xboxrecomp` umbrella target (D3D11 + Vulkan + SDL3), disables `/RTC1` for `fpo_leaf` lifted functions, enables `/bigobj /MP`. |

**Conclusion:** Strategy 1 (converging TSFP onto `DirectXbox-Recomp`) is **validated**. The hardest XDK-5849 XMV/ICALL/MMX-memcpy hurdles are already solved in `DirectXbox-Recomp`.

---

## 2. Divergence Analysis: `TheDoffman/timesplitters-future-perfect-pc`

`TheDoffman/timesplitters-future-perfect-pc` (GPL-3.0) forked an earlier `xboxrecomp` v0.9.0 snapshot (`vendor/ts3FPrecomp/source`) and diverged heavily in two distinct layers:

### A. Runtime-Level Divergences (DO NOT PORT)
- **Runtime Independence Rewrite (`src/native/`):** ~190+ files (`guest_execution_*`, `guest_io_*`, `guest_kernel_*`, `guest_virtual_memory.*`, `owned_arena.*`) replacing inherited `xboxrecomp` kernel/RTL code to remove upstream provenance.
- **Why skip:** `DirectXbox-Recomp` already has a clean, actively maintained C11 runtime with **Android split-library support (`cmake/android.cmake`)**, **ARM64 MMIO decoding (`mmio_decode_a64.h`)**, and **native D3D11 + Vulkan RHI**. Adopting `TheDoffman`'s runtime rewrite would forfeit Android support and force maintaining two separate runtimes.

### B. High-Value Title/Feature Enhancements (PORT TO `titles/tsfp/` & SHARED HUB)

| Feature Area | Source in `TheDoffman` | Convergence Complexity | Notes |
| :--- | :--- | :--- | :--- |
| **KBM & Mouse-Driven Menus** | `src/input/`, `patches/input/` | **Medium** | `DirectXbox-Recomp` already has `tests/input_mouse` and `recomp_pad.c`; adapt TSFP guest camera/menu cursor hooks. |
| **Widescreen, Ultrawide & FOV** | `src/graphics/pc_screen_space.h`, `src/gameplay/pc_camera.h` | **Low–Medium** | `DirectXbox-Recomp` has `src/config` widescreen resolution logic (`widescreen-and-resolution.md`); port TSFP-specific camera FOV/HUD aspect patches. |
| **High Frame Rate (60–240 FPS)** | `src/gameplay/pc_native_clock.h`, `pc_native_timing*` | **Medium–High** | Keep **60 Hz sim + Frame Interpolation** as default (required for XLink Kai compatibility); gate native >60 Hz sim behind non-XLink mode. |
| **Enhanced Texture Pack Loader** | `src/textures/texture_pack.*`, `texture_mode.*` | **Medium** | Can be generalized into a shared `DirectXbox-Recomp` RHI texture-replacement hook for both TS2 and TSFP. |
| **Post-Processing (SMAA / FXAA)** | `src/graphics/pc_smaa.inc`, `smaa_wrapper.hlsl`, `fxaa_resolve.h` | **Low–Medium** | Implement as an optional RHI post-pass in `rhi_d3d11.c` / `rhi_vulkan.c` (works for both TS2 & TSFP). |
| **XMV Video Playback** | `patches/media/` (FFmpeg) | **Low** | `DirectXbox-Recomp` already provides `src/video/` (Media Foundation on Windows) and `src/hle/hle_xmv.c` + `45410066.json`. Cross-platform POSIX/Android can use FFmpeg or software decode into RHI texture. |
| **Online Arcade & Story Co-op** | `src/network/`, `patches/network/` | **Medium** | `DirectXbox-Recomp` already has `xbox_nic.c` + `xbox_net_udp.c` (System Link over UDP + UPnP + `XboxLANKey`). |

---

## 3. Phase 1 Convergence Checklist

1. Copy/adapt `titles/futureperfect` into `titles/tsfp/` pointing at `external/DirectXbox-Recomp`.
2. Lift user-supplied TSFP NTSC-U ISO (`default.xbe`) using `XbSymbolDatabaseCLI` + `config/extra_symbols/45410066.json` + `config/seeds/45410066.json`.
3. Verify full boot-to-gameplay (2401 intro, Story, Arcade, Challenges, MapMaker, System Link) and log any remaining missing ICALL seeds.
4. Port KBM/mouse-menu hooks, FOV/HUD aspect fixes, and optional HD texture pack loader cleanly as title/RHI patches.
