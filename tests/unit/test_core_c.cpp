// The C ABI: JSON in, JSON out, error codes instead of exceptions.
#include <gtest/gtest.h>

#include <nlohmann/json.hpp>
#include <string>

#include "core_c.h"

using nlohmann::json;

namespace {

json call(int (*fn)(const char*, char*, int), const std::string& in, int* rc = nullptr) {
    char buf[8192];
    const int n = fn(in.c_str(), buf, sizeof buf);
    if (rc) *rc = n;
    return n >= 0 ? json::parse(std::string(buf, static_cast<size_t>(n))) : json();
}

TEST(CoreC, ReportsItsAbiVersion) {
    EXPECT_EQ(subs_abi_version(), SUBS_ABI_VERSION);
}

TEST(CoreC, PlansACeleronAsLegacy) {
    const json p =
        call(subs_plan, R"({"isa":"sse42","physical_cores":2,"ram_mb":3800,"gpu":"integrated","vulkan_ok":true})");
    EXPECT_EQ(p["tier"], "T0 Legacy");
    EXPECT_EQ(p["file"]["engine"], "moonshine-tiny-ar");
    EXPECT_EQ(p["threads"], 2);
}

TEST(CoreC, MissingKeysTakeDefaults) {
    EXPECT_EQ(call(subs_plan, "{}")["tier"], "T1 Basic");
}

TEST(CoreC, PacksWindows) {
    const json r = call(subs_pack_windows, R"({"segments":[[0,5000],[65000,70000]]})");
    ASSERT_EQ(r["windows"].size(), 1u);
    EXPECT_EQ(r["windows"][0]["duration_ms"], 10400);
}

TEST(CoreC, BadInputsReturnCodesNotExceptions) {
    int rc = 0;
    call(subs_plan, "not json", &rc);
    EXPECT_EQ(rc, SUBS_ERR_BAD_INPUT);
    call(subs_plan, R"({"isa":"pentium"})", &rc);
    EXPECT_EQ(rc, SUBS_ERR_BAD_INPUT);
    call(subs_pack_windows, R"({"segments":"oops"})", &rc);
    EXPECT_EQ(rc, SUBS_ERR_BAD_INPUT);
    char buf[8];
    EXPECT_EQ(subs_plan(nullptr, buf, sizeof buf), SUBS_ERR_BAD_INPUT);
}

TEST(CoreC, SmallBufferIsReportedNotOverrun) {
    char tiny[16];
    EXPECT_EQ(subs_plan("{}", tiny, sizeof tiny), SUBS_ERR_BUFFER_TOO_SMALL);
    EXPECT_EQ(subs_plan("{}", nullptr, 0), SUBS_ERR_BAD_INPUT);
}

}  // namespace
