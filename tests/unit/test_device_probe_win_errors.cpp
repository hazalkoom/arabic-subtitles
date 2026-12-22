// Windows-only error paths: embedded NUL, a missing directory and a file instead of a directory.
#include <gtest/gtest.h>

#include <filesystem>
#include <string>

#include "device_probe.hpp"

using namespace subs;

namespace {

constexpr int kSentinelOsBuild = 777;

DeviceInfo sentinel() {
    DeviceInfo device;
    device.os_build = kSentinelOsBuild;
    return device;
}

}  // namespace

TEST(WindowsProbeErrors, RejectsAnEmbeddedNulWithoutTouchingOutput) {
    std::wstring path(L"C:\\");
    path.push_back(L'\0');
    path += L"hidden";
    DeviceInfo out = sentinel();
    const Status status = probe_device(path, out);
    EXPECT_EQ(status.code, ErrorCode::BadInput);
    EXPECT_EQ(out.os_build, kSentinelOsBuild);
}

TEST(WindowsProbeErrors, ReportsANonexistentDirectoryAsNotFound) {
    // A child of this source file cannot be a directory; no shared temp path is modified.
    const auto missing = std::filesystem::path(__FILE__) / L"missing_directory";
    DeviceInfo out = sentinel();
    const Status status = probe_device(missing.wstring(), out);
    EXPECT_EQ(status.code, ErrorCode::NotFound);
    EXPECT_EQ(out.os_build, kSentinelOsBuild);
}

TEST(WindowsProbeErrors, ReportsAFileAsBadInput) {
    const std::filesystem::path file(__FILE__);
    ASSERT_TRUE(std::filesystem::is_regular_file(file));
    DeviceInfo out = sentinel();
    const Status status = probe_device(file.wstring(), out);
    EXPECT_EQ(status.code, ErrorCode::BadInput);
    EXPECT_EQ(out.os_build, kSentinelOsBuild);
}
