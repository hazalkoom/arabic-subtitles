// probe_error.cpp - turns platform error codes into the project's Status type.
#include <windows.h>

#include <string>

#include "probe_internal.hpp"

namespace subs {

Status win32_error(const char* call) {
    const DWORD code = GetLastError();
    return Status::error(ErrorCode::Internal, std::string(call) + " failed (Win32 error " + std::to_string(code) + ")");
}

Status hresult_error(const char* call, long result) {
    return Status::error(ErrorCode::Internal, std::string(call) + " failed (HRESULT " + std::to_string(result) + ")");
}

}  // namespace subs
