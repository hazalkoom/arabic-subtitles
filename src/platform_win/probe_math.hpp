// probe_math.hpp - portable, pure helpers used by the Windows probe and its Linux tests.
// No Windows headers: this compiles anywhere so CI can test the risky conversions and parsing.
#pragma once
#include <cstddef>
#include <cstdint>

#include "planner.hpp"
#include "status.hpp"

namespace subs {

/// A borrowed byte range from either a Windows API buffer or a test fixture.
struct ByteBuffer {
    const std::uint8_t* data = nullptr;  // not owned; may be null only when size is 0
    std::size_t size = 0;                // bytes, not elements
};

/// Converts a byte count to whole MiB, truncating the remainder and saturating at INT_MAX.
/// @param bytes Byte count (bytes, not MiB). Large values saturate instead of overflowing.
/// @return Whole MiB in the range [0, INT_MAX].
int bytes_to_mib_saturated(std::uint64_t bytes);

/// Converts an unsigned 32-bit Windows value (build number or count) to int safely.
/// @param value Unitless value from the platform; values above INT_MAX saturate.
/// @return The value in the range [0, INT_MAX].
int u32_to_int_saturated(std::uint32_t value);

/// Counts validated records in a GetLogicalProcessorInformationEx buffer.
/// Every record starts with a DWORD Relationship and a DWORD Size. The Size field is untrusted:
/// it must be at least the 8-byte header and must not run past the buffer. Parsing stops at the
/// first malformed record, so a hostile or truncated buffer cannot make the caller read out of bounds.
/// @param buffer Bytes returned by the API, starting at the first record (bytes).
/// @param expected_relationship Relationship value required in every record; RelationProcessorCore is 0.
/// @param count Output: number of valid records. Set only on success; at most 4096 is accepted.
/// @return Ok; BadInput for a null/empty/truncated buffer or a wrong Relationship;
///         BufferTooSmall when Size is zero or exceeds the remaining bytes; Internal above the cap.
Status count_processor_records(ByteBuffer buffer, std::uint32_t expected_relationship, int& count);

/// Classifies a hardware DXGI adapter from the memory pools in DXGI_ADAPTER_DESC1.
/// DXGI has no discrete/integrated flag, so this is a documented heuristic: at least 512 MiB of
/// dedicated video memory is treated as discrete, any smaller non-zero pool as integrated, and no
/// memory as none. This is not proof that Vulkan exists; callers keep `vulkan_ok` false until a
/// real device-creation smoke test exists.
/// @param dedicated_bytes DXGI_ADAPTER_DESC1::DedicatedVideoMemory (bytes).
/// @param shared_bytes DXGI_ADAPTER_DESC1::SharedSystemMemory (bytes).
/// @return None, Integrated or Discrete according to the heuristic above.
GpuKind classify_gpu_kind(std::uint64_t dedicated_bytes, std::uint64_t shared_bytes);

}  // namespace subs
