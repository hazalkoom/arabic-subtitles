// probe_boundary.hpp - portable module boundary for probe_device: validation, exception containment
// and publish-on-success. No Windows headers, so Linux tests can exercise the real boundary.
#pragma once
#include <string>

#include "planner.hpp"
#include "status.hpp"

namespace subs {

/// Reads every DeviceInfo field from the platform into `out`.
/// @param disk_directory Already validated wide directory path: not empty and without embedded NUL.
/// @param out Scratch value owned by the boundary; the caller's DeviceInfo is never passed here.
/// @param context Opaque pointer from ProbeSource::context; may be null.
/// @return Ok only when every field in `out` is complete; otherwise a Status with a specific code.
using ProbeReadFn = Status (*)(const std::wstring& disk_directory, DeviceInfo& out, void* context);

/// One injected platform reader. The function pointer and context are borrowed and must outlive the call.
struct ProbeSource {
    ProbeReadFn read = nullptr;  // required; null yields Internal without touching the caller output
    void* context = nullptr;     // passed through unchanged; may be null
};

/// Runs one reader behind the probe module boundary.
/// Validates the directory, calls `source.read` on a local DeviceInfo, and copies that value to `out`
/// only after Ok. Contains std::bad_alloc as OutOfMemory and every other exception as Internal;
/// logging failures are swallowed so a throwing sink cannot change the result.
/// @param source Reader to invoke; `source.read` must not be null.
/// @param disk_directory Wide directory path (not empty, no embedded NUL).
/// @param out Receives the result only on Ok; otherwise it is left unchanged.
/// @return Ok; BadInput for an empty path or embedded NUL; OutOfMemory when allocation fails;
///         Internal for a null reader or an unexpected exception; otherwise the reader's Status.
///         A Status produced by an allocation failure may carry an empty message.
Status probe_with_source(const ProbeSource& source, const std::wstring& disk_directory, DeviceInfo& out);

}  // namespace subs
