// device_probe.hpp - fills the core DeviceInfo on Windows. Platform APIs stay in this module.
#pragma once
#include <string>

#include "planner.hpp"
#include "status.hpp"

namespace subs {

/// Probes this machine and fills every field of `out` from a real API result.
/// On Windows the probe reads the OS build through RtlGetVersion, the CPU features through
/// CPUID/XGETBV, the physical core count through GetLogicalProcessorInformationEx, RAM through
/// GlobalMemoryStatusEx, free space through GetDiskFreeSpaceExW, the GPU through DXGI and the
/// power state through GetSystemPowerStatus.
/// `vulkan_ok` is always false: no Vulkan device-creation smoke test exists yet. GPU classification
/// is a heuristic because DXGI does not report integrated versus discrete.
/// Exceptions and logging failures are contained at this module boundary.
/// @param disk_directory Existing directory whose volume supplies `disk_free_mb` (wide path, not
///        empty, no embedded NUL).
/// @param out Receives the result only when Ok is returned; otherwise it is left unchanged.
/// @return Ok; BadInput for an empty path, an embedded NUL or a path that is not a directory;
///         NotFound when the path does not exist or on a non-Windows host; OutOfMemory when an
///         allocation fails; Internal when a required Windows API fails, returns a value that
///         cannot be trusted, or an unexpected exception occurs.
Status probe_device(const std::wstring& disk_directory, DeviceInfo& out);

}  // namespace subs
