// Planner tests: the hard floor, eleven device fixtures, and the calibration step-down.
#include <gtest/gtest.h>

#include <cctype>
#include <string>

#include "planner.hpp"

using namespace subs;

namespace {

DeviceInfo dev(Isa isa, int cores, int ram, GpuKind g = GpuKind::None, bool vk = false, int vram = 0) {
    DeviceInfo d;
    d.isa = isa;
    d.physical_cores = cores;
    d.ram_mb = ram;
    d.gpu = g;
    d.vulkan_ok = vk;
    d.vram_mb = vram;
    return d;
}

bool has_warning(const Plan& p, const std::string& needle) {
    for (const auto& w : p.warnings)
        if (w.find(needle) != std::string::npos) return true;
    return false;
}

struct MachineCase {
    const char* name;
    DeviceInfo device;
    Tier tier;
    Engine engine;
    Quant quant;
    bool gpu;
    int threads;
};

class RealMachines : public testing::TestWithParam<MachineCase> {};

TEST_P(RealMachines, LandsInTheExpectedTier) {
    const MachineCase& c = GetParam();
    const Plan p = choose_plan(c.device);
    EXPECT_EQ(p.tier, c.tier) << c.name;
    EXPECT_EQ(p.file.engine, c.engine) << c.name;
    EXPECT_EQ(p.file.quant, c.quant) << c.name;
    EXPECT_EQ(p.file.use_gpu, c.gpu) << c.name;
    EXPECT_EQ(p.threads, c.threads) << c.name;
}

const MachineCase kMachines[] = {
    {"Celeron N4020, 4 GB", dev(Isa::Sse42, 2, 3800, GpuKind::Integrated, true), Tier::T0_Legacy, Engine::MoonshineTiny,
     Quant::None, false, 2},
    {"Celeron N5100, 8 GB", dev(Isa::Sse42, 4, 7800, GpuKind::Integrated, true), Tier::T0_Legacy, Engine::MoonshineTiny,
     Quant::None, false, 3},
    {"Core i5-460M (2010)", dev(Isa::Sse42, 2, 7800), Tier::T0_Legacy, Engine::MoonshineTiny, Quant::None, false, 2},
    {"Core i3-8130U", dev(Isa::Avx2, 2, 7800, GpuKind::Integrated, true), Tier::T1_Basic, Engine::WhisperMediumDialect,
     Quant::Q5_0, false, 2},
    {"i5-8250U + UHD 620", dev(Isa::Avx2, 4, 7800, GpuKind::Integrated, true), Tier::T2_Standard,
     Engine::WhisperTurboDialect, Quant::Q5_0, true, 3},
    {"same, Vulkan failed", dev(Isa::Avx2, 4, 7800, GpuKind::Integrated, false), Tier::T1_Basic,
     Engine::WhisperMediumDialect, Quant::Q5_0, false, 3},
    {"Ryzen 5 5500U", dev(Isa::Avx2, 6, 7800, GpuKind::Integrated, true), Tier::T2_Standard,
     Engine::WhisperTurboDialect, Quant::Q5_0, true, 5},
    {"i5-1135G7 + Xe", dev(Isa::Avx512, 4, 15800, GpuKind::Integrated, true), Tier::T2_Standard,
     Engine::WhisperTurboDialect, Quant::Q5_0, true, 3},
    {"i7-12700K + RTX 3070 Ti", dev(Isa::Avx2, 12, 32000, GpuKind::Discrete, true, 8192), Tier::T3_Strong,
     Engine::WhisperLargeDialect, Quant::Q5_0, true, 11},
    {"4 cores + 2 GB dGPU", dev(Isa::Avx2, 4, 7800, GpuKind::Discrete, true, 2048), Tier::T3_Strong,
     Engine::WhisperTurboDialect, Quant::Q8_0, true, 3},
    {"8 cores, 16 GB, no GPU", dev(Isa::Avx2, 8, 15800), Tier::T3_Strong, Engine::WhisperMediumDialect, Quant::Q5_0,
     false, 7},
};

// Readable test names in CTest output: the machine name with non-alphanumerics replaced.
std::string case_name(const testing::TestParamInfo<MachineCase>& info) {
    std::string name = info.param.name;
    for (char& c : name)
        if (!std::isalnum(static_cast<unsigned char>(c))) c = '_';
    return name;
}

INSTANTIATE_TEST_SUITE_P(Planner, RealMachines, testing::ValuesIn(kMachines), case_name);

TEST(PlannerFloor, RejectsMachinesBelowTheHardFloor) {
    DeviceInfo old_os = dev(Isa::Avx2, 4, 8000);
    old_os.os_build = 17762;
    EXPECT_EQ(choose_plan(old_os).tier, Tier::Unsupported);
    DeviceInfo win32 = dev(Isa::Avx2, 4, 8000);
    win32.x64 = false;
    EXPECT_EQ(choose_plan(win32).tier, Tier::Unsupported);
    EXPECT_EQ(choose_plan(dev(Isa::Avx2, 4, 1900)).tier, Tier::Unsupported);
    DeviceInfo full_disk = dev(Isa::Avx2, 4, 8000);
    full_disk.disk_free_mb = 900;
    EXPECT_EQ(choose_plan(full_disk).tier, Tier::Unsupported);
}

TEST(PlannerFloor, AcceptsTheExactFloor) {
    DeviceInfo d = dev(Isa::Avx2, 4, 3600);
    d.os_build = kMinWin10Build;
    EXPECT_NE(choose_plan(d).tier, Tier::Unsupported);
}

TEST(PlannerFloor, ChecksRamAndDiskAtOneMibResolution) {
    DeviceInfo device = dev(Isa::Sse42, 2, 3500);
    device.os_build = 17763;
    device.disk_free_mb = 1500;
    EXPECT_EQ(choose_plan(device).tier, Tier::T0_Legacy);
    device.ram_mb = 3499;
    EXPECT_EQ(choose_plan(device).tier, Tier::Unsupported);
    device.ram_mb = 3500;
    device.disk_free_mb = 1499;
    EXPECT_EQ(choose_plan(device).tier, Tier::Unsupported);
}

TEST(PlannerPlans, LegacyGetsAnOvernightWhisperWithQ4) {
    const Plan p = choose_plan(dev(Isa::Sse42, 2, 3800));
    EXPECT_EQ(p.file.overnight_engine, Engine::WhisperSmallDialect);
    EXPECT_EQ(p.file.overnight_quant, Quant::Q4_0);
    EXPECT_TRUE(p.live.needs_calibration);
    EXPECT_FALSE(p.live.supported);
    EXPECT_TRUE(p.eco_priority);
    EXPECT_TRUE(has_warning(p, "AVX2"));
}

TEST(PlannerPlans, BatteryHalvesThreadsAndTurnsEcoOn) {
    DeviceInfo d = dev(Isa::Avx2, 8, 15800);
    d.on_battery = true;
    const Plan p = choose_plan(d);
    EXPECT_EQ(p.threads, 3);
    EXPECT_TRUE(p.eco_priority);
    EXPECT_TRUE(has_warning(p, "battery"));
}

TEST(PlannerPlans, WarnsWhenAGpuIsPresentButVulkanFailed) {
    const Plan p = choose_plan(dev(Isa::Avx2, 4, 7800, GpuKind::Integrated, false));
    EXPECT_TRUE(has_warning(p, "Vulkan"));
}

TEST(Calibration, SlowDefaultStepsDownOneModelAndKeepsTheOldOneOvernight) {
    const DeviceInfo d = dev(Isa::Avx2, 4, 7800, GpuKind::Integrated, true);
    Calibration c;
    c.file_speed_default = 0.15;
    const Plan p = apply_calibration(choose_plan(d), d, c);
    EXPECT_EQ(p.tier, Tier::T1_Basic);
    EXPECT_EQ(p.file.engine, Engine::WhisperMediumDialect);
    EXPECT_FALSE(p.file.use_gpu);
    EXPECT_EQ(p.file.overnight_engine, Engine::WhisperTurboDialect);
}

TEST(Calibration, KeepsTheDefaultAtTheFileSpeedFloor) {
    const DeviceInfo device = dev(Isa::Avx2, 4, 7800);
    const Plan initial = choose_plan(device);
    EXPECT_EQ(apply_calibration(initial, device, {0.25, -1}).file.engine, Engine::WhisperMediumDialect);
    EXPECT_EQ(apply_calibration(initial, device, {0.249, -1}).file.engine, Engine::WhisperSmallDialect);
}

TEST(Calibration, ResolvesLiveEligibilityAtExactlyDoubleSpeed) {
    const DeviceInfo device = dev(Isa::Sse42, 2, 3800);
    const Plan initial = choose_plan(device);
    const Plan measured = apply_calibration(initial, device, {-1, 2.0});
    EXPECT_TRUE(measured.live.supported);
    EXPECT_FALSE(measured.live.needs_calibration);
    const Plan slow = apply_calibration(initial, device, {-1, 1.999});
    EXPECT_FALSE(slow.live.supported);
    EXPECT_FALSE(slow.live.needs_calibration);
}

TEST(Calibration, FastEnoughChangesNothing) {
    const DeviceInfo d = dev(Isa::Avx2, 4, 7800, GpuKind::Integrated, true);
    Calibration c;
    c.file_speed_default = 2.5;
    const Plan before = choose_plan(d);
    const Plan after = apply_calibration(before, d, c);
    EXPECT_EQ(after.tier, before.tier);
    EXPECT_EQ(after.file.engine, before.file.engine);
}

TEST(Calibration, TheLiteEngineNeverStepsDownFurther) {
    const DeviceInfo d = dev(Isa::Sse42, 2, 3800);
    Calibration c;
    c.file_speed_default = 0.1;
    const Plan p = apply_calibration(choose_plan(d), d, c);
    EXPECT_EQ(p.file.engine, Engine::MoonshineTiny);
    EXPECT_EQ(p.tier, Tier::T0_Legacy);
}

TEST(Calibration, LiveNeedsTwoTimesRealTime) {
    const DeviceInfo d = dev(Isa::Sse42, 2, 3800);
    Calibration fast;
    fast.live_speed_moonshine = 2.5;
    EXPECT_TRUE(apply_calibration(choose_plan(d), d, fast).live.supported);
    Calibration slow;
    slow.live_speed_moonshine = 1.2;
    const Plan p = apply_calibration(choose_plan(d), d, slow);
    EXPECT_FALSE(p.live.supported);
    EXPECT_TRUE(has_warning(p, "Live"));
}

TEST(Calibration, UnsupportedStaysUnsupported) {
    const DeviceInfo d = dev(Isa::Avx2, 4, 1500);
    Calibration c;
    c.live_speed_moonshine = 9;
    const Plan p = apply_calibration(choose_plan(d), d, c);
    EXPECT_EQ(p.tier, Tier::Unsupported);
    EXPECT_FALSE(p.live.supported);
}

}  // namespace
