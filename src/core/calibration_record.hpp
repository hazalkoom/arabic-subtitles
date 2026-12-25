#pragma once
#include <cstddef>
#include <string_view>

#include "planner.hpp"
#include "status.hpp"

namespace subs {

// Bound both reads and parsing while leaving room for the harness's per-run metadata.
inline constexpr std::size_t kMaxCalibrationBytes = std::size_t{64} * 1024;

struct CalibrationRecord {
    Calibration speeds;
    bool simulated = false;
};

/// Read the planner fields from v1 UTF-8 JSON (json, at most kMaxCalibrationBytes bytes).
/// Replace out only on success. Return Ok, BadInput, OutOfMemory or Internal.
Status parse_calibration_record(std::string_view json, CalibrationRecord& out) noexcept;

}  // namespace subs
