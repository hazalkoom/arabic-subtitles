// probe_math.cpp - portable conversions and bounded parsing. Tested on Linux as well as Windows.
#include "probe_math.hpp"

#include <cstring>
#include <limits>

namespace subs {
namespace {

constexpr std::uint64_t kMib = 1024ull * 1024ull;
constexpr std::uint32_t kRecordHeaderBytes = 8;  // DWORD Relationship + DWORD Size
constexpr std::uint32_t kDiscreteVideoMemoryBytes = 512u * 1024u * 1024u;
constexpr int kMaxProcessorRecords = 4096;  // sanity cap; no supported machine reports close to this

// Why: GetLogicalProcessorInformationEx returns a caller-sized byte buffer whose record Size fields
// are untrusted; a corrupt or truncated buffer must never make the probe read past its end.
// How: every record starts with Relationship and Size as two DWORDs. The parser checks the 8-byte
// header, requires 8 <= Size <= bytes remaining, and advances by exactly Size, stopping at the first
// bad record without writing the caller's count.
// Example: a 44-byte buffer holding records of 12, 8 and 24 bytes yields 3. If the second header's
// Size says 40, offset 12 has only 32 bytes left, so the parse returns BufferTooSmall and the
// caller's count stays unchanged.
// Native-endian copy: Windows is little-endian, and this avoids alignment and aliasing problems.
bool read_u32(ByteBuffer buffer, std::size_t offset, std::uint32_t& out) {
    if (offset > buffer.size || buffer.size - offset < sizeof(out)) return false;
    std::memcpy(&out, buffer.data + offset, sizeof(out));
    return true;
}

Status read_record_header(ByteBuffer buffer, std::size_t offset, std::uint32_t expected, std::uint32_t& record_size) {
    if (buffer.size - offset < kRecordHeaderBytes)
        return Status::error(ErrorCode::BadInput, "processor record header is truncated");
    std::uint32_t relationship = 0;
    read_u32(buffer, offset, relationship);
    read_u32(buffer, offset + sizeof(std::uint32_t), record_size);
    if (record_size < kRecordHeaderBytes || record_size > buffer.size - offset)
        return Status::error(ErrorCode::BufferTooSmall, "processor record size exceeds the buffer");
    if (relationship != expected)
        return Status::error(ErrorCode::BadInput, "processor record has an unexpected relationship");
    return Status{};
}

}  // namespace

int bytes_to_mib_saturated(std::uint64_t bytes) {
    const std::uint64_t mib = bytes / kMib;
    const auto max = static_cast<std::uint64_t>(std::numeric_limits<int>::max());
    return static_cast<int>(mib > max ? max : mib);
}

int u32_to_int_saturated(std::uint32_t value) {
    const auto max = static_cast<std::uint32_t>(std::numeric_limits<int>::max());
    return static_cast<int>(value > max ? max : value);
}

Status count_processor_records(ByteBuffer buffer, std::uint32_t expected_relationship, int& count) {
    if (buffer.data == nullptr || buffer.size == 0)
        return Status::error(ErrorCode::BadInput, "processor buffer is empty");
    std::size_t offset = 0;
    int found = 0;
    while (offset < buffer.size) {
        std::uint32_t record_size = 0;
        Status status = read_record_header(buffer, offset, expected_relationship, record_size);
        if (!status.ok()) return status;
        if (found >= kMaxProcessorRecords)
            return Status::error(ErrorCode::Internal, "processor core count is implausible");
        ++found;
        offset += record_size;
    }
    count = found;
    return Status{};
}

GpuKind classify_gpu_kind(std::uint64_t dedicated_bytes, std::uint64_t shared_bytes) {
    if (dedicated_bytes == 0 && shared_bytes == 0) return GpuKind::None;
    return dedicated_bytes >= kDiscreteVideoMemoryBytes ? GpuKind::Discrete : GpuKind::Integrated;
}

}  // namespace subs
