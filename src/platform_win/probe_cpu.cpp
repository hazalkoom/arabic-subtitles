// probe_cpu.cpp - physical cores from GetLogicalProcessorInformationEx plus CPUID/XGETBV ISA.
// Official reference:
// https://learn.microsoft.com/windows/win32/api/sysinfoapi/nf-sysinfoapi-getlogicalprocessorinformationex
#include <windows.h>

#include <cstdint>
#include <vector>

#include "isa_detect.hpp"
#include "probe_internal.hpp"
#include "probe_math.hpp"

namespace subs {
namespace {

constexpr DWORD kMaxProcessorBufferBytes = 16u * 1024u * 1024u;  // sanity cap; 4096 cores use far less

Status read_processor_buffer(std::vector<std::uint8_t>& buffer) {
    DWORD length = 0;
    if (GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &length))
        return Status::error(ErrorCode::Internal, "processor probe unexpectedly returned no buffer");
    if (GetLastError() != ERROR_INSUFFICIENT_BUFFER) return win32_error("GetLogicalProcessorInformationEx(size)");
    if (length == 0 || length > kMaxProcessorBufferBytes)
        return Status::error(ErrorCode::Internal, "processor buffer size is implausible");
    buffer.resize(length);
    auto* records = reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buffer.data());
    if (!GetLogicalProcessorInformationEx(RelationProcessorCore, records, &length))
        return win32_error("GetLogicalProcessorInformationEx(data)");
    if (length > buffer.size())
        return Status::error(ErrorCode::Internal, "processor buffer length changed during the call");
    buffer.resize(length);
    return Status{};
}

}  // namespace

Status probe_processor(DeviceInfo& out) {
    std::vector<std::uint8_t> buffer;
    Status status = read_processor_buffer(buffer);
    if (!status.ok()) return status;
    int cores = 0;
    status = count_processor_records(ByteBuffer{buffer.data(), buffer.size()}, RelationProcessorCore, cores);
    if (!status.ok()) return status;
    if (cores < 1) return Status::error(ErrorCode::Internal, "processor probe found no physical cores");
    out.physical_cores = cores;
    out.isa = detect_isa();
    return Status{};
}

}  // namespace subs
