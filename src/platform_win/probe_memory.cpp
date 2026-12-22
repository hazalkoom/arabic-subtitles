// probe_memory.cpp - total RAM through GlobalMemoryStatusEx with the required dwLength.
// Official reference: https://learn.microsoft.com/windows/win32/api/sysinfoapi/nf-sysinfoapi-globalmemorystatusex
#include <windows.h>

#include "probe_internal.hpp"
#include "probe_math.hpp"

namespace subs {

Status probe_memory(DeviceInfo& out) {
    MEMORYSTATUSEX memory{};
    memory.dwLength = static_cast<DWORD>(sizeof(memory));  // GlobalMemoryStatusEx rejects an uninitialized length
    if (!GlobalMemoryStatusEx(&memory)) return win32_error("GlobalMemoryStatusEx");
    out.ram_mb = bytes_to_mib_saturated(memory.ullTotalPhys);
    if (out.ram_mb <= 0) return Status::error(ErrorCode::Internal, "GlobalMemoryStatusEx reported no usable RAM");
    return Status{};
}

}  // namespace subs
