// log.cpp - see log.hpp for the rules.
#include "log.hpp"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <memory>
#include <mutex>
#include <nlohmann/json.hpp>

namespace subs::log {
namespace {

using Json = nlohmann::ordered_json;
std::mutex g_config;
std::mutex g_delivery;
std::shared_ptr<Sink> g_sink;
std::string g_job_id;
std::atomic<Level> g_min_level{Level::Info};
std::atomic<uint64_t> g_dropped{0};
thread_local bool g_writing = false;

const char* level_name(Level level) {
    static const char* const names[] = {"trace", "debug", "info", "warn", "error"};
    if (level < Level::Trace || level > Level::Error) return "unknown";
    return names[static_cast<int>(level)];
}

std::string encode(const Json& value) {
    return value.dump(-1, ' ', false, Json::error_handler_t::replace);
}

// Deduplicate the names consumers will actually see. Distinct invalid bytes (e.g. FF and FE)
// both become U+FFFD. Ordinary ASCII keys need no round trip through the JSON codec.
std::string field_name(const char* key) {
    const std::string name = key ? key : "";
    for (unsigned char ch : name) {
        if (ch >= 0x80) return Json::parse(encode(Json(name))).get<std::string>();
    }
    return name;
}

Json make_record(const Record& r, int64_t now_ms) {
    Json data = Json::object();
    data["ts_ms"] = now_ms;
    data["level"] = level_name(r.level);
    data["component"] = r.component ? r.component : "";
    data["event"] = r.event ? r.event : "";
    for (const auto& [raw_key, value] : r.fields) {
        const auto key = field_name(raw_key);
        if (!raw_key || key == "job_id" || data.contains(key)) continue;
        std::visit([&](const auto& item) { data[key] = item; }, value);
    }
    return data;
}

int64_t unix_ms_now() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

// Why: a sink can replace itself or update the job ID while it runs.
// How: serialize deliveries separately, retaining the current callback across configuration changes.
// Example: sink A installs B during record 1; A finishes record 1 and B receives record 2.
void deliver(Json data) {
    std::lock_guard<std::mutex> delivery(g_delivery);
    std::shared_ptr<Sink> sink;
    {
        std::lock_guard<std::mutex> config(g_config);
        sink = g_sink;
        if (!g_job_id.empty()) data["job_id"] = g_job_id;
    }
    const auto line = encode(data);
    if (sink) {
        (*sink)(line);
    } else if (std::fprintf(stderr, "%s\n", line.c_str()) < 0) {
        ++g_dropped;
    }
}

}  // namespace

std::string json_escape(const std::string& s) {
    const auto quoted = encode(Json(s));
    return quoted.substr(1, quoted.size() - 2);
}

std::string format_record(const Record& r, int64_t now_ms) {
    return encode(make_record(r, now_ms));
}

void set_sink(Sink sink) {
    auto next = sink ? std::make_shared<Sink>(std::move(sink)) : nullptr;
    std::lock_guard<std::mutex> config(g_config);
    g_sink.swap(next);  // destroy the old callable after unlocking
}

void set_min_level(Level l) {
    g_min_level.store(l);
}

void set_job_id(std::string id) {
    std::lock_guard<std::mutex> config(g_config);
    g_job_id = std::move(id);
}

uint64_t dropped_records() noexcept {
    return g_dropped.load();
}

void write(Level level, const char* component, const char* event, std::initializer_list<Field> fields) noexcept {
    if (level < g_min_level.load()) return;
    if (g_writing) {
        ++g_dropped;
        return;
    }
    g_writing = true;
    try {
        deliver(make_record({level, component, event, fields}, unix_ms_now()));
    } catch (...) {
        ++g_dropped;  // reporting a logging failure through the same sink would recurse
    }
    g_writing = false;
}

}  // namespace subs::log
