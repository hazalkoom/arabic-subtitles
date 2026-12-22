# Testing strategy

The test pyramid for this project, from cheapest to most expensive. Each layer says what it protects, what tool runs it, and when. The current checkout has 76 GoogleTest cases plus one CTest `abi_python` entry that runs five pytest cases. The transcription executable, worker, installer and GUI scenarios below are acceptance targets; those components are not implemented yet.

| Layer | Protects against | Tool | Runs |
|---|---|---|---|
| **Tooling** | Merge decisions and model routing | pytest on `tools` and `tests/test_calibration_harness.py` | every PR |
| **Unit** | Logic mistakes in one function | GoogleTest (`tests/unit`) | every PR, in `dev`, `release` and `asan` builds |
| **Property** | Cases nobody thought of (window packer invariants over 500 random inputs) | GoogleTest with a seeded RNG | every PR |
| **Robustness** | Crashes and hangs on hostile input (10,000 mutated JSON inputs) | GoogleTest under ASan and UBSan | every PR |
| **ABI** | The C interface breaking for other languages | pytest and ctypes (`tests/abi`) | every PR (non-sanitized builds) |
| **Sanitizers** | Memory errors, undefined behaviour, data races | ASan + UBSan every PR; TSan nightly | CI |
| **Static analysis** | Bug patterns the compiler misses | clang-tidy, CodeQL | clang-tidy on every PR; CodeQL on PR, main and weekly schedule |
| **Fuzz** | Inputs no human would write | libFuzzer (`fuzz/`) | 20 seconds per PR and 10 minutes nightly |
| **Regression (quality)** | A change silently making Arabic worse | `tools/eval/run_eval.py` on the 20-clip set, WER ceilings | nightly and on demand (from M1) |
| **Regression (speed)** | A change silently making it slower | `tools/bench/run_bench.py` on the Celeron laptop | manual and weekly, never on PRs |
| **End-to-end** | The pieces failing to work together | see below | planned for the Windows/release jobs once the app and worker exist |

## Unit tests

- One behaviour per test, named for the behaviour: `LegacyGetsAnOvernightWhisperWithQ4`.
- Table-driven when many cases share a shape (`RealMachines` runs 11 devices).
- No file system, network or clock in core unit tests. Pass data in.
- A bug fix starts with a failing test.
- Coverage floor: 80% of core lines (`gcovr --fail-under-line 80`). Coverage is a floor, not a goal; a test that asserts nothing does not count.

## Planned regression tests

Two kinds, with different homes:

1. **Behavioural regression** (the line builder's output, the planner's choices): golden files in `tests/golden/`, compared exactly. Update a golden file only in a PR that explains why the output should change.
2. **Quality regression** (WER): the 20-clip eval set. Audio is **downloaded by script, never committed**. CI compares each engine's WER and loop count to ceilings stored in `tools/eval/ceilings.json`; a rise of more than 2 points absolute fails. Ceilings are changed in their own PR.

## End-to-end tests

These scenarios define the acceptance suite for later milestones. They are not executable in the current starter because the transcription CLI, worker, installer and Qt UI do not exist yet.

| Scenario | How | Where |
|---|---|---|
| Headless transcription | `arabic_subtitles --headless clip.wav out.srt` with a tiny model; assert a valid SRT with monotonic times | Windows runner |
| Installer | Silent install (`/VERYSILENT`), start, transcribe a clip, silent uninstall, assert nothing is left | Windows runner, release only |
| Worker crash recovery | Kill the worker mid-file; assert the job finishes and the journal resumed | Windows runner |
| Old CPU | Start under an emulated SSE4.2-only CPU (QEMU `-cpu Nehalem` or Intel SDE); assert no illegal instruction | nightly |
| GUI smoke | Start the app, drop a file with UI Automation (pywinauto), assert a window title and an output file | Windows runner |
| Android | Instrumented tests on an emulator (correctness only; emulators say nothing about speed) | android job |

Future transcription tests will use a **tiny** model so they are fast; quality is measured separately on the eval set with the real models.

## Performance tests

- **Budgets** (from the feasibility study; each becomes a test once the relevant engine and UI exist): peak RAM under 400 MB for the Lite engine and under 1.3 GB for Whisper medium; start-up to window under 3 seconds; cancel within 1 second; live lag under 1.5 seconds on a mainstream machine.
- **Micro-benchmarks** (Google Benchmark) for pure functions, run on a normal CI runner and compared only against the previous run on the same runner.
- **Real-hardware speed** is planned to run on the self-hosted Celeron laptop. GitHub-hosted runners are too noisy and too fast to say anything about weak machines.
- **Security of the self-hosted runner:** it runs only on `workflow_dispatch` and on `main`. It must never run for pull requests, because a pull request can contain code that runs on your machine.

## Flaky tests

A test that fails once in 50 runs is a bug. The configured nightly `flaky-hunt` job repeats the suite 50 times once CI is running. Fix or delete a flaky test the same week; never add retries.
