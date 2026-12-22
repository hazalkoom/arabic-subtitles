// planner.hpp - pure logic, no OS calls, no I/O. Unit tested on any platform.
#pragma once
#include <string>
#include <vector>

namespace subs {

enum class Isa { Sse42 = 0, Avx = 1, Avx2 = 2, Avx512 = 3 };
enum class GpuKind { None, Integrated, Discrete };
enum class Mode { File, Live };
enum class Tier { Unsupported = -1, T0_Legacy = 0, T1_Basic = 1, T2_Standard = 2, T3_Strong = 3 };

enum class Engine {
    None,
    MoonshineTiny,
    WhisperSmallDialect,
    WhisperMediumDialect,
    WhisperTurboDialect,
    WhisperLargeDialect
};
enum class Quant { None, Q4_0, Q5_0, Q8_0 };

struct DeviceInfo {
    bool x64 = true;
    int os_build = 19045;  // Windows build number; 17763 = Windows 10 1809
    Isa isa = Isa::Avx2;
    int physical_cores = 4;
    int ram_mb = 8000;  // total, as GlobalMemoryStatusEx reports it
    int disk_free_mb = 20000;
    GpuKind gpu = GpuKind::None;
    bool vulkan_ok = false;  // a Vulkan 1.2+ device was created and passed a 1-second smoke test
    int vram_mb = 0;
    bool on_battery = false;
};

// Results of the first-run calibration. -1 means "not measured yet".
// speed = audio seconds processed per wall-clock second ("x real time"). Higher is better.
struct Calibration {
    double file_speed_default = -1;    // speed of the plan's default file engine on the built-in clip
    double live_speed_moonshine = -1;  // speed of the streaming engine on the built-in clip
};

struct FilePlan {
    Engine engine = Engine::None;  // default full pass
    Quant quant = Quant::None;
    bool use_gpu = false;
    Engine quick_engine = Engine::None;      // fast first pass; with `engine` it enables "draft, then polish"
    Engine overnight_engine = Engine::None;  // heavier option that is only offered as a long job
    Quant overnight_quant = Quant::None;
};

struct LivePlan {
    bool supported = false;
    bool needs_calibration = false;
    Engine engine = Engine::None;  // CPU streaming engine
    bool gpu_alternative = false;  // a GPU Whisper streaming mode may be offered as "better quality"
};

struct Plan {
    Tier tier = Tier::Unsupported;
    std::string reason;  // why unsupported, or one line on how the tier was chosen
    FilePlan file;
    LivePlan live;
    int threads = 1;
    bool eco_priority = false;  // BELOW_NORMAL + EcoQoS
    std::vector<std::string> warnings;
};

// Hard floor. Anything below this gets a clear refusal, not a slow run.
constexpr int kMinWin10Build = 17763;  // Windows 10 1809, the Qt 6.8 floor
constexpr int kRam4GbClass = 3500;     // a "4 GB" machine reports about 3.7 to 3.9 GB
constexpr int kRam8GbClass = 7000;
constexpr int kRam16GbClass = 15000;
constexpr int kMinDiskMb = 1500;  // installer + Lite model + one Whisper model

Plan choose_plan(const DeviceInfo& d);
Plan apply_calibration(Plan p, const DeviceInfo& d, const Calibration& c);
const char* to_string(Tier t);
const char* to_string(Engine e);
const char* to_string(Quant q);

}  // namespace subs
