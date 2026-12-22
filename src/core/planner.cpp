// planner.cpp - turns a probed device into a tier and an engine plan.
// Pure logic: no OS calls, no I/O. Every rule here is covered by tests/unit/test_planner.cpp.
#include "planner.hpp"

#include <algorithm>

namespace subs {
namespace {

constexpr int kT3Cores = 8;
constexpr int kT2CoresCpuOnly = 6;
constexpr int kT2CoresWithIgpu = 4;
constexpr int kT1Cores = 2;
constexpr int kDgpuMinVramMb = 2000;
constexpr int kLargeModelVramMb = 4000;
constexpr int kThreadsKeepFreeFromCores = 4;   // from 4 cores up, leave one core for the UI
constexpr double kMinDefaultFileSpeed = 0.25;  // x real time; slower than this is never a default
constexpr double kMinLiveSpeed = 2.0;          // x real time; live must outrun the incoming audio

bool has_avx2(const DeviceInfo& d) {
    return d.isa >= Isa::Avx2;
}
bool has_vulkan_gpu(const DeviceInfo& d) {
    return d.vulkan_ok && d.gpu != GpuKind::None;
}

bool has_usable_dgpu(const DeviceInfo& d) {
    return d.gpu == GpuKind::Discrete && d.vulkan_ok && d.vram_mb >= kDgpuMinVramMb;
}

bool has_usable_igpu(const DeviceInfo& d) {
    return d.gpu == GpuKind::Integrated && d.vulkan_ok;
}

// q4_0 on CPUs without AVX2 (one report measured q5_0 3x to 5.5x slower there), q5_0 otherwise.
Quant cpu_quant(const DeviceInfo& d) {
    return has_avx2(d) ? Quant::Q5_0 : Quant::Q4_0;
}

const char* floor_violation(const DeviceInfo& d) {
    if (!d.x64) return "32-bit Windows is not supported";
    if (d.os_build < kMinWin10Build) return "Windows 10 version 1809 or newer is required";
    if (d.ram_mb < kRam4GbClass) return "At least 4 GB of RAM is required";
    if (d.disk_free_mb < kMinDiskMb) return "At least 1.5 GB of free disk space is required";
    return nullptr;
}

bool is_strong(const DeviceInfo& d) {
    if (has_usable_dgpu(d) && d.ram_mb >= kRam8GbClass) return true;
    return has_avx2(d) && d.physical_cores >= kT3Cores && d.ram_mb >= kRam16GbClass;
}

bool is_standard(const DeviceInfo& d) {
    if (!has_avx2(d) || d.ram_mb < kRam8GbClass) return false;
    if (d.physical_cores >= kT2CoresCpuOnly) return true;
    return has_usable_igpu(d) && d.physical_cores >= kT2CoresWithIgpu;
}

Tier classify(const DeviceInfo& d) {
    if (is_strong(d)) return Tier::T3_Strong;
    if (is_standard(d)) return Tier::T2_Standard;
    if (has_avx2(d) && d.physical_cores >= kT1Cores) return Tier::T1_Basic;
    return Tier::T0_Legacy;
}

FilePlan plan_legacy(const DeviceInfo& d) {
    FilePlan f;
    f.engine = Engine::MoonshineTiny;  // fast enough to be usable; draft quality
    f.overnight_engine = Engine::WhisperSmallDialect;
    f.overnight_quant = cpu_quant(d);
    return f;
}

FilePlan plan_basic(const DeviceInfo& d) {
    FilePlan f;
    f.engine = Engine::WhisperMediumDialect;  // on CPU, medium beats turbo on speed for ~1 WER point
    f.quant = cpu_quant(d);
    f.quick_engine = Engine::MoonshineTiny;
    return f;
}

FilePlan plan_standard(const DeviceInfo& d) {
    FilePlan f = plan_basic(d);
    if (!has_vulkan_gpu(d)) return f;
    f.engine = Engine::WhisperTurboDialect;
    f.quant = Quant::Q5_0;
    f.use_gpu = true;
    return f;
}

FilePlan plan_strong(const DeviceInfo& d) {
    if (!(has_vulkan_gpu(d) && d.gpu == GpuKind::Discrete)) return plan_basic(d);
    FilePlan f = plan_basic(d);
    const bool large_fits = d.vram_mb >= kLargeModelVramMb;
    f.engine = large_fits ? Engine::WhisperLargeDialect : Engine::WhisperTurboDialect;
    f.quant = large_fits ? Quant::Q5_0 : Quant::Q8_0;
    f.use_gpu = true;
    return f;
}

FilePlan plan_file(Tier tier, const DeviceInfo& d) {
    switch (tier) {
        case Tier::T0_Legacy:
            return plan_legacy(d);
        case Tier::T1_Basic:
            return plan_basic(d);
        case Tier::T2_Standard:
            return plan_standard(d);
        case Tier::T3_Strong:
            return plan_strong(d);
        case Tier::Unsupported:
            break;
    }
    return FilePlan{};
}

LivePlan plan_live(Tier tier, const DeviceInfo& d) {
    LivePlan l;
    l.engine = Engine::MoonshineTiny;
    l.supported = tier != Tier::T0_Legacy;
    l.needs_calibration = tier == Tier::T0_Legacy;
    l.gpu_alternative = tier >= Tier::T2_Standard && has_vulkan_gpu(d);
    return l;
}

// Physical cores minus one from 4 cores up; all of them on 2 or 3 cores (halving a dual-core costs more).
int thread_count(const DeviceInfo& d) {
    const int cores = d.physical_cores;
    return cores >= kThreadsKeepFreeFromCores ? cores - 1 : std::max(1, cores);
}

void apply_power_policy(Plan& p, const DeviceInfo& d) {
    p.threads = thread_count(d);
    p.eco_priority = p.tier == Tier::T0_Legacy || d.on_battery;
    if (!d.on_battery) return;
    p.threads = std::max(1, p.threads / 2);
    p.warnings.push_back("On battery: quiet mode is on");
}

void add_hardware_warnings(Plan& p, const DeviceInfo& d) {
    if (d.ram_mb < kRam8GbClass) p.warnings.push_back("Under 8 GB of RAM: close the browser before long jobs");
    if (!has_avx2(d))
        p.warnings.push_back(
            "This CPU lacks AVX2: Whisper runs several times slower, so the Lite engine is the default");
    if (d.gpu != GpuKind::None && !d.vulkan_ok)
        p.warnings.push_back("A GPU was found but Vulkan did not start: running on the CPU");
}

const char* tier_reason(Tier t) {
    switch (t) {
        case Tier::T0_Legacy:
            return "No AVX2 or fewer than 2 cores: Lite engine by default, Whisper small only as an overnight job";
        case Tier::T1_Basic:
            return "AVX2 CPU, no strong GPU: dialect medium on CPU, Lite engine for quick drafts";
        case Tier::T2_Standard:
            return "6+ cores or an integrated Vulkan GPU with 8 GB: turbo on GPU when it works, else medium on CPU";
        case Tier::T3_Strong:
            return "Discrete GPU or 8+ fast cores with 16 GB: the biggest dialect model that fits";
        case Tier::Unsupported:
            break;
    }
    return "";
}

Engine step_down(Engine e) {
    switch (e) {
        case Engine::WhisperLargeDialect:
            return Engine::WhisperTurboDialect;
        case Engine::WhisperTurboDialect:
            return Engine::WhisperMediumDialect;
        case Engine::WhisperMediumDialect:
            return Engine::WhisperSmallDialect;
        case Engine::WhisperSmallDialect:
            return Engine::MoonshineTiny;
        default:
            return e;
    }
}

bool file_calibration_too_slow(const Plan& p, const Calibration& c) {
    return c.file_speed_default >= 0 && c.file_speed_default < kMinDefaultFileSpeed &&
           p.file.engine != Engine::MoonshineTiny;
}

void step_file_plan_down(Plan& p, const DeviceInfo& d) {
    FilePlan& f = p.file;
    f.overnight_engine = f.engine;  // keep the heavier model as an explicit overnight choice
    f.overnight_quant = f.quant;
    f.engine = step_down(f.engine);
    f.use_gpu = false;
    const bool lite = f.engine == Engine::MoonshineTiny;
    f.quant = lite ? Quant::None : cpu_quant(d);
    f.quick_engine = lite ? Engine::None : Engine::MoonshineTiny;
    if (p.tier > Tier::T0_Legacy) p.tier = static_cast<Tier>(static_cast<int>(p.tier) - 1);
    p.reason += "; calibration was too slow, so the default stepped down one model";
}

void apply_live_calibration(Plan& p, const Calibration& c) {
    if (c.live_speed_moonshine < 0) return;
    p.live.needs_calibration = false;
    p.live.supported = c.live_speed_moonshine >= kMinLiveSpeed;
    if (!p.live.supported) p.warnings.push_back("Live captions cannot keep up on this machine; the option is hidden");
}

}  // namespace

Plan choose_plan(const DeviceInfo& d) {
    if (const char* why = floor_violation(d)) {
        Plan p;
        p.reason = why;
        return p;
    }
    Plan p;
    p.tier = classify(d);
    p.reason = tier_reason(p.tier);
    p.file = plan_file(p.tier, d);
    p.live = plan_live(p.tier, d);
    apply_power_policy(p, d);
    add_hardware_warnings(p, d);
    return p;
}

Plan apply_calibration(Plan p, const DeviceInfo& d, const Calibration& c) {
    if (p.tier == Tier::Unsupported) return p;
    if (file_calibration_too_slow(p, c)) step_file_plan_down(p, d);
    apply_live_calibration(p, c);
    return p;
}

const char* to_string(Tier t) {
    switch (t) {
        case Tier::Unsupported:
            return "Unsupported";
        case Tier::T0_Legacy:
            return "T0 Legacy";
        case Tier::T1_Basic:
            return "T1 Basic";
        case Tier::T2_Standard:
            return "T2 Standard";
        case Tier::T3_Strong:
            return "T3 Strong";
    }
    return "?";
}

const char* to_string(Engine e) {
    switch (e) {
        case Engine::None:
            return "none";
        case Engine::MoonshineTiny:
            return "moonshine-tiny-ar";
        case Engine::WhisperSmallDialect:
            return "whisper-small-dialect";
        case Engine::WhisperMediumDialect:
            return "whisper-medium-dialect";
        case Engine::WhisperTurboDialect:
            return "whisper-turbo-dialect";
        case Engine::WhisperLargeDialect:
            return "whisper-large-dialect";
    }
    return "?";
}

const char* to_string(Quant q) {
    switch (q) {
        case Quant::None:
            return "-";
        case Quant::Q4_0:
            return "q4_0";
        case Quant::Q5_0:
            return "q5_0";
        case Quant::Q8_0:
            return "q8_0";
    }
    return "?";
}

}  // namespace subs
