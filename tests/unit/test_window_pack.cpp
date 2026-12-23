// Window packer tests, including a property test over 500 random inputs.
#include <gtest/gtest.h>

#include <limits>
#include <random>

#include "window_pack.hpp"

using namespace subs;

namespace {

TEST(WindowPack, EmptyInputGivesNoWindows) {
    EXPECT_TRUE(pack_windows({}).empty());
}

TEST(WindowPack, RejectsInvalidLimitsAndOverlappingSpeech) {
    EXPECT_TRUE(pack_windows({{0, 1}}, 0).empty());
    EXPECT_TRUE(pack_windows({{0, 1}}, -1).empty());
    EXPECT_TRUE(pack_windows({{0, 1}}, 10, -1).empty());
    EXPECT_TRUE(pack_windows({{0, 10}, {9, 20}}).empty());
    EXPECT_TRUE(pack_windows({{5, 10}, {2, 4}}).empty());
    EXPECT_TRUE(pack_windows({{-1, 2}}).empty());
    EXPECT_TRUE(pack_windows({{0, 10}, {11, 9}}).empty());
}

TEST(WindowPack, FinalPieceCanEndAtLargestTimestamp) {
    constexpr auto last = std::numeric_limits<int64_t>::max();
    const auto windows = pack_windows({{last - 5, last}}, 3);
    ASSERT_EQ(windows.size(), 2u);
    EXPECT_EQ(windows.back().duration_ms, 2);
    EXPECT_EQ(windows.back().to_source(2), last);
    const auto sparse = pack_windows({{0, 1}, {last - 1, last}}, 3, last);
    ASSERT_EQ(sparse.size(), 2u);
    EXPECT_EQ(sparse.back().duration_ms, 1);
}

TEST(WindowPack, SingleSegmentMapsBackToSourceTime) {
    const auto w = pack_windows({{1000, 4000}});
    ASSERT_EQ(w.size(), 1u);
    EXPECT_EQ(w[0].duration_ms, 3000);
    EXPECT_EQ(w[0].to_source(1000), 2000);
}

TEST(WindowPack, HundredSentencesBecomeThirteenWindows) {
    std::vector<Seg> segs;
    for (int64_t i = 0; i < 100; ++i) segs.push_back({i * 3500, i * 3500 + 3000});
    const auto w = pack_windows(segs);
    EXPECT_EQ(w.size(), 13u);  // instead of 100 padded 30-second encodes
}

TEST(WindowPack, LongPauseIsClippedAndTimesMapAcrossIt) {
    const auto w = pack_windows({{0, 5000}, {65000, 70000}});
    ASSERT_EQ(w.size(), 1u);
    EXPECT_EQ(w[0].duration_ms, 5000 + kMaxGapMs + 5000);
    EXPECT_EQ(w[0].to_source(5200), 5000);                     // inside the clipped pause
    EXPECT_EQ(w[0].to_source(5000 + kMaxGapMs + 100), 65100);  // 100 ms into the second segment
    EXPECT_EQ(w[0].to_source(99999), 70000);
}

TEST(WindowPack, SeventySecondsOfSpeechSplitsInThree) {
    const auto w = pack_windows({{0, 70000}});
    ASSERT_EQ(w.size(), 3u);
    EXPECT_EQ(w[0].duration_ms, 28000);
    EXPECT_EQ(w[1].duration_ms, 28000);
    EXPECT_EQ(w[2].duration_ms, 14000);
    EXPECT_EQ(w[2].src_start(), 56000);
}

TEST(WindowPack, ExactFillThenOverflowStartsANewWindow) {
    const auto w = pack_windows({{0, 7000}, {7000, 14000}, {14000, 21000}, {21000, 28000}, {28000, 35000}});
    ASSERT_EQ(w.size(), 2u);
    EXPECT_EQ(w[0].duration_ms, 28000);
    EXPECT_EQ(w[1].duration_ms, 7000);
}

std::vector<Seg> random_segments(std::mt19937& rng) {
    std::vector<Seg> segs;
    int64_t t = 0;
    const int n = 1 + static_cast<int>(rng() % 80);
    for (int i = 0; i < n; ++i) {
        t += static_cast<int64_t>(rng() % 3000);
        const int64_t len = 200 + static_cast<int64_t>(rng() % 40000);
        segs.push_back({t, t + len});
        t += len;
    }
    return segs;
}

int64_t speech_total(const std::vector<Seg>& segs) {
    int64_t total = 0;
    for (const Seg& s : segs) total += s.end_ms - s.start_ms;
    return total;
}

TEST(WindowPackProperty, EveryInvariantHoldsOnRandomInput) {
    std::mt19937 rng(42);
    for (int iter = 0; iter < 500; ++iter) {
        const auto segs = random_segments(rng);
        int64_t speech = 0;
        for (const Window& w : pack_windows(segs)) {
            EXPECT_LE(w.duration_ms, kMaxWindowMs);
            for (const Placement& p : w.parts) {
                speech += p.src_end_ms - p.src_start_ms;
                EXPECT_EQ(w.to_source(p.win_offset_ms), p.src_start_ms);
            }
        }
        EXPECT_EQ(speech, speech_total(segs));
    }
}

}  // namespace
