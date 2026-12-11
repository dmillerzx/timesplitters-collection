# TimeSplitters 2 & 3 Collection — Master Architecture Blueprint

## 1. Core Architectural Choice: All-Xbox Unified Stack

Both **TimeSplitters 2** (`0x4553000A`) and **TimeSplitters: Future Perfect** (`0x45410066`) target the **Original Xbox** editions running on a single shared [`DirectXbox-Recomp`](../external/DirectXbox-Recomp) C11 runtime:
- **1 Engine, 2 Titles:** Eliminates maintaining separate PS2 (`MIPS`/`VU1`/`GS`) and Xbox (`x86`/`D3D8`/`NV2A`) runtimes across 3 platforms.
- **Native Graphics Per Target:** `rhi_d3d11.c` serves Windows PC and Xbox Dev Mode UWP natively; `rhi_vulkan.c` serves Linux, Steam Deck, macOS (MoltenVK), and Android ARM64 natively.

---

## 2. Cross-Platform Game Switching & BYOD Packaging

Every platform enforces **strict BYOD ("Bring Your Own Disc")** — zero copyrighted game code or assets are ever shipped — and isolates guest 64 MB RAM state when switching between TS2, TSFP, and the Collection Hub:

| Platform | Graphics Backend | Game Module Format | Hub ↔ Game Switching | BYOD Build / Import Flow |
| :--- | :--- | :--- | :--- | :--- |
| **PC (Win/Linux/Mac/Deck)** | D3D11 (Win) / Vulkan | Native executables (`ts2_recomp`, `tsfp_recomp`) | Hub spawns child process | User imports ISOs/folders in Hub; built locally once. |
| **Android (ARM64)** | Vulkan + SDL3 | `libmain.so` (APK) + `libts2.so` / `libtsfp.so` | Separate `:ts_game` process killed on exit | SAF ISO picker → on-device Zig build (or PC NDK builder + `adb push`). |
| **Xbox Dev Mode (UWP x64)** | Native D3D11 (`CoreWindow`) | `ts2.dll` + `tsfp.dll` inside local `.msix` (`LoadPackagedLibrary`) | `CoreApplication::RequestRestartAsync` | PC-side `.msix` Builder lifts & compiles from ISOs → self-signed deploy via Device Portal. |

---

## 3. XLink Kai Compatibility & "XLink-Safe Mode"

`DirectXbox-Recomp` emulates the Xbox virtual NIC (`src/kernel/xbox_nic.c`) and runs retail XNet (`UDP 3074`, Diffie-Hellman + 3DES via `xbox_crypto_soft.c`) unchanged. This enables cross-play with **stock Original Xbox, Xbox 360, Xbox Series X|S Back-Compat, and `xemu`** users on XLink Kai.

Every enhancement is tagged `xlink_safe: true | false`:

| Mode | Allowed Enhancements | Network Transport |
| :--- | :--- | :--- |
| **XLink-Safe Mode** *(Retail System Link)* | **4K / 8x internal resolution**, SMAA/FXAA, 16x AF, **true 16:9 / 21:9 widescreen**, adjustable **FOV**, **HD texture packs**, **120/144 Hz frame interpolation** (simulation locked to **60 Hz**), modern aiming curves, gyro (Android), remapping. | User-supplied `XboxLANKey` (`keys.ini`) + PC TAP/Npcap bridge or LAN **UDP-to-TAP bridge** (`RECOMP_SYSLINK=udp`, xemu-compatible) for Android & Xbox Dev Mode. |
| **Modern / Collection Mode** *(Solo, Split-Screen, Collection Relay)* | Everything above **plus** native >60 Hz simulation, lifted MapMaker limits, **cut & incomplete content restorations** ([Ultimate Restoration Plan](ULTIMATE_RESTORATION_PLAN.md)), and experimental Story Co-op. | Built-in `RECOMP_SYSLINK=host/join` UDP learning switch + UPnP (`src/net/net_upnp.c`). |

---

## 4. Phased Roadmap & Exit Criteria

- **Phase 0 (Current — Baseline & Audits):** Monorepo scaffolded, `XbSymbolDatabase` + `DirectXbox-Recomp` runtime compiled & unit-tested on PC, TSFP/UWP/Android audits complete.
- **Phase 1 (Unified PC Collection):** Both TS2 and TSFP lift & play start-to-finish on the same `DirectXbox-Recomp` commit; unified controller-first Hub; KBM/FOV/interpolation/HD-texture parity; XLink Kai verified against `xemu`/retail Xbox; initial Xbox disc cut-content manifest inventory completed.
- **Phase 2 (Android ARM64 APK):** Single APK running both `libts2.so` and `libtsfp.so` in `:ts_game`; Adreno 650/Turnip & Mali Vulkan validation; gyro + gamepad + touch HUD; UDP-to-TAP XLink Kai verified.
- **Phase 3 (Xbox Series X|S Dev Mode):** Spike 1 UWP MMIO+D3D11 `.msix` verified; full UWP host + 4-player split-screen; PC `.msix` packager + Device Portal deployer; 4K60/120 verified on console.
- **Phase 4 (Ultimate Polish & Restorations):** Cross-platform Collection Relay lobbies, portable MapMaker sharing, and full **Ultimate Edition cut & incomplete content restorations** (TS2 cut maps/characters/*One on One*/Gothic tileset + TSFP unused assets/online Story Co-op, all gated by `xlink_safe: false`).
