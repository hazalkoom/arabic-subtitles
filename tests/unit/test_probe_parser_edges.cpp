// Edge cases for the bounded GetLogicalProcessorInformationEx record parser.
#include <gtest/gtest.h>

#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

#include "probe_math.hpp"

using namespace subs;

namespace {

constexpr std::uint32_t kRelationProcessorCore = 0;
constexpr int kUntouchedCount = 77;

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

TEST(ProcessorRecordEdges, AcceptsOneMinimalEightByteRecord) {
    const auto bytes = make_records({8});
    int count = kUntouchedCount;
    const Status status = count_processor_records(view(bytes), kRelationProcessorCore, count);
    ASSERT_TRUE(status.ok()) << status.message;
    EXPECT_EQ(count, 1);
}

TEST(ProcessorRecordEdges, AcceptsARecordThatExactlyFillsTheBuffer) {
    const auto bytes = make_records({12, 24});
    int count = kUntouchedCount;
    const Status status = count_processor_records(view(bytes), kRelationProcessorCore, count);
    ASSERT_TRUE(status.ok()) << status.message;
    EXPECT_EQ(count, 2);
}

TEST(ProcessorRecordEdges, RejectsATruncatedSecondHeaderAndKeepsTheCount) {
    auto bytes = make_records({12});
    bytes.resize(bytes.size() + 7, 0);
    int count = kUntouchedCount;
    const Status status = count_processor_records(view(bytes), kRelationProcessorCore, count);
    EXPECT_EQ(status.code, ErrorCode::BadInput);
    EXPECT_EQ(count, kUntouchedCount);
}

TEST(ProcessorRecordEdges, RejectsASecondRecordWhoseSizeRunsPastTheBuffer) {
    auto bytes = make_records({12, 8});
    put_u32(bytes, 12 + 4, 16);
    int count = kUntouchedCount;
    const Status status = count_processor_records(view(bytes), kRelationProcessorCore, count);
    EXPECT_EQ(status.code, ErrorCode::BufferTooSmall);
    EXPECT_EQ(count, kUntouchedCount);
}

TEST(ProcessorRecordEdges, RejectsATruncatedSecondBodyAndKeepsTheCount) {
    auto bytes = make_records({12});
    bytes.resize(bytes.size() + 4, 0);
    put_u32(bytes, 12, kRelationProcessorCore);
    int count = kUntouchedCount;
    const Status status = count_processor_records(view(bytes), kRelationProcessorCore, count);
    EXPECT_EQ(status.code, ErrorCode::BadInput);
    EXPECT_EQ(count, kUntouchedCount);
}

TEST(ProcessorRecordEdges, RejectsAWrongSecondRelationshipAndKeepsTheCount) {
    auto bytes = make_records({12, 8});
    put_u32(bytes, 12, 1);
    int count = kUntouchedCount;
    const Status status = count_processor_records(view(bytes), kRelationProcessorCore, count);
    EXPECT_EQ(status.code, ErrorCode::BadInput);
    EXPECT_EQ(count, kUntouchedCount);
}
