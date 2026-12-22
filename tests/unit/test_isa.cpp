// The CPU detector must agree with what the operating system says about the CPU it runs on.
#include <gtest/gtest.h>

#include <fstream>
#include <string>

#include "isa_detect.hpp"

using namespace subs;

namespace {

std::string read_cpu_flags() {
    std::ifstream f("/proc/cpuinfo");
    std::string line;
    while (std::getline(f, line))
        if (line.rfind("flags", 0) == 0) return " " + line + " ";
    return "";
}

bool has_flag(const std::string& flags, const char* name) {
    return flags.find(std::string(" ") + name + " ") != std::string::npos;
}

Isa expected_from_flags(const std::string& flags) {
    if (has_flag(flags, "avx512f")) return Isa::Avx512;
    if (has_flag(flags, "avx2")) return Isa::Avx2;
    return has_flag(flags, "avx") ? Isa::Avx : Isa::Sse42;
}

TEST(IsaDetect, MatchesProcCpuinfoOnLinux) {
    const std::string flags = read_cpu_flags();
    if (flags.empty()) GTEST_SKIP() << "no /proc/cpuinfo on this platform";
    EXPECT_EQ(detect_isa(), expected_from_flags(flags));
}

TEST(IsaDetect, ReturnsAKnownLevel) {
    const Isa isa = detect_isa();
    EXPECT_GE(static_cast<int>(isa), static_cast<int>(Isa::Sse42));
    EXPECT_LE(static_cast<int>(isa), static_cast<int>(Isa::Avx512));
}

}  // namespace
