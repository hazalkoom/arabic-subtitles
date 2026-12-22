// probe_os.cpp - reads the real Windows build through RtlGetVersion, not the compatibility shim.
// Official reference: https://learn.microsoft.com/windows-hardware/drivers/ddi/wdm/nf-wdm-rtlgetversion
// User-mode code resolves the same routine from ntdll.dll; success is STATUS_SUCCESS (0).
#include <windows.h>  // windows.h exposes OSVERSIONINFOW through winnt.h

#include <cstring>
#include <string>

#include "probe_internal.hpp"
#include "probe_math.hpp"

namespace subs {
namespace {

// Why: GetVersionEx can lie unless the executable carries a supported-OS manifest, while the build
// number drives the planner's Windows 10 floor. RtlGetVersion is the documented source of the real
// build, but user mode has no static import library for it.
// How: resolve the routine from the already loaded ntdll.dll with GetProcAddress and call it with
// OSVERSIONINFOW from windows.h. The winternl.h PRTL_OSVERSIONINFOW typedef is not exposed reliably
// by every SDK; OSVERSIONINFOW has the same documented layout, so no winternl.h is needed.
// Example: a manifest-less Windows 10 22H2 process sees GetVersionEx report 6.2, while RtlGetVersion
// fills dwBuildNumber = 19045 and the planner accepts the machine.
using RtlGetVersionFn = LONG(WINAPI*)(OSVERSIONINFOW*);
constexpr LONG kStatusSuccess = 0;  // NTSTATUS STATUS_SUCCESS

RtlGetVersionFn rtl_get_version() {
    const HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if (ntdll == nullptr) return nullptr;
    const FARPROC address = GetProcAddress(ntdll, "RtlGetVersion");
    RtlGetVersionFn function = nullptr;
    static_assert(sizeof(function) == sizeof(address), "FARPROC and the function pointer must match");
    std::memcpy(&function, &address, sizeof(function));  // avoids MSVC C4191 on a raw cast
    return function;
}

// GetNativeSystemInfo reports the OS architecture even from a 32-bit process.
bool native_x64() {
    SYSTEM_INFO info{};
    GetNativeSystemInfo(&info);
    return info.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64;
}

}  // namespace

Status probe_os_version(DeviceInfo& out) {
    const RtlGetVersionFn get_version = rtl_get_version();
    if (get_version == nullptr) return Status::error(ErrorCode::Internal, "RtlGetVersion is unavailable");
    OSVERSIONINFOW version{};
    version.dwOSVersionInfoSize = static_cast<ULONG>(sizeof(version));
    const LONG status = get_version(&version);
    if (status != kStatusSuccess)
        return Status::error(ErrorCode::Internal, "RtlGetVersion failed (NTSTATUS " + std::to_string(status) + ")");
    out.os_build = u32_to_int_saturated(version.dwBuildNumber);
    out.x64 = native_x64();
    return Status{};
}

}  // namespace subs
