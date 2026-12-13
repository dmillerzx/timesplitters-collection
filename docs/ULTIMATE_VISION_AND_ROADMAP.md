# TimeSplitters 2 & 3 Collection — Ultimate Vision & Public Release Roadmap

**North Star:** Deliver the **definitive way to play *TimeSplitters 2* and *TimeSplitters: Future Perfect*** outside of an official remaster—eliminating emulator input lag, sluggish legacy aiming, shader stutters, and platform lock-in while remaining strictly **BYOD** ("Bring Your Own Disc") and **XLink-Safe**.

---

## 1. The Five Pillars

### Pillar 1 — Zero-Lag Modern Controls & Input Feel
Emulated and backward-compatible Xbox releases suffer from legacy square deadzones, sluggish acceleration curves, and multi-frame input/display buffering.
- **Swapchain & Frame Latency:** Enforce `maxFrameLatency = 1` (single-frame queue) across `rhi_d3d11.c` and `rhi_vulkan.c` with immediate/adaptive presentation.
- **Modern Stick Aiming & Best-in-Class Mouse/Keyboard:**
  - *Done:* 2D radial deadzone rescaling (`0013`), configurable stick response curve (`0015`, `RECOMP_STICK_CURVE`, default `1.25`), 4 ms unsmoothed mouse look (`0015`, `RECOMP_MOUSE_RAW=1`), `mouse_look=1` + `mouse_sensitivity=100` Hub sync, `mouse:wheel_up` / `mouse:wheel_down` weapon cycling (`0014`), and WASD + Mouse FPS bindings (`configs/input_bindings_pc.json`).
  - *Next:* Direct camera-angle / 1:1 raw mouse-aim hook (bypassing virtual stick turn-rate ceiling) and per-weapon/zoom sensitivity scaling.
- **Handheld & Modern Gamepad Support:** Full SDL3 HIDAPI support (including BLE Xbox One/Series `045E:0B20` with independent triggers + rumble), Hall-effect handheld presets (`3200` deadzone on RP5), and **gyro aim** via SDL3 sensors.
- **Controller Identity Cache:** Cache SDL gamepad identity/port assignments in `recomp_pad.c` (`red_three` `0025` pattern) to avoid joystick-lock stalls during device scans.

### Pillar 2 — Remaster-Grade Visuals & Stutter-Free Performance
- **Async Shader & Pipeline Cache (`0012` Done):** Offload disk writes (`rhi_shader_cache.c`, `pcache_save()`) to a background writer thread so ARM64/handhelds never stall the guest lock on `fclose()`.
- **Worker-Thread Pipeline Compilation & Ubershaders:** Offload `vkCreateGraphicsPipelines` (`build_pipeline()`) off the render thread with a fallback ubershader (`red_three` `0020`/`0021`) and normalize `PipeKey` (`red_three` `0019`) to eliminate first-visit hitches in heavy scenes (e.g., TS2 Siberia on RP5).
- **True Widescreen & HUD Polish:** `HOR_PLUS` (TS2) and `NATIVE OWN_2D` (TSFP) with automatic HUD edge-anchoring (`red_three` `0010`), letterboxed cutscene fill (`0011`/`0017`), configurable FOV, and `1x–16x` forced Anisotropic Filtering (already wired in `d3d8_states.c` + Hub).
- **High-Refresh Frame Interpolation:** `frame_interp_2x` for 120 Hz+ PC/handheld displays (automatically bypassed in `XLink-Safe Mode` if needed for strict 60 Hz lock).

### Pillar 3 — Complete Cut Content & Title Update Parity (`xlink_safe: false`)
Every restoration is strictly BYOD (unlocked/patched from the user's own disc) and gated behind `RECOMP_XLINK_SAFE=0` so retail Xbox/`xemu` System Link lobbies never crash or desync.
- **TimeSplitters 2 (`0x4553000A`):**
  - *Done:* The Consultant (slot 126 / `chr 92` at `0x002BB800`) + `usa_restorations.json` table mapping.
  - *Next:* Resolve and expose disabled `cheats_table` slots (`0x002BDC20`, `0x002BDCE4`), hidden/cut Arcade arenas, *One on One* mode, story-only characters (~25), and the cut *Gothic* MapMaker tileset (cross-referencing *Crystal Cut* / `DISC_CUT_CONTENT_AUDIT.md`).
- **TimeSplitters: Future Perfect (`0x45410066`):**
  - *Done:* `unlock_all` (`0x0075AEF4`) + `usa_tables.json` section/xref inventory.
  - *Next:* Map character/arena/weapon/MapMaker tables in `.rdata`/`.data`, restore unused Arcade characters/weapons, lift MapMaker prop/bot budgets in Modern Mode, and investigate **Online Story Co-op** over Collection Relay.
- **Title Updates & Original Title Bug Fixes:** Audit and integrate any official Xbox Live Title Update fixes/content parity, and fix genuine bugs, crashes, softlocks, or audio/rendering regressions in the original Xbox releases where safe (gated behind `xlink_safe: false` if behavior affects retail System Link parity).

### Pillar 4 — First-Class Moddability & Community Longevity
To keep both titles alive for years, mods must be **non-destructive** (no repacking multi-GB `.pak` or `.iso` files):
- **File-Level Asset Override Layer (`RECOMP_MODS`, Built-In + Hub-Gated):** `DirectXbox-Recomp`'s `kernel_path.c` already supports `RECOMP_MODS` multi-mod stacking (`mods_walk_dir` + disc-overlay priority), and Collection Hub (`collection_config.c`) now automatically mounts `mods/<title>/` when present while clearing `RECOMP_MODS` in `XLink-Safe Mode`. Next: expose per-mod toggles in the Hub UI and document the `mods/<title>/` pack layout.
- **HD Texture Pack Loader:** Hash-based texture replacement with budgeted async prefetch (`red_three` `0022` pattern) so community 4K/AI-upscaled/hand-painted texture packs load without frame drops.
- **Shareable MapMaker & Custom Modes:** Import/export MapMaker maps as standalone shareable files (`.tsmap`) and expose JSON-driven roster, weapon, and ruleset overrides.

### Pillar 5 — Frictionless Multiplayer & Public Release Readiness
- **In-Hub Session Browser & Relay:** Pair `xlink_udp_bridge.py` with a controller-friendly in-Hub lobby browser (public/named/passworded sessions, `recompose` `118e019` pattern) supporting both **XLink Kai (XLink-Safe)** and **Collection-to-Collection** online play.
- **Multi-Platform Turnkey Distribution:**
  - **PC (Windows/Linux/Steam Deck/macOS):** Portable builds + `recomplauncher.json` integration (`red_two` pattern) + controller-friendly disc picker.
  - **Android ARM64 (RP5 / Odin / Handhelds):** Single APK dual-title launcher with TurnipZ + Turbo + Hall-effect control profiles.
  - **Xbox Series X|S Dev Mode (UWP):** Self-signed `.msix` packager (`package_msix.ps1`) + `uwp_bootstrap` (`{LocalState}` env, append logs, Device Portal chunked `.partN` reassembly via `split_for_device_portal.py`).
- **Rich Presence & Achievements:** Discord Rich Presence + RetroAchievements-compatible memory hooks (`red_two` pattern).

---

## 2. Immediate Execution Queue

1. **Zero-Lag & Perf (`P2c`):** `maxFrameLatency = 1` audit in `rhi_d3d11.c` / `rhi_vulkan.c`, worker-thread `build_pipeline()`, TS2 modern stick/mouse aiming hook, and live RP5 Siberia benchmark.
2. **Cut Content & Title Updates (`P3`):** Resolve TS2 `cheats_table` disabled entries (`0x002BDC20`, `0x002BDCE4`), map TSFP `.rdata`/`.data` roster/arena/MapMaker tables, and document Title Update deltas.
3. **Modding Foundation (`P4`):** Design & prototype `RECOMP_MOD_DIR` file/PAK override hook in `kernel_bridge.c` and HD texture replacement hook in `d3d8_resources.c`.
4. **Xbox Dev Mode UWP (`P2`):** Deploy `spike_mmio_d3d11.msix` when console is available and wire `uwp_bootstrap` into the UWP host entry point.
