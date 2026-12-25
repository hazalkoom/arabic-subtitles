# M0 acceptance: device selection and verification

**Decision on December 25, 2026: NOT ACCEPTED.** Hosted checks passed for the revision below. Physical Windows measurements, verified inference and measured calibration on target devices are outstanding. No hardware exception has been approved. M1 has not started.

## Software evidence

Reference: [c87f756](https://github.com/hazalkoom/arabic-subtitles/commit/c87f756c5a9385bc92b0c803ccd7d58980d008a2) on the import branch. These are observed results from [CI 51291325086](https://github.com/hazalkoom/arabic-subtitles/actions/runs/51291325086), [CodeQL](https://github.com/hazalkoom/arabic-subtitles/actions/runs/51291325089) and [dependency review](https://github.com/hazalkoom/arabic-subtitles/actions/runs/51291325057). Reproduce on a clean checkout using the [CI guide](ci-cd.md). Recheck the latest commit before acceptance; these counts describe this revision only.

| Check | Result |
| --- | --- |
| `bash tools/ci_build.sh dev` and `bash tools/ci_build.sh release` | PASS: Linux, 86 native tests per build, plus the Python ABI wrapper in each |
| `bash tools/ci_build.sh windows` | PASS: Windows Server 2022, MSVC 19.44, warnings as errors. 88 native passed, one Linux-only ISA check skipped; ABI wrapper passed |
| Windows diagnostic | PASS: `subs_probe` reported tier and device for a temporary directory, and exited 2 without arguments |
| `python3 -m pytest -q tools tests/test_calibration_harness.py` | PASS: 54 tests, including file/live model routing. No inference measurement |
| `bash tools/ci_build.sh asan` and `bash tools/fuzz_smoke.sh 20` | PASS: 86 native tests under ASan/UBSan and a separate fuzz smoke run. ABI intentionally excluded under sanitizers |
| `bash tools/ci_build.sh coverage` and gcovr | PASS: 408/443 core lines (92.1%, floor 80%), excluding `src/core/isa_detect.hpp`; native and ABI checks passed |
| Quality and merge checks | PASS: formatting, size, complexity, layer checks, shell, workflow and commit lint, clang-tidy, CodeQL, dependency review and `ci-gate`. Android skipped: no implementation |

The ABI wrapper runs [six pytest functions](../tests/abi/test_abi.py). Its successful CTest output reports one wrapper, not six individual results. The local Fedora export was mounted read-only; `bash tools/check.sh` stopped at missing clang-format (exit 127). No stale build was counted.

## Regressions checked

- **High, packing:** overlapping segments such as `[[1,5],[4,6]]` and extreme or fractional numbers could reach placement or narrowing. The [C boundary](../src/core/core_c.cpp) now rejects them. [Native tests](../tests/unit/test_window_pack.cpp) exercise ordering and splitting up to the last representable timestamp.
- **High, logging:** a sink throwing or logging from its callback could interrupt delivery or block. [Logging tests](../tests/unit/test_log.cpp) exercise recovery, reconfiguration, recursion and concurrent delivery. The [logger](../src/core/log.cpp) counts lost records. A follow-up regression verifies the first value survives when distinct invalid keys decode to the same name.

## Outstanding acceptance checks

For each device record PASS, FAIL or UNRUN, revision, OS build, CPU and driver versions, power state, volume, expected and observed values, command and exit status. Keep raw commands, logs, recordings and models private. Share only redacted summaries with anonymous device labels.

1. **UNRUN: physical Windows.** Use a 4 GB Celeron N4020/N5100 class laptop and an AVX2 reference PC. Include a pre-AVX2 CPU, integrated and discrete graphics, and both battery and AC observations. Identify unavailable configurations. Run the [Windows suite and diagnostic](../src/platform_win/README.md) and compare architecture, OS, ISA, physical cores, RAM, available disk and power to independent readings. Explain unit differences and disk drift. A missing directory or a file passed as a directory must fail cleanly. No illegal instructions or partial output on error.
2. **UNRUN: planning on hardware.** Verify the [planner](../src/core/planner.cpp) requires x64, Windows build ≥17763, physical RAM ≥3500 MiB and caller-available disk ≥1500 MiB. Exit 0 means the probe succeeded; check the tier and reason for an Unsupported result. With Vulkan disabled, supported machines without AVX2 must select T0. A synthetic discrete GPU with working Vulkan, at least 2000 MiB VRAM and 7000 MiB RAM can qualify for T3 even without AVX2. Compare DXGI results against known adapters; the 512 MiB dedicated-memory rule is a heuristic. The current probe must keep `vulkan_ok=false` and the resulting file plan must keep `use_gpu=false`. Vulkan device creation and a one-second smoke test are unimplemented; require both before enabling or claiming acceleration.
3. **UNRUN: measured calibration.** Use the [real command protocol](calibration.md) with operator-verified engines, separate file and live models and a real 16 kHz mono PCM16 WAV (normally 20 ± 0.5 seconds). Verify actual inference, record three runs per command, input identities and medians. Discard errors or timeouts. Both modes return `acceptance_evidence: false`; simulation cannot qualify.
4. **UNRUN: measured hand-off.** Run `subs_probe.exe . --calibration calibration-real.json` on the measured device and record the initial and adjusted plans. At 0.25× keep the default. At speeds in [0, 0.25×), a non-Lite default steps down once and keeps the heavier option overnight. Measure the replacement separately. A slower Lite result still fails the speed target; there is no lower option. For a supported device with a measurement, live must be enabled at or above 2.0× and disabled below. Only the C++ planner accepts -1 to preserve an unmeasured choice; the diagnostic requires both speeds to be nonnegative. For a 20-second clip the file and live budgets are 80 and 10 seconds respectively. The diagnostic applies the supplied speeds once without running inference. Automatic startup integration is absent.

## Decision rule

Require fresh green software checks, independent review and resolution of confirmed defects. Complete the physical checks or document explicit owner approval for each deferred hardware-only requirement. A missing software feature cannot be waived as a measured result. Keep acceleration disabled pending its own smoke test. Record the decision, evidence and reviewer here before starting the M1 engine comparison.
