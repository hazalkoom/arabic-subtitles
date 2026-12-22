// log.cpp - see log.hpp for the rules.
#include "log.hpp"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <mutex>

namespace subs::log {
namespace {

std::mutex g_mutex;  // guards the sink and the job id; formatting happens outside the lock
Sink g_sink;
std::string g_job_id;
std::atomic<Level> g_min_level{Level::Info};

const char* level_name(Level l) {
    static const char* const names[] = {"trace", "debug", "info", "warn", "error"};
    return names[static_cast<int>(l)];
}

void append_control_escape(std::string& out, unsigned char c) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "\\u%04x", c);
    out += buf;
}

// The two-character escape for characters JSON names explicitly, or nullptr if there is none.
const char* short_escape(char ch) {
    switch (ch) {
        case '"':
            return "\\\"";
        case '\\':
            return "\\\\";
        case '\n':
            return "\\n";
        case '\r':
            return "\\r";
        case '\t':
            return "\\t";
        default:
            return nullptr;
    }
}

void append_escaped_char(std::string& out, char ch) {
    if (const char* esc = short_escape(ch)) {
        out += esc;
        return;
    }
    const auto c = static_cast<unsigned char>(ch);
    if (c < 0x20)
        append_control_escape(out, c);
    else
        out += ch;
}

void append_value(std::string& out, const Value& v) {
    if (const auto* s = std::get_if<std::string>(&v)) {
        out += '"' + json_escape(*s) + '"';
    } else if (const auto* i = std::get_if<int64_t>(&v)) {
        out += std::to_string(*i);
    } else if (const auto* b = std::get_if<bool>(&v)) {
        out += *b ? "true" : "false";
    } else {
        char buf[32];
        std::snprintf(buf, sizeof buf, "%.6g", std::get<double>(v));
        out += buf;
    }
}

void append_field(std::string& out, const char* key, const Value& v) {
    out += ",\"";
    out += key;
    out += "\":";
    append_value(out, v);
}

int64_t unix_ms_now() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

void default_sink(const std::string& line) {
    std::fprintf(stderr, "%s\n", line.c_str());
}

}  // namespace

std::string json_escape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 2);
    for (char ch : s) append_escaped_char(out, ch);
    return out;
}

std::string format_record(const Record& r, int64_t now_ms) {
    std::string out = "{\"ts_ms\":" + std::to_string(now_ms);
    out += std::string(",\"level\":\"") + level_name(r.level) + "\"";
    out += std::string(",\"component\":\"") + json_escape(r.component) + "\"";
    out += std::string(",\"event\":\"") + json_escape(r.event) + "\"";
    for (const Field& f : r.fields) append_field(out, f.first, f.second);
    return out + "}";
}

void set_sink(Sink sink) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_sink = std::move(sink);
}

void set_min_level(Level l) {
    g_min_level.store(l);
}

void set_job_id(std::string id) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_job_id = std::move(id);
}

void write(Level level, const char* component, const char* event, std::initializer_list<Field> fields) {
    if (level < g_min_level.load()) return;
    std::string line = format_record(Record{level, component, event, fields}, unix_ms_now());
    std::lock_guard<std::mutex> lock(g_mutex);
    if (!g_job_id.empty()) line.insert(line.size() - 1, ",\"job_id\":\"" + json_escape(g_job_id) + "\"");
    if (g_sink)
        g_sink(line);
    else
        default_sink(line);
}

}  // namespace subs::log
