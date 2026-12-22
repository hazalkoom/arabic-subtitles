// probe_boundary.cpp - the only place where probe exceptions and logging failures are contained.
#include "probe_boundary.hpp"

#include <cstdint>
#include <new>

#include "log.hpp"

namespace subs {
namespace {

constexpr const char* kComponent = "platform_win";

// Logging is best effort at the boundary: a throwing sink or a failed allocation must never replace
// the Status the probe already produced.
void log_outcome(const char* event, ErrorCode code) noexcept {
    try {
        log::info(kComponent, event, {{"error_code", static_cast<std::int64_t>(code)}});
    } catch (...) {
        // The probe result is more important than one log record.
        return;
    }
}

Status finish_failure(const Status& status) {
    log_outcome("device_probe_failed", status.code);
    return status;
}

Status validate_directory(const std::wstring& directory) {
    if (directory.empty()) return Status::error(ErrorCode::BadInput, "disk directory is required");
    if (directory.find(L'\0') != std::wstring::npos)
        return Status::error(ErrorCode::BadInput, "disk directory contains an embedded NUL");
    return Status{};
}

Status run_source(const ProbeSource& source, const std::wstring& directory, DeviceInfo& out) {
    if (source.read == nullptr) return Status::error(ErrorCode::Internal, "probe reader is missing");
    DeviceInfo probed;  // every probe overwrites its fields before this is published
    Status status = source.read(directory, probed, source.context);
    if (!status.ok()) return status;
    out = probed;
    return Status{};
}

}  // namespace

Status probe_with_source(const ProbeSource& source, const std::wstring& disk_directory, DeviceInfo& out) {
    try {
        Status status = validate_directory(disk_directory);
        if (!status.ok()) return finish_failure(status);
        status = run_source(source, disk_directory, out);
        if (!status.ok()) return finish_failure(status);
        log_outcome("device_probe_completed", ErrorCode::Ok);
        return Status{};
    } catch (const std::bad_alloc&) {
        log_outcome("device_probe_failed", ErrorCode::OutOfMemory);
        return Status{ErrorCode::OutOfMemory, {}};
    } catch (...) {
        log_outcome("device_probe_failed", ErrorCode::Internal);
        return Status{ErrorCode::Internal, {}};
    }
}

}  // namespace subs
