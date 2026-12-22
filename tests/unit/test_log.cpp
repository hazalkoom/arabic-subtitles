// Logger tests: valid JSON, correct escaping (Arabic stays UTF-8), level filtering, job id attachment.
#include <gtest/gtest.h>

#include <nlohmann/json.hpp>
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
