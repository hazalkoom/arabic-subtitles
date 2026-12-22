// probe_gpu.cpp - DXGI adapter discovery. Vulkan is deliberately not probed here.
// DXGI docs: EnumAdapters1 returns DXGI_ERROR_NOT_FOUND only after the last adapter.
// Official references:
// https://learn.microsoft.com/windows/win32/api/dxgi/nf-dxgi-idxgifactory1-enumadapters1
// https://learn.microsoft.com/windows/win32/api/dxgi/nf-dxgi-createdxgifactory1
#include <dxgi1_2.h>
#include <windows.h>
#include <wrl/client.h>

#include <cstdint>

#include "probe_internal.hpp"
#include "probe_math.hpp"

namespace subs {
namespace {

using Microsoft::WRL::ComPtr;

constexpr UINT kMaxAdapters = 64;  // sanity cap for a misbehaving driver

struct AdapterMemory {
    bool found = false;
    std::uint64_t dedicated = 0;
    std::uint64_t shared = 0;
};

Status remember_adapter(IDXGIAdapter1& adapter, AdapterMemory& best) {
    DXGI_ADAPTER_DESC1 description{};
    const HRESULT result = adapter.GetDesc1(&description);
    if (FAILED(result)) return hresult_error("IDXGIAdapter1::GetDesc1", result);
    const UINT skip_flags = DXGI_ADAPTER_FLAG_SOFTWARE | DXGI_ADAPTER_FLAG_REMOTE;
    if ((description.Flags & skip_flags) != 0) return Status{};
    if (best.found && description.DedicatedVideoMemory <= best.dedicated) return Status{};
    best.found = true;
    best.dedicated = static_cast<std::uint64_t>(description.DedicatedVideoMemory);
    best.shared = static_cast<std::uint64_t>(description.SharedSystemMemory);
    return Status{};
}

Status choose_adapter(IDXGIFactory1& factory, AdapterMemory& best) {
    for (UINT index = 0; index < kMaxAdapters; ++index) {
        ComPtr<IDXGIAdapter1> adapter;
        const HRESULT result = factory.EnumAdapters1(index, adapter.GetAddressOf());
        if (result == DXGI_ERROR_NOT_FOUND) return Status{};
        if (FAILED(result)) return hresult_error("IDXGIFactory1::EnumAdapters1", result);
        const Status status = remember_adapter(*adapter.Get(), best);
        if (!status.ok()) return status;
    }
    return Status::error(ErrorCode::Internal, "DXGI reported an implausible number of adapters");
}

}  // namespace

Status probe_gpu(DeviceInfo& out) {
    ComPtr<IDXGIFactory1> factory;
    const HRESULT result = CreateDXGIFactory1(IID_PPV_ARGS(factory.GetAddressOf()));
    if (FAILED(result)) return hresult_error("CreateDXGIFactory1", result);
    AdapterMemory best;
    const Status status = choose_adapter(*factory.Get(), best);
    if (!status.ok()) return status;
    if (!best.found) {
        out.gpu = GpuKind::None;
        out.vram_mb = 0;
        out.vulkan_ok = false;
        return Status{};
    }
    out.gpu = classify_gpu_kind(best.dedicated, best.shared);
    out.vram_mb = bytes_to_mib_saturated(best.dedicated);
    out.vulkan_ok = false;  // no Vulkan device creation or one-second smoke test yet
    return Status{};
}

}  // namespace subs
