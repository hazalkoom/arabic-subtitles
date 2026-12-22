# Windows device probe

M0 hardware probe and diagnostic CLI. Platform APIs fill the existing DeviceInfo; the pure core
planner chooses the tier. Core never includes Windows headers.

- device_probe.hpp exposes probe_device(directory, out), returning Status.
- probe_boundary validates paths, contains exceptions/logging failures and publishes only on success.
- probe_math handles saturating byte-to-MiB conversions and bounded processor-record parsing.
- probe_os, probe_cpu, probe_memory, probe_disk, probe_gpu and probe_power read Windows APIs.
- main.cpp prints device fields, the tier and the planner's reason.

## Build and run on Windows

    cmake --preset windows
    cmake --build --preset windows
    ctest --preset windows
    .\build\windows\src\platform_win\Release\subs_probe.exe C:\

The directory must exist. Disk space means bytes available to the caller for that directory.
Empty paths and embedded NUL are rejected. Failed probes leave the caller's output unchanged;
allocation failures become OutOfMemory, other exceptions Internal. Logs never include the directory.

## Tests and status

The recorded full `tools/check.sh` run (December 16, 2026) reports 23 tooling tests and 77
development CTest entries: 76 GoogleTest cases plus one `abi_python` entry that executes five Python
ABI cases. ASan/UBSan reports 76 native cases because the ABI test is excluded under sanitizers. Core
static analysis and additional clang-tidy checks on the three portable platform sources passed. The
[verification record](../../docs/superpowers/plans/2026-12-16-windows-device-probe.md) explains the
temporary UBSan runtime configuration required by that host.

Portable tests cover malformed records, conversions, failure atomicity, exceptions, path validation
and throwing logging sinks. Windows-only tests cover real-machine invariants and invalid directories
without creating, deleting or overwriting test files.

The final Windows code links with cached MinGW under warnings-as-errors; its tests compile against
the pinned GoogleTest headers. The CI workflow is configured to build and test with MSVC on a
hosted Windows runner. **MSVC and real Windows execution remain unverified until a run succeeds.**
Physical-machine behavior, GPU-driver differences and other hardware configurations also need
validation. M0 is not complete until those checks and a real-machine tier run succeed.

DXGI does not identify integrated versus discrete GPUs: dedicated memory of at least 512 MiB is a
heuristic requiring hardware validation. Vulkan stays disabled until device creation and a one-second
smoke test exist. Calibration still needs its real clip and engine.
