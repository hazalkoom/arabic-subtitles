// device_probe.cpp - runs the platform probes in order and publishes DeviceInfo only on success.
#include "device_probe.hpp"

#include <string>

#include "probe_boundary.hpp"

#if defined(_WIN32)
#include "probe_internal.hpp"
#endif

namespace subs {
namespace {

#if defined(_WIN32)
Status run_probes(const std::wstring& disk_directory, DeviceInfo& device) {
    Status status = probe_os_version(device);
    if (!status.ok()) return status;
    status = probe_processor(device);
    if (!status.ok()) return status;
    status = probe_memory(device);
    if (!status.ok()) return status;
    status = probe_disk_space(disk_directory, device);
    if (!status.ok()) return status;
    status = probe_gpu(device);
    if (!status.ok()) return status;
    return probe_power(device);
}
#endif

Status read_platform(const std::wstring& disk_directory, DeviceInfo& device, void* /*context*/) {
#if defined(_WIN32)
    return run_probes(disk_directory, device);
#else
    (void)disk_directory;
    (void)device;
    return Status::error(ErrorCode::NotFound, "device probe is Windows-only");
#endif
}

}  // namespace

Status probe_device(const std::wstring& disk_directory, DeviceInfo& out) {
    return probe_with_source(ProbeSource{&read_platform, nullptr}, disk_directory, out);
}

}  // namespace subs
