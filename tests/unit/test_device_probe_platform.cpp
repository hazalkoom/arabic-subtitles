// On a non-Windows host the probe must refuse, not invent a machine.
#include <gtest/gtest.h>

#include "device_probe.hpp"

using namespace subs;

#if !defined(_WIN32)
TEST(DeviceProbeUnsupported, FailsAndLeavesDeviceInfoUntouched) {
    DeviceInfo before;
    before.os_build = 12345;
    before.ram_mb = 4321;
    DeviceInfo observed = before;
    const Status s = probe_device(L"/tmp", observed);
    EXPECT_FALSE(s.ok());
    EXPECT_EQ(s.code, ErrorCode::NotFound);
    EXPECT_EQ(observed.os_build, before.os_build);
    EXPECT_EQ(observed.ram_mb, before.ram_mb);
}
#endif
