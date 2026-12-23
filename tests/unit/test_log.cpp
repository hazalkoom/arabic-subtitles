// Logger tests: valid JSON, correct escaping (Arabic stays UTF-8), level filtering, job id attachment.
#include <gtest/gtest.h>

#include <limits>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <thread>
#include <vector>

#include "log.hpp"

using namespace subs::log;  // brings info(), warn(), set_sink() and friends into scope
using nlohmann::json;

namespace {

class LogCapture : public testing::Test {
protected:
    void SetUp() override {
        lines_.clear();
        set_min_level(Level::Info);
        set_job_id("");
        set_sink([this](const std::string& line) { lines_.push_back(line); });
    }
    void TearDown() override { set_sink(nullptr); }
    std::vector<std::string> lines_;
};

TEST_F(LogCapture, EveryRecordIsOneValidJsonObject) {
    info("worker", "worker_loaded", {{"load_ms", int64_t{2100}}, {"gpu", false}, {"engine", std::string("whisper")}});
    ASSERT_EQ(lines_.size(), 1u);
    const json j = json::parse(lines_[0]);
    EXPECT_EQ(j["level"], "info");
    EXPECT_EQ(j["component"], "worker");
    EXPECT_EQ(j["event"], "worker_loaded");
    EXPECT_EQ(j["load_ms"], 2100);
    EXPECT_EQ(j["gpu"], false);
    EXPECT_TRUE(j["ts_ms"].is_number_integer());
}

TEST_F(LogCapture, ArabicTextSurvivesAsUtf8) {
    const std::string arabic = "مرحبا بالعالم";
    info("test", "unicode_check", {{"text", arabic}});
    EXPECT_EQ(json::parse(lines_.at(0))["text"].get<std::string>(), arabic);
    EXPECT_NE(lines_[0].find(arabic), std::string::npos);  // not turned into \u escapes
}

TEST_F(LogCapture, QuotesBackslashesAndControlCharactersAreEscaped) {
    const std::string nasty = "a\"b\\c\nd\te\x01";
    warn("test", "escape_check", {{"v", nasty}});
    EXPECT_EQ(json::parse(lines_.at(0))["v"].get<std::string>(), nasty);
}

TEST_F(LogCapture, RecordsBelowTheMinimumLevelAreDropped) {
    debug("test", "too_quiet");
    EXPECT_TRUE(lines_.empty());
    set_min_level(Level::Debug);
    debug("test", "now_visible");
    EXPECT_EQ(lines_.size(), 1u);
}

TEST_F(LogCapture, JobIdIsAttachedUntilCleared) {
    set_job_id("job-42");
    info("pipeline", "window_done", {{"index", int64_t{7}}});
    EXPECT_EQ(json::parse(lines_.at(0))["job_id"], "job-42");
    set_job_id("");
    info("pipeline", "job_finished");
    EXPECT_FALSE(json::parse(lines_.at(1)).contains("job_id"));
}

TEST_F(LogCapture, ThrowingSinkDoesNotEscapeOrDisableLaterWrites) {
    static_assert(noexcept(write(Level::Info, "test", "event", {})));
    const auto before = dropped_records();
    int calls = 0;
    set_sink([&](const std::string& line) {
        if (++calls == 1) throw std::runtime_error("sink failure");
        lines_.push_back(line);
    });
    EXPECT_NO_THROW(info("test", "first"));
    EXPECT_EQ(dropped_records(), before + 1);
    info("test", "second");
    ASSERT_EQ(lines_.size(), 1u);
    EXPECT_EQ(json::parse(lines_.front())["event"], "second");
}

TEST_F(LogCapture, CallbackCanUpdateConfigurationWithoutRecursingForever) {
    set_sink([this](const std::string&) {
        info("test", "nested");
        set_job_id("next");
        set_sink([this](const std::string& line) { lines_.push_back(line); });
        lines_.emplace_back("original delivered");
    });
    info("test", "first");
    info("test", "second");
    set_job_id("");
    ASSERT_EQ(lines_.size(), 2u);
    EXPECT_EQ(lines_.front(), "original delivered");
    EXPECT_EQ(json::parse(lines_.back())["job_id"], "next");
}

TEST_F(LogCapture, FieldsCannotCorruptJsonOrReplaceMetadata) {
    const auto inf = std::numeric_limits<double>::infinity();
    info("test", "valid", {{"odd\"\n", inf}, {"event", false}, {"job_id", true}, {"bad", std::string("\xff")}});
    ASSERT_EQ(lines_.size(), 1u);
    const auto record = json::parse(lines_.front());
    EXPECT_EQ(record.at("event"), "valid");
    EXPECT_FALSE(record.contains("job_id"));
    EXPECT_TRUE(record.at("odd\"\n").is_null());
    EXPECT_EQ(record.at("bad"), "\xef\xbf\xbd");
    EXPECT_EQ(json_escape("a\"b"), "a\\\"b");
}

TEST_F(LogCapture, EquivalentKeysAfterUtf8RepairKeepTheFirstValue) {
    info("test", "collision", {{"\xff", int64_t{1}}, {"\xfe", int64_t{2}}, {"\xef\xbf\xbd", int64_t{3}}});
    const auto record = json::parse(lines_.at(0));
    EXPECT_EQ(record.at("\xef\xbf\xbd"), 1);
    EXPECT_EQ(record.size(), 5u);
}

TEST_F(LogCapture, StatefulSinkIsNotCopiedForEveryRecord) {
    set_sink([this, calls = 0](const std::string&) mutable { lines_.push_back(std::to_string(++calls)); });
    info("test", "first");
    info("test", "second");
    EXPECT_EQ(lines_, (std::vector<std::string>{"1", "2"}));
}

TEST_F(LogCapture, InvalidMetadataStillProducesJson) {
    const auto invalid = static_cast<Level>(99);
    const auto line = format_record({invalid, nullptr, nullptr, {{nullptr, true}, {"value", 0.125}}}, 42);
    const auto record = json::parse(line);
    EXPECT_EQ(record.at("level"), "unknown");
    EXPECT_EQ(record.at("component"), "");
    EXPECT_EQ(record.at("event"), "");
    EXPECT_EQ(record.at("value"), 0.125);
    EXPECT_EQ(record.size(), 5u);
}

TEST_F(LogCapture, ConcurrentWritersNeverInterleaveLines) {
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([] {
            for (int i = 0; i < 200; ++i) info("race", "tick", {{"i", int64_t{i}}});
        });
    for (auto& th : threads) th.join();
    ASSERT_EQ(lines_.size(), 800u);
    for (const auto& line : lines_) EXPECT_TRUE(json::parse(line).is_object());
}

}  // namespace
