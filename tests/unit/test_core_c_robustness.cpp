// Hostile and garbled input must produce an error code, never a crash, hang or huge allocation.
// This is a deterministic stand-in for the nightly libFuzzer run (fuzz/), cheap enough for every PR.
#include <gtest/gtest.h>

#include <random>
#include <string>

#include "core_c.h"

namespace {

bool is_known_result(int rc) {
    return rc >= 0 || rc == SUBS_ERR_BAD_INPUT || rc == SUBS_ERR_BUFFER_TOO_SMALL || rc == SUBS_ERR_INTERNAL;
}

int call_plan(const std::string& in) {
    char out[4096];
    return subs_plan(in.c_str(), out, sizeof out);
}

int call_pack(const std::string& in) {
    char out[4096];
    return subs_pack_windows(in.c_str(), out, sizeof out);
}

std::string mutate(std::string s, std::mt19937& rng) {
    if (s.empty()) return s;
    const int edits = 1 + static_cast<int>(rng() % 4);
    for (int i = 0; i < edits; ++i) {
        const size_t pos = rng() % s.size();
        switch (rng() % 3) {
            case 0:
                s[pos] = static_cast<char>(rng() % 256);
                break;
            case 1:
                s.erase(pos, 1 + rng() % 3);
                break;
            default:
                s.insert(pos, 1, "{}[]\":,-0123456789e"[rng() % 20]);
                break;
        }
        if (s.empty()) break;
    }
    return s;
}

TEST(Robustness, MutatedPlanInputNeverCrashes) {
    std::mt19937 rng(7);
    const std::string seed = R"({"isa":"avx2","physical_cores":4,"ram_mb":8000,"gpu":"integrated","vulkan_ok":true})";
    for (int i = 0; i < 5000; ++i) EXPECT_TRUE(is_known_result(call_plan(mutate(seed, rng))));
}

TEST(Robustness, MutatedPackInputNeverCrashes) {
    std::mt19937 rng(11);
    const std::string seed = R"({"segments":[[0,3000],[3500,6500],[70000,73000]],"max_window_ms":28000})";
    for (int i = 0; i < 5000; ++i) EXPECT_TRUE(is_known_result(call_pack(mutate(seed, rng))));
}

TEST(Robustness, HugeRangesAreRejectedQuicklyInsteadOfLooping) {
    EXPECT_EQ(call_pack(R"({"segments":[[0,9000000000000000000]]})"), SUBS_ERR_BAD_INPUT);
    EXPECT_EQ(call_pack(R"({"segments":[[5,3]]})"), SUBS_ERR_BAD_INPUT);
    EXPECT_EQ(call_pack(R"({"segments":[[-5,3]]})"), SUBS_ERR_BAD_INPUT);
    EXPECT_EQ(call_pack(R"({"segments":[[0,1000]],"max_window_ms":1})"), SUBS_ERR_BAD_INPUT);
}

TEST(Robustness, PackingRequiresOrderedIntegerPairs) {
    EXPECT_EQ(call_pack(R"({"segments":[[411e99,73000]]})"), SUBS_ERR_BAD_INPUT);
    EXPECT_EQ(call_pack(R"({"segments":[[0,1.5]]})"), SUBS_ERR_BAD_INPUT);
    EXPECT_EQ(call_pack(R"({"segments":[[false,1]]})"), SUBS_ERR_BAD_INPUT);
    EXPECT_EQ(call_pack(R"({"segments":[[1,2,3]]})"), SUBS_ERR_BAD_INPUT);
    EXPECT_EQ(call_pack(R"({"segments":[[1,5],[4,7]]})"), SUBS_ERR_BAD_INPUT);
    EXPECT_EQ(call_pack(R"({"segments":[[5,6],[1,3]]})"), SUBS_ERR_BAD_INPUT);
    EXPECT_EQ(call_pack(R"({"segments":[],"max_window_ms":1e99})"), SUBS_ERR_BAD_INPUT);
    EXPECT_EQ(call_pack(R"({"segments":[[0,172800001]]})"), SUBS_ERR_BAD_INPUT);
    EXPECT_GT(call_pack(R"({"segments":[[0,0],[0,1000],[1000,1720]],"max_window_ms":1000})"), 0);
    EXPECT_GT(call_pack(R"({"segments":[[172770000,172800000]],"max_window_ms":30000})"), 0);
}

TEST(Robustness, DeviceNumbersAreCheckedBeforeConversion) {
    EXPECT_EQ(call_plan(R"({"ram_mb":true})"), SUBS_ERR_BAD_INPUT);
    EXPECT_EQ(call_plan(R"({"physical_cores":1e100})"), SUBS_ERR_BAD_INPUT);
    EXPECT_EQ(call_plan(R"({"vram_mb":18446744073709551615})"), SUBS_ERR_BAD_INPUT);
    EXPECT_EQ(call_plan(R"({"os_build":2147483648})"), SUBS_ERR_BAD_INPUT);
    EXPECT_EQ(call_plan(R"({"disk_free_mb":-1})"), SUBS_ERR_BAD_INPUT);
}

TEST(Robustness, DeeplyNestedJsonIsHandled) {
    const std::string deep(100000, '[');
    EXPECT_TRUE(is_known_result(call_plan(deep)));
}

}  // namespace
