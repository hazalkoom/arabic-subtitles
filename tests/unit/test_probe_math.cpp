// Portable probe helpers: saturation, bounded record parsing and the documented GPU heuristic.
#include <gtest/gtest.h>

#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <limits>
#include <vector>

#include "probe_math.hpp"

using namespace subs;

namespace {

constexpr std::uint32_t kRelationProcessorCore = 0;
constexpr std::uint64_t kMib = 1024ull * 1024ull;

void put_u32(std::vector<std::uint8_t>& bytes, std::size_t offset, std::uint32_t value) {
    std::memcpy(bytes.data() + offset, &value, sizeof(value));
}

std::vector<std::uint8_t> make_records(std::initializer_list<std::uint32_t> sizes) {
    std::size_t total = 0;
    for (const std::uint32_t size : sizes) total += size;
    std::vector<std::uint8_t> bytes(total, 0);
    std::size_t offset = 0;
    for (const std::uint32_t size : sizes) {
        put_u32(bytes, offset, kRelationProcessorCore);
        put_u32(bytes, offset + 4, size);
        offset += size;
    }
    return bytes;
}

ByteBuffer view(const std::vector<std::uint8_t>& bytes) {
    return ByteBuffer{bytes.data(), bytes.size()};
}

}  // namespace

TEST(BytesToMib, ConvertsWholeMiBAndTruncatesTheRemainder) {
    EXPECT_EQ(bytes_to_mib_saturated(0), 0);
    EXPECT_EQ(bytes_to_mib_saturated(kMib - 1), 0);
    EXPECT_EQ(bytes_to_mib_saturated(kMib), 1);
    EXPECT_EQ(bytes_to_mib_saturated(3 * kMib + 123), 3);
}

TEST(BytesToMib, SaturatesInsteadOfOverflowingInt) {
    constexpr int kMaxInt = std::numeric_limits<int>::max();
    EXPECT_EQ(bytes_to_mib_saturated(static_cast<std::uint64_t>(kMaxInt) * kMib), kMaxInt);
    EXPECT_EQ(bytes_to_mib_saturated(std::numeric_limits<std::uint64_t>::max()), kMaxInt);
}

TEST(U32ToInt, SaturatesAtIntMax) {
    EXPECT_EQ(u32_to_int_saturated(0), 0);
    EXPECT_EQ(u32_to_int_saturated(19045), 19045);
    EXPECT_EQ(u32_to_int_saturated(std::numeric_limits<std::uint32_t>::max()), std::numeric_limits<int>::max());
}

TEST(ProcessorRecords, CountsEveryValidatedRecord) {
    const auto bytes = make_records({12, 8, 24});
    int count = -1;
    const Status s = count_processor_records(view(bytes), kRelationProcessorCore, count);
    ASSERT_TRUE(s.ok()) << s.message;
    EXPECT_EQ(count, 3);
}

TEST(ProcessorRecords, RejectsAnEmptyOrTruncatedHeader) {
    int count = -1;
    EXPECT_EQ(count_processor_records(ByteBuffer{nullptr, 0}, kRelationProcessorCore, count).code, ErrorCode::BadInput);
    const std::vector<std::uint8_t> seven(7, 0);
    EXPECT_EQ(count_processor_records(view(seven), kRelationProcessorCore, count).code, ErrorCode::BadInput);
}

TEST(ProcessorRecords, RejectsASizeThatExceedsTheBuffer) {
    auto bytes = make_records({12});
    put_u32(bytes, 4, 16);
    int count = -1;
    EXPECT_EQ(count_processor_records(view(bytes), kRelationProcessorCore, count).code, ErrorCode::BufferTooSmall);
}

TEST(ProcessorRecords, RejectsAZeroSizeAndAWrongRelationship) {
    auto zero_size = make_records({12});
    put_u32(zero_size, 4, 0);
    int count = -1;
    EXPECT_EQ(count_processor_records(view(zero_size), kRelationProcessorCore, count).code, ErrorCode::BufferTooSmall);
    auto wrong_relationship = make_records({12});
    put_u32(wrong_relationship, 0, 1);
    EXPECT_EQ(count_processor_records(view(wrong_relationship), kRelationProcessorCore, count).code,
              ErrorCode::BadInput);
}

TEST(ProcessorRecords, RejectsAnImplausibleCoreCount) {
    std::vector<std::uint8_t> bytes(4097 * 8, 0);
    for (std::size_t offset = 0; offset < bytes.size(); offset += 8) {
        put_u32(bytes, offset, kRelationProcessorCore);
        put_u32(bytes, offset + 4, 8);
    }
    int count = -1;
    EXPECT_EQ(count_processor_records(view(bytes), kRelationProcessorCore, count).code, ErrorCode::Internal);
}

TEST(GpuKind, NoReportedMemoryIsNone) {
    EXPECT_EQ(classify_gpu_kind(0, 0), GpuKind::None);
}

TEST(GpuKind, DedicatedMemoryAtTheThresholdIsDiscrete) {
    EXPECT_EQ(classify_gpu_kind(512 * kMib, 0), GpuKind::Discrete);
    EXPECT_EQ(classify_gpu_kind(8192 * kMib, 0), GpuKind::Discrete);
}

TEST(GpuKind, SmallDedicatedOrSharedMemoryIsIntegrated) {
    EXPECT_EQ(classify_gpu_kind(128 * kMib, 0), GpuKind::Integrated);
    EXPECT_EQ(classify_gpu_kind(0, 2048 * kMib), GpuKind::Integrated);
}
