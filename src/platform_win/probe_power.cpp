// probe_power.cpp - AC/battery state through GetSystemPowerStatus.
// Official reference: https://learn.microsoft.com/windows/win32/api/winbase/nf-winbase-getsystempowerstatus
#include <windows.h>

#include "probe_internal.hpp"

namespace subs {
namespace {

constexpr BYTE kAcLineStatusOffline = 0;
constexpr BYTE kAcLineStatusOnline = 1;
// 255 means unknown; any other value is not a documented state, so it is also rejected.

}  // namespace

Status probe_power(DeviceInfo& out) {
    SYSTEM_POWER_STATUS status{};
    if (!GetSystemPowerStatus(&status)) return win32_error("GetSystemPowerStatus");
    if (status.ACLineStatus != kAcLineStatusOffline && status.ACLineStatus != kAcLineStatusOnline)
        return Status::error(ErrorCode::Internal, "AC line status is unknown");
    out.on_battery = status.ACLineStatus == kAcLineStatusOffline;
    return Status{};
}

}  // namespace subs
