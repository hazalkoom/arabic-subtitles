// log.hpp - structured logging: one JSON object per line (JSON Lines), UTF-8, no external dependencies.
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

// Escape a UTF-8 string for use inside a JSON string literal. Arabic and other non-ASCII text is passed
// through as UTF-8; only quotes, backslashes and control characters are escaped.
std::string json_escape(const std::string& s);

// One log record before formatting. `fields` points at a temporary list, so build a Record and use it
// within the same statement.
struct Record {
    Level level;
    const char* component;
    const char* event;
    std::initializer_list<Field> fields;
};

// Format one record as a single JSON line (without trailing newline). `now_ms` is Unix time in milliseconds.
std::string format_record(const Record& r, int64_t now_ms);

void set_sink(Sink sink);         // where finished lines go; default writes to stderr
void set_min_level(Level l);      // records below this level are dropped before formatting
void set_job_id(std::string id);  // attached to every record until cleared with an empty string

void write(Level level, const char* component, const char* event, std::initializer_list<Field> fields);

}  // namespace subs::log

// Convenience wrappers. Usage: log::info("worker", "worker_loaded", {{"load_ms", int64_t{2100}}, {"gpu", false}});
namespace subs::log {
inline void debug(const char* c, const char* e, std::initializer_list<Field> f = {}) {
    write(Level::Debug, c, e, f);
}
inline void info(const char* c, const char* e, std::initializer_list<Field> f = {}) {
    write(Level::Info, c, e, f);
}
inline void warn(const char* c, const char* e, std::initializer_list<Field> f = {}) {
    write(Level::Warn, c, e, f);
}
inline void error(const char* c, const char* e, std::initializer_list<Field> f = {}) {
    write(Level::Error, c, e, f);
}
}  // namespace subs::log
