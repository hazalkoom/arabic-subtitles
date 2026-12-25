# Testing strategy

Use the [CI guide](ci-cd.md) for commands and [M0 acceptance](m0-acceptance.md) for results by revision and platform. Each CTest ABI entry wraps a separate pytest suite. Release builds also reload the staged library before creating an archive. Staged native clients also exercise the SDK. These library checks do not transcribe speech. See [D1](desktop.md) for the separate real-video demonstration.

| Layer | Protects against | Tool | Runs |
| --- | --- | --- | --- |
| **Tooling** | Merge and release decisions, packaging, calibration inputs and model routing | pytest on `tools` and `tests/test_calibration_harness.py` | every PR |
| **Unit** | Logic mistakes in one function | GoogleTest (`tests/unit`) | every PR, Linux dev, release, ASan/UBSan and coverage; Windows x64 Release |
| **Property** | Cases nobody thought of (window packer invariants over 500 random inputs) | GoogleTest with a seeded RNG | every PR |
| **Robustness** | Crashes and hangs on hostile input (10,000 mutated JSON inputs) | GoogleTest under ASan and UBSan | every PR |
| **ABI** | The C interface breaking for other languages | pytest and ctypes (`tests/abi`) | every PR (non-sanitized builds) |
| **Sanitizers** | Memory errors, undefined behaviour, data races | ASan + UBSan every PR; TSan nightly | CI |
| **Static analysis** | Bug patterns the compiler misses | clang-tidy, CodeQL | clang-tidy on every PR; CodeQL on PR, main and weekly schedule |
| **Fuzz** | Inputs no human would write | libFuzzer (`fuzz/`) | 20 seconds per PR and 10 minutes nightly |
| **End-to-end** | The pieces failing to work together | see below | planned for the Windows/release jobs once the app and worker exist |

## Unit tests

- One behaviour per test, named for the behaviour: `LegacyGetsAnOvernightWhisperWithQ4`.
- Table-driven when many cases share a shape (`RealMachines` uses 11 simulated device descriptions).
- No file system, network or clock in core unit tests. Pass data in.
- A bug fix starts with a failing test.
- Coverage floor: 80% of core lines excluding `isa_detect.hpp` (`gcovr --fail-under-line 80`). Coverage is a floor, not a goal; a test that asserts nothing does not count.

## Planned regression tests

Two kinds, with different homes:

1. **Behavioural regression** (the line builder's output, the planner's choices): golden files in `tests/golden/`, compared exactly. Update a golden file only in a PR that explains why the output should change.
2. **Quality regression** (WER): the 20-clip eval set. Audio must stay outside Git. A future job will compare each engine's WER and loop count to ceilings stored in `tools/eval/ceilings.json`; a rise of more than 2 points absolute fails. Ceilings are changed in their own PR.

## End-to-end tests

These scenarios define the acceptance suite for later milestones. They are not executable in the current starter because the transcription CLI, worker, installer and Qt UI do not exist yet.

| Scenario | How | Where |
| --- | --- | --- |
| Headless transcription | `arabic_subtitles --headless clip.wav out.srt` with a tiny model; assert a valid SRT with monotonic times | Windows runner |
| Installer | Silent install (`/VERYSILENT`), start, transcribe a clip, silent uninstall, assert nothing is left | Windows runner, release only |
| Worker crash recovery | Kill the worker mid-file; assert the job finishes and the journal resumed | Windows runner |
| Old CPU | Start under an emulated SSE4.2-only CPU (QEMU `-cpu Nehalem` or Intel SDE); assert no illegal instruction | nightly |
| GUI smoke | Start the app, drop a file with UI Automation (pywinauto), assert a window title and an output file | Windows runner |
| Android | Instrumented tests on an emulator (correctness only; emulators say nothing about speed) | android job |

Future transcription tests will use a **tiny** model so they are fast; quality is measured separately on the eval set with the real models.

## Planned performance tests

- **Budgets** (unmeasured targets; each becomes a test once the relevant engine and UI exist): peak RAM under 400 MB for the Lite engine and under 1.3 GB for Whisper medium; start-up to window under 3 seconds; cancel within 1 second; live lag under 1.5 seconds on a mainstream machine.
- **Proposed micro-benchmarks** for pure functions, run on a normal CI runner and compared only against the previous run on the same runner.
- **Real-hardware speed** is planned to run on the self-hosted Celeron laptop. GitHub-hosted runners are too noisy and too fast to say anything about weak machines.
- **Future device runner:** allow manual runs only on reviewed `main` revisions. No such runner is configured in the workflows. It must never run for pull requests, because a pull request can contain code that runs on your machine.

## Flaky tests

A test that fails once in 50 runs is a bug. The nightly ASan/UBSan job runs up to 50 additional native repetitions and stops at the first failure. Preserve the log, reproduce the failure, and fix it. Do not hide intermittent failures behind retries.
