// isa_detect.hpp - which SIMD level does THIS CPU and OS actually allow? Header-only, MSVC and GCC/Clang.
// The OS must have enabled the wider register state (XGETBV), not just the CPU advertise the instruction.
#pragma once
#include <cstdint>

#include "planner.hpp"
#if defined(_MSC_VER)
#include <intrin.h>
#else
#include <cpuid.h>
#endif

namespace subs {

inline void cpuid_ex(uint32_t leaf, uint32_t sub, uint32_t r[4]) {
#if defined(_MSC_VER)
    int a[4];
    __cpuidex(a, static_cast<int>(leaf), static_cast<int>(sub));
    for (int i = 0; i < 4; ++i) r[i] = static_cast<uint32_t>(a[i]);
#else
    __cpuid_count(leaf, sub, r[0], r[1], r[2], r[3]);
#endif
}

inline uint64_t xgetbv0() {
#if defined(_MSC_VER)
    return _xgetbv(0);
#else
    uint32_t lo, hi;
    __asm__ volatile("xgetbv" : "=a"(lo), "=d"(hi) : "c"(0));
    return (static_cast<uint64_t>(hi) << 32) | lo;
#endif
}

namespace isa_detail {
constexpr uint32_t kLeaf1EcxOsxsave = 1u << 27;
constexpr uint32_t kLeaf1EcxAvx = 1u << 28;
constexpr uint32_t kLeaf7EbxAvx2 = 1u << 5;
constexpr uint32_t kLeaf7EbxAvx512f = 1u << 16;
constexpr uint64_t kXcr0YmmState = 0x6;   // SSE and AVX register state enabled by the OS
constexpr uint64_t kXcr0ZmmState = 0xE6;  // plus opmask and ZMM state

inline uint32_t max_leaf() {
    uint32_t r[4];
    cpuid_ex(0, 0, r);
    return r[0];
}

inline bool cpu_reports_avx_and_osxsave() {
    uint32_t r[4];
    cpuid_ex(1, 0, r);
    return (r[2] & kLeaf1EcxOsxsave) && (r[2] & kLeaf1EcxAvx);
}

// True when the OS saves the YMM registers across context switches (XCR0 bits 1 and 2).
inline bool os_supports_avx(uint64_t xcr0) {
    return (xcr0 & kXcr0YmmState) == kXcr0YmmState;
}

inline uint32_t leaf7_ebx() {
    uint32_t r[4];
    cpuid_ex(7, 0, r);
    return r[1];
}

inline Isa wide_isa(uint64_t xcr0) {
    const uint32_t ebx = leaf7_ebx();
    const bool zmm_ok = (xcr0 & kXcr0ZmmState) == kXcr0ZmmState;
    if ((ebx & kLeaf7EbxAvx512f) && zmm_ok) return Isa::Avx512;
    return (ebx & kLeaf7EbxAvx2) ? Isa::Avx2 : Isa::Avx;
}
}  // namespace isa_detail

// Returns the highest level usable: Sse42, Avx, Avx2 or Avx512. A CPU below SSE4.2 returns Sse42 too;
// the planner's floor check treats that as "baseline", and ggml's baseline variant still runs on it.
inline Isa detect_isa() {
    using namespace isa_detail;
    if (max_leaf() < 1 || !cpu_reports_avx_and_osxsave()) return Isa::Sse42;
    const uint64_t xcr0 = xgetbv0();  // only legal once OSXSAVE is set, hence the check above
    if (!os_supports_avx(xcr0)) return Isa::Sse42;
    return max_leaf() < 7 ? Isa::Avx : wide_isa(xcr0);
}

}  // namespace subs
