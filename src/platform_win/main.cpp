// main.cpp - tiny M0 executable: probe one existing directory and print the planner's tier.
#include <windows.h>

#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <system_error>

#include "calibration_record.hpp"
#include "device_probe.hpp"
#include "planner.hpp"

namespace {

constexpr int kExpectedArgc = 2;    // program name plus one directory
constexpr int kCalibratedArgc = 4;  // add --calibration and a JSON path
constexpr int kExitProbeFailed = 1;
constexpr int kExitUsage = 2;

int usage() {
    std::wcerr << L"usage: subs_probe <existing-directory> [--calibration record.json]\n";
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

subs::Status read_record(const std::filesystem::path& path, subs::CalibrationRecord& out) {
    std::error_code error;
    if (!std::filesystem::is_regular_file(path, error)) return {subs::ErrorCode::BadInput, {}};
    std::ifstream input(path, std::ios::binary);
    // Read one byte past the bound to distinguish a full record from a truncated prefix.
    std::string text(subs::kMaxCalibrationBytes + 1, '\0');
    input.read(text.data(), static_cast<std::streamsize>(text.size()));
    if (input.bad() || !input.eof()) return {subs::ErrorCode::BadInput, {}};
    text.resize(static_cast<std::size_t>(input.gcount()));
    return subs::parse_calibration_record(text, out);
}

void print_choice(const char* label, const subs::Plan& plan) {
    std::cout << label << ": tier=" << subs::to_string(plan.tier) << " file=" << subs::to_string(plan.file.engine);
    std::cout << " quant=" << subs::to_string(plan.file.quant) << " use_gpu=" << std::boolalpha << plan.file.use_gpu;
    std::cout << " overnight=" << subs::to_string(plan.file.overnight_engine);
    std::cout << " live_supported=" << plan.live.supported << " needs_calibration=" << plan.live.needs_calibration;
    std::cout << " reason=" << plan.reason << '\n';
}

int report(const subs::DeviceInfo& device, const wchar_t* path) {
    const auto initial = subs::choose_plan(device);
    if (path == nullptr) {
        print_plan(device, initial);
        return 0;
    }
    subs::CalibrationRecord record;
    const auto status = read_record(path, record);
    if (!status.ok()) {
        std::cerr << "error: cannot read a valid calibration record\n";
        return status.code == subs::ErrorCode::BadInput ? kExitUsage : kExitProbeFailed;
    }
    const auto adjusted = subs::apply_calibration(initial, device, record.speeds);
    std::cout << "calibration: mode=" << (record.simulated ? "simulated" : "real") << " acceptance_evidence=false\n";
    print_choice("initial", initial);
    print_choice("adjusted", adjusted);
    return 0;
}

int run(int argc, wchar_t** argv) {
    const bool calibrated = argc == kCalibratedArgc && std::wstring_view(argv[2]) == L"--calibration";
    if (argc != kExpectedArgc && !calibrated) return usage();
    if (!is_existing_directory(argv[1])) {
        std::wcerr << L"error: not an existing directory\n";
        return kExitUsage;
    }
    subs::DeviceInfo device;
    const subs::Status status = subs::probe_device(argv[1], device);
    if (!status.ok()) {
        std::cerr << "probe failed: " << status.message << '\n';
        return kExitProbeFailed;
    }
    return report(device, calibrated ? argv[3] : nullptr);
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    try {
        return run(argc, argv);
    } catch (const std::exception&) {
        std::cerr << "error: diagnostic failed\n";
        return kExitProbeFailed;
    }
}
