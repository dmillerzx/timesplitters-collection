# TimeSplitters 2 & 3 Collection (All-Xbox Unified Stack)

An open-source (GPL-3.0) native collection framework unifying **TimeSplitters 2** and **TimeSplitters: Future Perfect** (Original Xbox editions) on a shared [`DirectXbox-Recomp`](external/DirectXbox-Recomp) runtime across **PC** (Windows/Linux/macOS/Steam Deck), **Android (ARM64)**, and **Xbox Series X|S Dev Mode (UWP)**.

## Architecture Highlights

- **Single Unified Runtime:** Built on `external/DirectXbox-Recomp` (C11, SDL3, native Direct3D 11 + Vulkan) with `external/split2-recomp` as the TS2 reference title.
- **XLink Kai Cross-Play Compatible:** Emulates the Xbox virtual NIC and runs XNet unchanged, with an `XLink-Safe` mode toggle that keeps client-side enhancements (4K/8x res, true widescreen, FOV, HD textures, frame interpolation, modern controls) while locking simulation tick to 60 Hz and enforcing retail asset parity.
- **Strict BYOD ("Bring Your Own Disc"):** This repository contains **zero** copyrighted game code, lifted game C, assets, keys, or binaries. Every target builds/unpacks locally from the user's own legally owned Original Xbox disc dumps.

## Repository Layout

- `external/DirectXbox-Recomp/` — Shared Xbox static recompilation toolkit and runtime (`rhi_d3d11`, `rhi_vulkan`, `xbox_kernel`, `xbox_apu`, `xbox_nv2a`, `xbox_net`, Android split-library pipeline).
- `external/split2-recomp/` — Reference TimeSplitters 2 static recompilation title project.
- `docs/` — [Session Handoff](docs/SESSION_HANDOFF.md), [Architecture Blueprint](docs/ARCHITECTURE.md), [Ultimate Restoration Plan](docs/ULTIMATE_RESTORATION_PLAN.md), and Phase 0 audits ([TSFP Convergence](docs/AUDIT_TSFP_CONVERGENCE.md), [Xbox Dev Mode UWP](docs/AUDIT_XBOX_UWP_SURFACE.md), [Android Multi-Title](docs/AUDIT_ANDROID_MULTI_TITLE.md)).
- `hub/` — Unified controller-first Collection Hub / Launcher.
- `titles/ts2/` & `titles/tsfp/` — Title-specific integrations, patches, and enhancement layers.
- `platforms/android/` & `platforms/xbox-uwp/` — Platform-specific host wrappers, packagers, and deployment scripts.
- `scripts/` — Environment verification and build automation.

## Quick Start (Environment Check)

Run the environment verification script from the repository root (PowerShell):

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\check_env.ps1
```

## License

Licensed under the **GNU General Public License v3.0** — see [LICENSE](LICENSE).
