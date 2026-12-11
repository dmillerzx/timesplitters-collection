# Spike 1: Xbox Series X|S Dev Mode (UWP x64) Surface Audit

**Goal:** Enumerate every desktop-only Win32 dependency in [`external/DirectXbox-Recomp`](../external/DirectXbox-Recomp) and define the exact UWP Game Mode replacement path plus the **Spike 1 Go/No-Go test `.msix`**.

---

## 1. Desktop Win32 → UWP Game Mode API Audit

| Subsystem | Source File(s) | Desktop-Only API(s) Found | Xbox Dev Mode UWP Replacement |
| :--- | :--- | :--- | :--- |
| **D3D11 Swapchain** | [`src/d3d/rhi_d3d11.c`](../external/DirectXbox-Recomp/src/d3d/rhi_d3d11.c) | `D3D11CreateDeviceAndSwapChain` with `DXGI_SWAP_CHAIN_DESC.OutputWindow = (HWND)dd->window` | `D3D11CreateDevice` + `IDXGIFactory2::CreateSwapChainForCoreWindow` targeting UWP `CoreWindow` (`DXGI_SWAP_EFFECT_FLIP_DISCARD`, FL 11.0). |
| **HLSL Shader Compile** | [`src/d3d/rhi_d3d11.c`](../external/DirectXbox-Recomp/src/d3d/rhi_d3d11.c) | `D3DCompile(...)` at runtime | `D3DCompile` is available in UWP (`d3dcompiler_47.dll` packaged or precompiled DXBC shader cache via `rhi_shader_cache.c`). |
| **MMIO / Watchpoint Faults** | [`src/platform/fault_win32.c`](../external/DirectXbox-Recomp/src/platform/fault_win32.c) | `AddVectoredExceptionHandler(1, veh_handler)`, `VirtualAlloc`/`VirtualProtect` (`PAGE_NOACCESS`), `SetErrorMode` | **Verified during Spike 1 build:** `AddVectoredExceptionHandler` and `VirtualAlloc` are desktop-partition only (`WINAPI_FAMILY_APP` rejects them at compile time). Spike 1 tests **`VirtualAllocFromApp(..., PAGE_NOACCESS)` + SEH (`__try`/`__except`)** in UWP Game Mode. **Fallback:** emit inline `xbox_mmio_read32`/`write32` checks in the lifter for NV2A/APU/NIC ranges. |
| **Crash Symbol Lookup** | [`src/platform/fault_win32.c`](../external/DirectXbox-Recomp/src/platform/fault_win32.c), [`host_main_win32.c`](../external/DirectXbox-Recomp/src/platform/host_main_win32.c) | `SymInitialize`, `SymFromAddr` (`dbghelp.dll`), `MessageBoxA`, `AttachConsole` | `#if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP)` stub out `dbghelp` and `MessageBoxA`; log to `ApplicationData::LocalFolder` + `OutputDebugStringA`. |
| **Process & Relaunch** | [`src/platform/host_main_win32.c`](../external/DirectXbox-Recomp/src/platform/host_main_win32.c) | `CreateProcessA`, `GetModuleFileNameA` | UWP forbids `CreateProcess` for switching binaries. Package `ts2.dll` + `tsfp.dll` inside `.msix`, load via **`LoadPackagedLibrary`**, and switch Hub ↔ TS2 ↔ TSFP via **`CoreApplication::RequestRestartAsync(args)`**. |
| **Kernel File I/O** | [`src/kernel/kernel_bridge.c`](../external/DirectXbox-Recomp/src/kernel/kernel_bridge.c) | Desktop paths / `CreateFileA` | Route through `CreateFile2` / WinRT `StorageFolder` (`LocalFolder` for saves/configs, `Package::InstalledLocation` or user-picked USB SSD for PAK/XMV assets). |
| **Input (4-Player)** | [`src/input/CMakeLists.txt`](../external/DirectXbox-Recomp/src/input/CMakeLists.txt) | `xinput` / Desktop SDL3 | Use SDL3's UWP/WinRT backend or a thin C++/WinRT `Windows.Gaming.Input.Gamepad` adapter (supports 4+ local controllers for split-screen). |
| **Networking (XLink Kai)** | [`src/net/CMakeLists.txt`](../external/DirectXbox-Recomp/src/net/CMakeLists.txt), [`src/kernel/xbox_net_udp.c`](../external/DirectXbox-Recomp/src/kernel/xbox_net_udp.c) | `ws2_32`, `winhttp`, `miniupnpc` | `ws2_32` UDP sockets work in UWP with `internetClientServer` + `privateNetworkClientServer` capabilities. Route `RECOMP_SYSLINK=udp` to PC-side UDP-to-TAP XLink Kai bridge. |

---

## 2. Legal BYOD Packaging Model for Xbox Dev Mode

UWP on Xbox **cannot** run a compiler (`zig`/`cl.exe`) on-console or load unsigned DLLs from `LocalState`.
Therefore, Xbox Dev Mode uses a **PC-side `.msix` Builder**:
1. User provides their legally owned TS2 + TSFP Xbox ISOs on Windows.
2. Builder lifts & compiles `ts2.dll` and `tsfp.dll` (UWP x64 `/ZW` or C++/WinRT) alongside the Collection Hub `.exe`.
3. `makeappx.exe` + `signtool.exe` (both verified present in Windows SDK `10.0.26100.0`) pack and self-sign the local `.msix`.
4. Optional one-click upload to Xbox Dev Mode via the Xbox Device Portal REST API (`https://<xbox-ip>:11443`).
5. Large game assets (`.pak`, `.xmv`) can either be packed inside the `.msix` or read from an external USB SSD.

---

## 3. Spike 1 Go/No-Go Test App Design (Next Xbox Milestone)

Before porting the full runtime, build a ~200-line UWP x64 C++/WinRT `.msix` probe (`platforms/xbox-uwp/spike_mmio_d3d11/`) that:
1. Opens a `CoreWindow` and creates a D3D11 FL 11.0 device + `CreateSwapChainForCoreWindow` (clearing to green on pass, red on fail).
2. Allocates a 64 KB `VirtualAlloc(..., MEM_RESERVE | MEM_COMMIT, PAGE_NOACCESS)` buffer, registers `AddVectoredExceptionHandler`, performs a volatile 32-bit read/write to it, decodes/emulates the access in the VEH, advances `ContextRecord->Rip`, and returns `EXCEPTION_CONTINUE_EXECUTION`.
3. **Pass Criteria:** Screen clears green on Xbox Series X|S Dev Mode, confirming VEH MMIO trapping works natively in UWP Game Mode (if blocked, we activate the lifter-inline MMIO fallback).
