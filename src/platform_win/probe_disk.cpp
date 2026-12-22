// probe_disk.cpp - free space for one explicit, existing directory chosen by the caller.
// Official reference: https://learn.microsoft.com/windows/win32/api/fileapi/nf-fileapi-getdiskfreespaceexw
#include <windows.h>

#include <string>

#include "probe_internal.hpp"
#include "probe_math.hpp"

namespace subs {

Status probe_disk_space(const std::wstring& directory, DeviceInfo& out) {
    if (directory.empty()) return Status::error(ErrorCode::BadInput, "disk directory is required");
    const DWORD attributes = GetFileAttributesW(directory.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        const DWORD error = GetLastError();
        if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND)
            return Status::error(ErrorCode::NotFound, "disk directory does not exist");
        return Status::error(ErrorCode::Internal,
                             "GetFileAttributesW failed (Win32 error " + std::to_string(error) + ")");
    }
    if ((attributes & FILE_ATTRIBUTE_DIRECTORY) == 0)
        return Status::error(ErrorCode::BadInput, "disk path is not a directory");
    ULARGE_INTEGER free_bytes{};
    if (!GetDiskFreeSpaceExW(directory.c_str(), &free_bytes, nullptr, nullptr))
        return win32_error("GetDiskFreeSpaceExW");
    out.disk_free_mb = bytes_to_mib_saturated(free_bytes.QuadPart);
    return Status{};
}

}  // namespace subs
