// log.hpp - structured logging: one JSON object per line (JSON Lines), UTF-8.
// Rules (docs/logging.md): event names are stable snake_case ids, never sentences; no transcript text and no
// file names at info level or below; every record carries a component and, inside a job, a job_id.
#pragma once
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <string>
#include <utility>
#include <variant>

namespace subs::log {

enum class Level { Trace = 0, Debug, Info, Warn, Error };

using Value = std::variant<std::string, int64_t, double, bool>;
using Field = std::pair<const char*, Value>;
using Sink = std::function<void(const std::string& line)>;

/// Escape s without surrounding quotes; replace malformed UTF-8. May throw on allocation failure.
std::string json_escape(const std::string& s);

// One log record before formatting. `fields` points at a temporary list, so build a Record and use it
// within the same statement.
struct Record {
    Level level;
    const char* component;
    const char* event;
    std::initializer_list<Field> fields;
};

/// Return record r as one JSON line at Unix time now_ms, without job ID or newline. May throw on allocation.
std::string format_record(const Record& r, int64_t now_ms);

/// Install the serialized line callback, or pass an empty sink to restore stderr. May throw on setup failure.
void set_sink(Sink sink);
/// Drop records below severity l before formatting.
void set_min_level(Level l);
/// Attach id to subsequent records until cleared with an empty string. May throw on setup failure.
void set_job_id(std::string id);
/// Return the process count of failed or recursive emissions, excluding filtered records.
uint64_t dropped_records() noexcept;
/// Emit level, component, event and fields. Failures increment dropped_records() without propagating.
void write(Level level, const char* component, const char* event, std::initializer_list<Field> fields) noexcept;

}  // namespace subs::log

// Convenience wrappers. Usage: log::info("worker", "worker_loaded", {{"load_ms", int64_t{2100}}, {"gpu", false}});
namespace subs::log {
/// Emit a debug record for component c, event e and fields f with the same failure policy as write().
inline void debug(const char* c, const char* e, std::initializer_list<Field> f = {}) noexcept {
    write(Level::Debug, c, e, f);
}
/// Emit an info record for component c, event e and fields f with the same failure policy as write().
inline void info(const char* c, const char* e, std::initializer_list<Field> f = {}) noexcept {
    write(Level::Info, c, e, f);
}
/// Emit a warn record for component c, event e and fields f with the same failure policy as write().
inline void warn(const char* c, const char* e, std::initializer_list<Field> f = {}) noexcept {
    write(Level::Warn, c, e, f);
}
/// Emit an error record for component c, event e and fields f with the same failure policy as write().
inline void error(const char* c, const char* e, std::initializer_list<Field> f = {}) noexcept {
    write(Level::Error, c, e, f);
}
}  // namespace subs::log
