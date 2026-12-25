#include <gtest/gtest.h>

#include <string>
#include <string_view>

#include "calibration_record.hpp"

namespace {

constexpr char kSimulated[] = R"({
    "schema_version":1,"mode":"simulated","measurement_status":"simulated_input",
    "acceptance_evidence":false,"engine_identity_verified":false,
    "calibration":{"file_speed_default":0,"live_speed_moonshine":3},"note":"simulation"
})";

void expect_rejected(std::string_view input) {
    SCOPED_TRACE(input.substr(0, 256));
    subs::CalibrationRecord out{{4.5, 7.5}, false};
    EXPECT_EQ(subs::parse_calibration_record(input, out).code, subs::ErrorCode::BadInput);
    EXPECT_EQ(out.speeds.file_speed_default, 4.5);
    EXPECT_EQ(out.speeds.live_speed_moonshine, 7.5);
    EXPECT_FALSE(out.simulated);
}

void reject_change(std::string_view original, std::string_view replacement) {
    std::string input = kSimulated;
    const auto pos = input.find(original);
    ASSERT_NE(pos, std::string::npos) << original;
    input.replace(pos, original.size(), replacement);
    expect_rejected(input);
}

TEST(CalibrationRecord, AcceptsZeroAndIntegerSpeedsAtTheByteLimit) {
    std::string input = kSimulated;
    input.resize(subs::kMaxCalibrationBytes, ' ');
    subs::CalibrationRecord out{};
    ASSERT_TRUE(subs::parse_calibration_record(input, out).ok());
    EXPECT_TRUE(out.simulated);
    EXPECT_EQ(out.speeds.file_speed_default, 0.0);
    EXPECT_EQ(out.speeds.live_speed_moonshine, 3.0);
    expect_rejected(input + ' ');
}

TEST(CalibrationRecord, AppliesRealFormatSpeedsOnceWithoutRoundingUp) {
    constexpr char kReal[] = R"({
        "schema_version":1,"mode":"real","measurement_status":"external_engine_command",
        "acceptance_evidence":false,"engine_identity_verified":false,
        "measurements":{"file":{"wall_seconds":[80.00003]},"live":{"wall_seconds":[10.000001]}},
        "calibration":{"file_speed_default":0.24999990625003518,"live_speed_moonshine":1.99999980000002}
    })";
    subs::CalibrationRecord out{{}, true};
    ASSERT_TRUE(subs::parse_calibration_record(kReal, out).ok());
    EXPECT_FALSE(out.simulated);
    EXPECT_EQ(out.speeds.file_speed_default, 0.24999990625003518);
    EXPECT_EQ(out.speeds.live_speed_moonshine, 1.99999980000002);
    const subs::DeviceInfo device;
    const auto initial = subs::choose_plan(device);
    const auto adjusted = subs::apply_calibration(initial, device, out.speeds);
    EXPECT_EQ(adjusted.file.engine, subs::Engine::WhisperSmallDialect);
    EXPECT_EQ(adjusted.file.overnight_engine, initial.file.engine);
    EXPECT_FALSE(adjusted.live.supported);
}

TEST(CalibrationRecord, RequiresVersionOneMatchingProvenanceAndBothFalseFlags) {
    reject_change(R"("schema_version":1,)", "");
    for (const std::string value : {"2", "1.0", "true", R"("1")", "4294967297"}) {
        reject_change(":1,", ':' + value + ',');
    }
    reject_change(R"("mode":"simulated",)", "");
    reject_change(R"("simulated")", R"("real")");
    reject_change("simulated_input", "external_engine_command");
    reject_change(R"("simulated")", R"("simulate")");
    reject_change(R"("measurement_status":"simulated_input",)", "");
    for (const std::string flag : {"acceptance_evidence", "engine_identity_verified"}) {
        const auto field = '"' + flag + "\":";
        reject_change(field + "false,", "");
        for (const char* value : {"true", "0", "null", R"("false")"}) reject_change(field + "false", field + value);
    }
}

TEST(CalibrationRecord, RequiresBothFiniteNonnegativeSpeedsUnderCalibration) {
    reject_change("calibration", "speeds");
    reject_change("file_speed_default", "file");
    reject_change("live_speed_moonshine", "live");
    for (const std::string value : {"-1", "-0.01", "1e999", "NaN", "null", "false", R"("0")", "[]"}) {
        reject_change(":0,", ':' + value + ',');
        reject_change(":3}", ':' + value + '}');
    }
}

TEST(CalibrationRecord, RejectsMalformedTrailingAmbiguousAndDeeplyNestedInput) {
    for (const char* input : {"", "{", "[]", "{}"}) expect_rejected(input);
    expect_rejected(std::string(kSimulated) + "{}");
    expect_rejected(std::string(kSimulated) + '\0' + "{}");
    reject_change(":1,", R"(:2,"schema_version":1,)");
    reject_change(":0,", R"(:-1,"file_speed_default":0,)");
    reject_change(R"("simulation")", R"([{"x":1,"x":1}])");
    reject_change(R"("simulation")", std::string(128, '[') + std::string(128, ']'));
}

}  // namespace
