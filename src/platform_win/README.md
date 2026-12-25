# Windows device probe

M0 hardware probe and diagnostic CLI. Platform APIs fill the existing DeviceInfo; the pure core
planner chooses the tier. Core never includes Windows headers.

- device_probe.hpp exposes probe_device(directory, out), returning Status.
- probe_boundary validates paths, contains exceptions/logging failures and publishes only on success.
- probe_math handles saturating byte-to-MiB conversions and bounded processor-record parsing.
- probe_os, probe_cpu, probe_memory, probe_disk, probe_gpu and probe_power read Windows APIs.
- main.cpp prints device fields, the tier and the planner's reason.

## Build and run on Windows

Use Visual Studio 2022 with Desktop development with C++, a Windows SDK, Git Bash and x64 Python 3.12.
From the repository root in Git Bash, with a clean Python environment active:

```bash
python -m pip install "$(grep '^pytest==' tools/requirements.txt)" "$(grep '^cmake==' tools/requirements.txt)"
bash tools/ci_build.sh windows
./build/windows/src/platform_win/Release/subs_probe.exe .
```

Pass an existing directory. Add `--calibration record.json` to [compare plans](../../docs/calibration.md#planner-hand-off) instead of printing the device report. Exit 2 means invalid arguments, directory or record, 1 means diagnostic failure and 0 means success. Check the printed tier and reason even after exit 0: the planner can report `Unsupported`.

The device line uses MiB for RAM, dedicated video memory and disk available to the caller. `x64` reports the native AMD64 architecture check. ISA codes are 0 baseline (no usable AVX), 1 AVX, 2 AVX2 and 3 AVX-512. Code 0 does not establish SSE4.2 support. GPU codes are 0 none, 1 integrated and 2 discrete. See [planner types](../core/planner.hpp).

The `file:` line reports the initial engine recommendation and `use_gpu` flag. Compare `x64` with System type in Windows Settings. An engine name is a planning result, not a successful load or measurement.

## Tests and status

The [December 16 record](../../docs/superpowers/plans/2026-12-16-windows-device-probe.md) covers MinGW cross-compilation. [M0 acceptance](../../docs/m0-acceptance.md) records hosted MSVC execution and outstanding checks on target PCs.

Portable tests cover malformed records, conversions, empty and embedded-NUL paths, failure atomicity, exceptions and throwing logging sinks. Windows-specific tests cover probe invariants and invalid directories.

DXGI dedicated memory of at least 512 MiB is a classification heuristic. The probe returns `vulkan_ok=false` until device creation and a one-second smoke test exist. The diagnostic does not run a speech engine or measure calibration.
