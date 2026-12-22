// probe_internal.hpp - declarations shared by the Windows probe translation units.
#pragma once
#include <string>

#include "planner.hpp"
#include "status.hpp"

namespace subs {

/// Reads the real Windows build number and native architecture.
/// @param out Receives `os_build` (Windows build number) and `x64` only on Ok.
/// @return Ok; Internal when RtlGetVersion is unavailable or reports a failure.
Status probe_os_version(DeviceInfo& out);

/// Reads physical cores and the CPU ISA.
/// @param out Receives `physical_cores` (count) and `isa` only on Ok.
/// @return Ok; Internal for a failed or implausible Windows API result.
Status probe_processor(DeviceInfo& out);

/// Reads total physical RAM.
/// @param out Receives `ram_mb` (whole MiB) only on Ok.
/// @return Ok; Internal for a failed API call or a reported zero.
Status probe_memory(DeviceInfo& out);

/// Reads free space on the volume that contains `directory`.
/// @param directory Existing wide directory path chosen by the caller; must not be empty.
/// @param out Receives `disk_free_mb` (whole MiB) only on Ok.
/// @return Ok; BadInput for an empty path or a non-directory; NotFound when the path is missing;
///         Internal for any other Windows API failure.
Status probe_disk_space(const std::wstring& directory, DeviceInfo& out);

/// Reads the hardware GPU through DXGI.
/// @param out Receives `gpu`, `vram_mb` (whole MiB) and `vulkan_ok = false` only on Ok.
/// @return Ok; Internal when DXGI fails or reports an implausible adapter count.
Status probe_gpu(DeviceInfo& out);

/// Reads the AC/battery state.
/// @param out Receives `on_battery` only on Ok.
/// @return Ok; Internal for a failed call or an undocumented AC state.
Status probe_power(DeviceInfo& out);

/// Converts the calling thread's last Win32 error into a Status. Call immediately after the failure.
/// @param call Name of the failed API, used in the message (never a path).
/// @return Internal with the captured Win32 error code in the message.
Status win32_error(const char* call);

/// Converts an HRESULT (a long, per the Windows SDK) into a Status.
/// @param call Name of the failed API, used in the message (never a path).
/// @param result HRESULT returned by that call.
/// @return Internal with the HRESULT value in the message.
Status hresult_error(const char* call, long result);

}  // namespace subs
