#include <windows.h>
#include <d3d11_2.h>
#include <dxgi1_3.h>
#include <winrt/Windows.ApplicationModel.Core.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.Foundation.h>

#include <cstdint>

using namespace winrt;
using namespace Windows::ApplicationModel::Core;
using namespace Windows::UI::Core;

namespace {

volatile uint8_t *g_mmio_page = nullptr;
volatile uint32_t g_mmio_backing = 0x12345678u;
volatile uint32_t g_seh_hits = 0;

LONG SpikeSehFilter(PEXCEPTION_POINTERS ep)
{
    if (ep->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    uintptr_t addr = ep->ExceptionRecord->ExceptionInformation[1];
    uintptr_t base = reinterpret_cast<uintptr_t>(g_mmio_page);
    if (addr < base || addr >= base + 4096) {
        return EXCEPTION_CONTINUE_SEARCH;
    }

    const uint8_t *rip = reinterpret_cast<const uint8_t *>(ep->ContextRecord->Rip);
    size_t idx = 0;
    if ((rip[idx] & 0xF0) == 0x40) idx++; /* REX */
    uint8_t op = rip[idx++];
    uint8_t modrm = rip[idx++];
    uint8_t mod = (modrm >> 6) & 3;
    uint8_t reg = (modrm >> 3) & 7;
    uint8_t rm = modrm & 7;
    if (rm == 4 && mod != 3) idx++; /* SIB */
    if (mod == 1) idx += 1;
    else if (mod == 2) idx += 4;
    else if (mod == 0 && rm == 5) idx += 4;

    if (op == 0x8B) {
        if (reg == 0) ep->ContextRecord->Rax = g_mmio_backing;
        else if (reg == 1) ep->ContextRecord->Rcx = g_mmio_backing;
        else if (reg == 2) ep->ContextRecord->Rdx = g_mmio_backing;
        g_seh_hits++;
        ep->ContextRecord->Rip += idx;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (op == 0x89) {
        uint32_t val = 0;
        if (reg == 0) val = static_cast<uint32_t>(ep->ContextRecord->Rax);
        else if (reg == 1) val = static_cast<uint32_t>(ep->ContextRecord->Rcx);
        else if (reg == 2) val = static_cast<uint32_t>(ep->ContextRecord->Rdx);
        g_mmio_backing = val;
        g_seh_hits++;
        ep->ContextRecord->Rip += idx;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

bool RunMmioProbe()
{
    /* VirtualAllocFromApp is the UWP-partition equivalent of VirtualAlloc. */
    void *page = VirtualAllocFromApp(nullptr, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_NOACCESS);
    if (!page) return false;
    g_mmio_page = static_cast<volatile uint8_t *>(page);

    uint32_t initial = 0;
    uint32_t after = 0;
    __try {
        volatile uint32_t *reg = reinterpret_cast<volatile uint32_t *>(g_mmio_page);
        initial = *reg;
        *reg = 0xCAFEBABEu;
        after = *reg;
    } __except (SpikeSehFilter(GetExceptionInformation())) {
        return false;
    }

    VirtualFree(page, 0, MEM_RELEASE);
    return (initial == 0x12345678u && after == 0xCAFEBABEu && g_seh_hits >= 3);
}

struct SpikeView : implements<SpikeView, IFrameworkView> {
    CoreWindow m_window{nullptr};
    bool m_closed = false;
    bool m_probe_ok = false;

    com_ptr<ID3D11Device> m_device;
    com_ptr<ID3D11DeviceContext> m_ctx;
    com_ptr<IDXGISwapChain1> m_swap;
    com_ptr<ID3D11RenderTargetView> m_rtv;

    void Initialize(CoreApplicationView const &) {}

    void SetWindow(CoreWindow const &window)
    {
        m_window = window;
        m_window.Closed([this](auto &&, auto &&) { m_closed = true; });
        m_probe_ok = RunMmioProbe();
        InitD3D11();
    }

    void Load(hstring const &) {}

    void Run()
    {
        m_window.Activate();
        CoreDispatcher dispatcher = m_window.Dispatcher();
        while (!m_closed) {
            dispatcher.ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
            if (m_rtv && m_ctx && m_swap) {
                /* Green = PASS (D3D11 CoreWindow + SEH MMIO), Red = FAIL */
                const float clear[4] = {
                    m_probe_ok ? 0.05f : 0.85f,
                    m_probe_ok ? 0.80f : 0.05f,
                    0.10f,
                    1.0f
                };
                ID3D11RenderTargetView *rtv = m_rtv.get();
                m_ctx->OMSetRenderTargets(1, &rtv, nullptr);
                m_ctx->ClearRenderTargetView(rtv, clear);
                m_swap->Present(1, 0);
            } else {
                Sleep(16);
            }
        }
    }

    void Uninitialize() {}

    void InitD3D11()
    {
        D3D_FEATURE_LEVEL fl = D3D_FEATURE_LEVEL_11_0;
        UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
        if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
                                     &fl, 1, D3D11_SDK_VERSION, m_device.put(), nullptr, m_ctx.put()))) {
            return;
        }
        com_ptr<IDXGIDevice3> dxgiDev = m_device.as<IDXGIDevice3>();
        com_ptr<IDXGIAdapter> adapter;
        com_ptr<IDXGIFactory2> factory;
        if (FAILED(dxgiDev->GetAdapter(adapter.put()))) return;
        if (FAILED(adapter->GetParent(IID_PPV_ARGS(factory.put())))) return;

        DXGI_SWAP_CHAIN_DESC1 scd{};
        scd.Width = 1920;
        scd.Height = 1080;
        scd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        scd.SampleDesc.Count = 1;
        scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        scd.BufferCount = 2;
        scd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

        IUnknown *winUnk = reinterpret_cast<IUnknown *>(get_abi(m_window));
        if (FAILED(factory->CreateSwapChainForCoreWindow(m_device.get(), winUnk, &scd, nullptr, m_swap.put()))) {
            return;
        }
        com_ptr<ID3D11Texture2D> bb;
        if (SUCCEEDED(m_swap->GetBuffer(0, IID_PPV_ARGS(bb.put())))) {
            m_device->CreateRenderTargetView(bb.get(), nullptr, m_rtv.put());
        }
    }
};

struct SpikeViewSource : implements<SpikeViewSource, IFrameworkViewSource> {
    IFrameworkView CreateView() { return make<SpikeView>(); }
};

} // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    init_apartment();
    CoreApplication::Run(make<SpikeViewSource>());
    return 0;
}
