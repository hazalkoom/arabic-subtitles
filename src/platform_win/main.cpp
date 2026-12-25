// main.cpp - tiny M0 executable: probe one existing directory and print the planner's tier.
#include <windows.h>

#include <iostream>
#include <string>

#include "device_probe.hpp"
#include "planner.hpp"

namespace {

constexpr int kExpectedArgc = 2;  // program name plus one directory
constexpr int kExitProbeFailed = 1;
constexpr int kExitUsage = 2;

int usage() {
    std::wcerr << L"usage: subs_probe <existing-directory>\n";
    return kExitUsage;
}

bool is_existing_directory(const std::wstring& path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

void print_plan(const subs::DeviceInfo& device, const subs::Plan& plan) {
    std::cout << "tier: " << subs::to_string(plan.tier) << '\n';
    std::cout << "reason: " << plan.reason << '\n';
    std::cout << "device: os_build=" << device.os_build << " isa=" << static_cast<int>(device.isa)
              << " cores=" << device.physical_cores << " ram_mb=" << device.ram_mb
              << " disk_free_mb=" << device.disk_free_mb << " gpu=" << static_cast<int>(device.gpu)
              << " vram_mb=" << device.vram_mb << " vulkan_ok=" << (device.vulkan_ok ? "true" : "false")
              << " on_battery=" << (device.on_battery ? "true" : "false") << " x64=" << (device.x64 ? "true" : "false")
              << '\n';
    std::cout << "file: engine=" << subs::to_string(plan.file.engine)
              << " use_gpu=" << (plan.file.use_gpu ? "true" : "false") << '\n';
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    if (argc != kExpectedArgc) return usage();
    if (!is_existing_directory(argv[1])) {
        std::wcerr << L"error: not an existing directory: " << argv[1] << L'\n';
        return kExitUsage;
    }
    subs::DeviceInfo device;
    const subs::Status status = subs::probe_device(argv[1], device);
    if (!status.ok()) {
        std::cerr << "probe failed: " << status.message << '\n';
        return kExitProbeFailed;
    }
    print_plan(device, subs::choose_plan(device));
    return 0;
}
