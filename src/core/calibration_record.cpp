#include "calibration_record.hpp"

#include <array>
#include <cmath>
#include <exception>
#include <new>
#include <nlohmann/json.hpp>
#include <string>

namespace subs {
namespace {

using Json = nlohmann::json;
using Event = Json::parse_event_t;
constexpr int kSchemaVersion = 1;     // tools/calibration/run_calibration.py
constexpr std::size_t kMaxDepth = 8;  // Twice the depth of the harness measurements.

struct InvalidRecord final : std::exception {};

/* Why: JSON objects normally collapse duplicate keys, making provenance ambiguous.
 * How: Count key events one level below each object start and compare at object end.
 * Throw to stop parsing because returning false would only discard a value.
 * Example: {"runs":1,"runs":2} emits two keys but has only one member.
 */
Json checked_json(std::string_view text) {
    std::array<std::size_t, kMaxDepth> counts{};
    const auto check = [&counts](int depth, Event event, const Json& value) {
        const auto level = static_cast<std::size_t>(depth);
        const bool start = event == Event::object_start || event == Event::array_start;
        if (start && level >= kMaxDepth) throw InvalidRecord{};
        if (event == Event::object_start) counts.at(level) = 0;
        if (event == Event::key) ++counts.at(level - 1);
        if (event == Event::object_end && counts.at(level) != value.size()) throw InvalidRecord{};
        return true;
    };
    return Json::parse(text.begin(), text.end(), check);
}

void check_header(const Json& record) {
    const auto& version = record.at("schema_version");
    if (!version.is_number_integer() || version != kSchemaVersion) throw InvalidRecord{};
    if (record.at("acceptance_evidence").get<bool>()) throw InvalidRecord{};
    if (record.at("engine_identity_verified").get<bool>()) throw InvalidRecord{};
}

bool simulated_mode(const Json& record) {
    const auto& mode = record.at("mode").get_ref<const std::string&>();
    const auto& status = record.at("measurement_status").get_ref<const std::string&>();
    if (mode == "simulated" && status == "simulated_input") return true;
    if (mode == "real" && status == "external_engine_command") return false;
    throw InvalidRecord{};
}

double speed(const Json& value) {
    if (!value.is_number()) throw InvalidRecord{};
    const double result = value.get<double>();
    if (!std::isfinite(result) || result < 0) throw InvalidRecord{};
    return result;
}

CalibrationRecord decode(const Json& record) {
    check_header(record);
    const bool simulated = simulated_mode(record);
    const auto& values = record.at("calibration");
    return {{speed(values.at("file_speed_default")), speed(values.at("live_speed_moonshine"))}, simulated};
}

}  // namespace

Status parse_calibration_record(std::string_view json, CalibrationRecord& out) noexcept {
    try {
        if (json.empty() || json.size() > kMaxCalibrationBytes) throw InvalidRecord{};
        if (json.find('\0') != std::string_view::npos) throw InvalidRecord{};
        out = decode(checked_json(json));
        return {};
    } catch (const InvalidRecord&) {
        return {ErrorCode::BadInput, {}};
    } catch (const Json::exception&) {
        return {ErrorCode::BadInput, {}};
    } catch (const std::bad_alloc&) {
        return {ErrorCode::OutOfMemory, {}};
    } catch (const std::exception&) {
        return {ErrorCode::Internal, {}};
    }
}

}  // namespace subs
