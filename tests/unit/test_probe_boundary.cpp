// Portable tests for the probe module boundary: validation, exception containment and publishing.
#include <gtest/gtest.h>

#include <new>
#include <stdexcept>
#include <string>

#include "device_probe.hpp"
#include "log.hpp"
#include "probe_boundary.hpp"

using namespace subs;

namespace {

constexpr int kSentinelOsBuild = 12345;
constexpr int kSentinelRamMb = 4321;

DeviceInfo sentinel() {
    DeviceInfo device;
    device.os_build = kSentinelOsBuild;
    device.ram_mb = kSentinelRamMb;
    return device;
}

Status fill_every_field(const std::wstring&, DeviceInfo& out, void*) {
    out.os_build = 22631;
    out.ram_mb = 16384;
    out.physical_cores = 8;
    out.disk_free_mb = 500000;
    out.gpu = GpuKind::Discrete;
    out.vram_mb = 8192;
    out.on_battery = true;
    return Status{};
}

Status write_then_fail(const std::wstring&, DeviceInfo& out, void*) {
    out.os_build = 1;
    out.ram_mb = 2;
    return Status::error(ErrorCode::NotFound, "reader failed");
}

Status throw_bad_alloc(const std::wstring&, DeviceInfo&, void*) {
    throw std::bad_alloc();
}

Status throw_runtime_error(const std::wstring&, DeviceInfo&, void*) {
    throw std::runtime_error("unexpected reader failure");
}

Status record_call(const std::wstring&, DeviceInfo&, void* context) {
    *static_cast<bool*>(context) = true;
    return Status{};
}

// Restores the default sink even when an assertion aborts the test body early.
struct SinkReset {
    ~SinkReset() { log::set_sink(log::Sink{}); }
};

void expect_sentinel(const DeviceInfo& device) {
    EXPECT_EQ(device.os_build, kSentinelOsBuild);
    EXPECT_EQ(device.ram_mb, kSentinelRamMb);
}

}  // namespace

TEST(ProbeBoundary, PublishesEveryFieldAfterTheReaderSucceeds) {
    DeviceInfo out = sentinel();
    const Status status = probe_with_source(ProbeSource{&fill_every_field, nullptr}, L"C:\\", out);
    ASSERT_TRUE(status.ok()) << status.message;
    EXPECT_EQ(out.os_build, 22631);
    EXPECT_EQ(out.ram_mb, 16384);
    EXPECT_EQ(out.physical_cores, 8);
    EXPECT_EQ(out.disk_free_mb, 500000);
    EXPECT_EQ(out.gpu, GpuKind::Discrete);
    EXPECT_EQ(out.vram_mb, 8192);
    EXPECT_TRUE(out.on_battery);
}

TEST(ProbeBoundary, ReturnsAReaderFailureAndLeavesTheCallerOutputUntouched) {
    DeviceInfo out = sentinel();
    const Status status = probe_with_source(ProbeSource{&write_then_fail, nullptr}, L"C:\\", out);
    EXPECT_EQ(status.code, ErrorCode::NotFound);
    expect_sentinel(out);
}

TEST(ProbeBoundary, ConvertsBadAllocToOutOfMemoryAndLeavesOutputUntouched) {
    DeviceInfo out = sentinel();
    const Status status = probe_with_source(ProbeSource{&throw_bad_alloc, nullptr}, L"C:\\", out);
    EXPECT_EQ(status.code, ErrorCode::OutOfMemory);
    expect_sentinel(out);
}

TEST(ProbeBoundary, ConvertsAnUnknownExceptionToInternalAndLeavesOutputUntouched) {
    DeviceInfo out = sentinel();
    const Status status = probe_with_source(ProbeSource{&throw_runtime_error, nullptr}, L"C:\\", out);
    EXPECT_EQ(status.code, ErrorCode::Internal);
    expect_sentinel(out);
}

TEST(ProbeBoundary, RejectsAnEmbeddedNulBeforeCallingTheReader) {
    bool called = false;
    std::wstring path(L"C:\\");
    path.push_back(L'\0');
    path += L"hidden";
    DeviceInfo out = sentinel();
    const Status status = probe_with_source(ProbeSource{&record_call, &called}, path, out);
    EXPECT_EQ(status.code, ErrorCode::BadInput);
    EXPECT_FALSE(called);
    expect_sentinel(out);
}

TEST(ProbeBoundary, RejectsAnEmptyDirectoryWithoutCallingTheReader) {
    bool called = false;
    DeviceInfo out = sentinel();
    const Status status = probe_with_source(ProbeSource{&record_call, &called}, L"", out);
    EXPECT_EQ(status.code, ErrorCode::BadInput);
    EXPECT_FALSE(called);
    expect_sentinel(out);
}

TEST(ProbeBoundary, AThrowingSinkCannotFailASuccessfulPublish) {
    SinkReset reset;
    log::set_sink([](const std::string&) { throw std::runtime_error("sink failed"); });
    DeviceInfo out = sentinel();
    const Status status = probe_with_source(ProbeSource{&fill_every_field, nullptr}, L"C:\\", out);
    EXPECT_TRUE(status.ok()) << status.message;
    EXPECT_EQ(out.os_build, 22631);
}

TEST(ProbeBoundary, AThrowingSinkCannotReplaceAReaderFailure) {
    SinkReset reset;
    log::set_sink([](const std::string&) { throw std::runtime_error("sink failed"); });
    DeviceInfo out = sentinel();
    const Status status = probe_with_source(ProbeSource{&write_then_fail, nullptr}, L"C:\\", out);
    EXPECT_EQ(status.code, ErrorCode::NotFound);
    expect_sentinel(out);
}

#if !defined(_WIN32)
TEST(ProbeBoundary, PublicProbeRejectsNulBeforeReportingThePlatformAsUnsupported) {
    std::wstring path(L"/tmp");
    path.push_back(L'\0');
    path += L"hidden";
    DeviceInfo out = sentinel();
    const Status status = probe_device(path, out);
    EXPECT_EQ(status.code, ErrorCode::BadInput);
    expect_sentinel(out);
}
#endif

TEST(ProbeBoundary, LogsAStableEventWithoutLeakingTheDirectory) {
    SinkReset reset;
    std::string line;
    log::set_sink([&line](const std::string& value) { line = value; });
    DeviceInfo out;
    const Status status = probe_with_source(ProbeSource{&fill_every_field, nullptr}, L"C:\\secret\\dir", out);
    ASSERT_TRUE(status.ok()) << status.message;
    EXPECT_NE(line.find("device_probe_completed"), std::string::npos);
    EXPECT_EQ(line.find("secret"), std::string::npos);
}
