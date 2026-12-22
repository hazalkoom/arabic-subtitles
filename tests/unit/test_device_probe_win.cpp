// Windows-only smoke test. It checks invariants, never exact hardware values.
#include <gtest/gtest.h>

#include <filesystem>
#include <string>

#include "device_probe.hpp"

using namespace subs;

namespace {

TEST(WindowsDeviceProbe, FillsEveryCoreFieldFromTheMachine) {
    DeviceInfo d;
    const Status s = probe_device(std::filesystem::current_path().wstring(), d);
    ASSERT_TRUE(s.ok()) << s.message;
    EXPECT_GT(d.os_build, 0);
    EXPECT_GE(d.physical_cores, 1);
    EXPECT_GT(d.ram_mb, 0);
    EXPECT_GT(d.disk_free_mb, 0);
    EXPECT_FALSE(d.vulkan_ok);
    EXPECT_GE(static_cast<int>(d.gpu), static_cast<int>(GpuKind::None));
    EXPECT_LE(static_cast<int>(d.gpu), static_cast<int>(GpuKind::Discrete));
    EXPECT_GE(static_cast<int>(d.isa), static_cast<int>(Isa::Sse42));
    EXPECT_LE(static_cast<int>(d.isa), static_cast<int>(Isa::Avx512));
}

TEST(WindowsDeviceProbe, RejectsAnEmptyDirectoryWithoutTouchingOutput) {
    DeviceInfo out;
    out.os_build = 42;
    const Status s = probe_device(L"", out);
    EXPECT_FALSE(s.ok());
    EXPECT_EQ(s.code, ErrorCode::BadInput);
    EXPECT_EQ(out.os_build, 42);
}

}  // namespace
