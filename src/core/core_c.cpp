// core_c.cpp - implementation of core_c.h. Translates JSON <-> core types and turns every failure into
// a return code, because exceptions must not cross the C boundary.
#include "core_c.h"

#include <cstring>
#include <limits>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>

#include "planner.hpp"
#include "window_pack.hpp"

namespace {

using nlohmann::json;
using namespace subs;

void require(bool condition, const char* what) {
    if (!condition) throw std::invalid_argument(what);
}

// Check the stored type and range before conversion: get<int>() would truncate 1.5 or overflow on 411e99.
int64_t checked_number(const json& value, int64_t limit) {
    require(value.is_number_integer() && value >= 0, "expected a nonnegative integer");
    require(value.get<uint64_t>() <= static_cast<uint64_t>(limit), "integer out of range");
    return value.get<int64_t>();
}

int device_number(const json& in, const char* key, int fallback) {
    if (!in.contains(key)) return fallback;
    return static_cast<int>(checked_number(in.at(key), std::numeric_limits<int>::max()));
}

Isa parse_isa(const std::string& s) {
    if (s == "sse42") return Isa::Sse42;
    if (s == "avx") return Isa::Avx;
    if (s == "avx2") return Isa::Avx2;
    if (s == "avx512") return Isa::Avx512;
    throw std::invalid_argument("unknown isa: " + s);
}

GpuKind parse_gpu(const std::string& s) {
    if (s == "none") return GpuKind::None;
    if (s == "integrated") return GpuKind::Integrated;
    if (s == "discrete") return GpuKind::Discrete;
    throw std::invalid_argument("unknown gpu kind: " + s);
}

DeviceInfo parse_device(const json& j) {
    require(j.is_object(), "expected a device object");
    DeviceInfo d;
    d.x64 = j.value("x64", d.x64);
    d.os_build = device_number(j, "os_build", d.os_build);
    d.physical_cores = device_number(j, "physical_cores", d.physical_cores);
    d.ram_mb = device_number(j, "ram_mb", d.ram_mb);
    d.disk_free_mb = device_number(j, "disk_free_mb", d.disk_free_mb);
    d.vulkan_ok = j.value("vulkan_ok", d.vulkan_ok);
    d.vram_mb = device_number(j, "vram_mb", d.vram_mb);
    d.on_battery = j.value("on_battery", d.on_battery);
    if (j.contains("isa")) d.isa = parse_isa(j.at("isa").get<std::string>());
    if (j.contains("gpu")) d.gpu = parse_gpu(j.at("gpu").get<std::string>());
    return d;
}

json file_plan_json(const FilePlan& f) {
    return {{"engine", to_string(f.engine)},
            {"quant", to_string(f.quant)},
            {"use_gpu", f.use_gpu},
            {"quick_engine", to_string(f.quick_engine)},
            {"overnight_engine", to_string(f.overnight_engine)},
            {"overnight_quant", to_string(f.overnight_quant)}};
}

json live_plan_json(const LivePlan& l) {
    return {{"supported", l.supported},
            {"needs_calibration", l.needs_calibration},
            {"engine", to_string(l.engine)},
            {"gpu_alternative", l.gpu_alternative}};
}

json plan_json(const Plan& p) {
    return {{"tier", to_string(p.tier)},      {"reason", p.reason},   {"file", file_plan_json(p.file)},
            {"live", live_plan_json(p.live)}, {"threads", p.threads}, {"eco_priority", p.eco_priority},
            {"warnings", p.warnings}};
}

// Limits that keep hostile input from causing huge allocations or loops.
constexpr int64_t kMaxMediaMs = 48LL * 3600 * 1000;  // 48 hours of audio
constexpr size_t kMaxSegments = 200000;
constexpr int64_t kMinWindowMs = 1000;
constexpr int64_t kMaxWindowLimitMs = 30000;

Seg parse_segment(const json& pair) {
    require(pair.is_array() && pair.size() == 2, "expected an integer pair");
    const Seg s{checked_number(pair.at(0), kMaxMediaMs), checked_number(pair.at(1), kMaxMediaMs)};
    require(s.end_ms >= s.start_ms, "segment out of range");
    return s;
}

std::vector<Seg> parse_segments(const json& j) {
    const json& list = j.at("segments");
    require(list.is_array() && list.size() <= kMaxSegments, "bad segment list");
    std::vector<Seg> segs;
    segs.reserve(list.size());
    for (const auto& pair : list) {
        const Seg s = parse_segment(pair);
        require(segs.empty() || s.start_ms >= segs.back().end_ms, "segments overlap or are unsorted");
        segs.push_back(s);
    }
    return segs;
}

json window_json(const Window& w) {
    json parts = json::array();
    for (const Placement& p : w.parts)
        parts.push_back(
            {{"src_start_ms", p.src_start_ms}, {"src_end_ms", p.src_end_ms}, {"win_offset_ms", p.win_offset_ms}});
    return {{"duration_ms", w.duration_ms}, {"parts", parts}};
}

json pack_json(const json& in) {
    int64_t max_ms = kMaxWindowMs;
    if (in.contains("max_window_ms")) max_ms = checked_number(in.at("max_window_ms"), kMaxWindowLimitMs);
    require(max_ms >= kMinWindowMs, "max_window_ms out of range");
    json windows = json::array();
    for (const Window& w : pack_windows(parse_segments(in), max_ms)) windows.push_back(window_json(w));
    return {{"windows", windows}};
}

// Copy `text` plus a NUL into the caller's buffer; report its length or the error.
int copy_out(const std::string& text, char* out, int out_cap) {
    if (out == nullptr || out_cap <= 0) return SUBS_ERR_BAD_INPUT;
    if (text.size() + 1 > static_cast<size_t>(out_cap)) return SUBS_ERR_BUFFER_TOO_SMALL;
    std::memcpy(out, text.c_str(), text.size() + 1);
    return static_cast<int>(text.size());
}

template <typename Fn>
int run_json_call(const char* in, char* out, int out_cap, Fn fn) {
    if (in == nullptr || out == nullptr || out_cap <= 0) return SUBS_ERR_BAD_INPUT;
    try {
        return copy_out(fn(json::parse(in)).dump(), out, out_cap);
    } catch (const json::exception&) {
        return SUBS_ERR_BAD_INPUT;
    } catch (const std::invalid_argument&) {
        return SUBS_ERR_BAD_INPUT;
    } catch (...) {
        return SUBS_ERR_INTERNAL;
    }
}

}  // namespace

extern "C" {

int subs_abi_version(void) {
    return SUBS_ABI_VERSION;
}

int subs_plan(const char* device_json, char* out, int out_cap) {
    return run_json_call(device_json, out, out_cap,
                         [](const json& j) { return plan_json(choose_plan(parse_device(j))); });
}

int subs_pack_windows(const char* segments_json, char* out, int out_cap) {
    return run_json_call(segments_json, out, out_cap, pack_json);
}

}  // extern "C"
