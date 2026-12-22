# M0 Windows Device Probe Implementation Plan and Record

> Historical record of the Windows probe increment. Current repository instructions are in AGENTS.md.

**Goal:** Implement the first unfinished M0 increment: Windows hardware to DeviceInfo to planner tier.

**Architecture:** Windows readers remain in src/platform_win; portable conversions and the exception
boundary are tested on Linux. The core planner, thresholds, C interface and dependencies are unchanged.

**Tech stack:** C++17, Windows SDK, existing GoogleTest 1.17.0 and nlohmann/json 3.12.0, pinned tools.

**Spec:** Technical-Plan.md F9 and execution-order item 3; docs/index.md M0.

## Constraints

- No Git initialization, worktrees, commits or PRs, per explicit user instruction.
- Preserve unrelated files and keep local backups outside the project.
- Functions: 20 lines, 4 parameters, complexity 8. Source files 300 lines; test files 400.
- No dependency, licence, C ABI, protocol, journal or planner threshold changes.
- GPU classification is a heuristic; vulkan_ok stays false until a real smoke test exists.
- User approved temporary verification downloads after the initial offline checks.

## Implementation and review

- [x] Identify M0 before M1; read the architecture and plan.
- [x] Tests first: standalone compiles failed on missing probe/boundary headers, then passed
      against the real implementation.
- [x] Add portable saturating conversions, bounded processor parsing and GPU heuristic.
- [x] Add Windows readers and diagnostic executable with an explicit disk directory.
- [x] Add the injected-reader boundary: empty/NUL validation, failure atomicity, exception
      conversion and containment of throwing log sinks, with stable events and no paths in logs.
- [x] Wire portable and Windows-only GoogleTest tests into CMake.
- [x] Independent OpenCode review; fix exception containment, path validation, SDK types and
      executable documentation. Reject suggestions to weaken power/RAM validation.
- [x] Apply pinned formatting and fix static-analysis findings without suppressions.
- [x] Fix existing GCC 16 ignored-result error by asserting the logger's parsed JSON is an object.
- [x] Make Windows path tests read-only; no fixed temporary file is overwritten or deleted.
- [x] Second independent review: no actionable defects in the corrected boundary/parser/build/tests.
- [x] Update README, module README, changelog and milestone status.

Multiple increments exceed the 400-line PR limit in aggregate. If Git is later authorized, split
portable logic/boundary and Windows integration into focused PRs.

## Verification evidence: December 16, 2026

Tools came from tools/requirements.txt in a temporary environment. The host needed a matching
GCC 16 UBSan runtime in its local ASan cache. These paths were specific to that machine.

- [x] Local tools/check.sh returned exit 0.
- [x] Formatting, lizard limits, module boundaries and file sizes pass.
- [x] Tooling: 23 passed.
- [x] Development: 100% tests passed out of 77; includes five Python ABI tests.
- [x] Core clang-tidy passes.
- [x] ASan/UBSan: 100% tests passed out of 76.
- [x] Script ends with All checks passed.
- [x] Additional clang-tidy on probe_math.cpp, probe_boundary.cpp, device_probe.cpp: exit 0.
- [x] Final Windows sources link with cached MinGW 15.2.1, warnings as errors, -municode -ldxgi.
      Output: diagnostic executable, PE32+ x86-64.
- [x] Windows smoke/error tests and new portable tests compile with MinGW against real pinned
      GoogleTest headers, warnings as errors; no fake test stubs.

Earlier failures (missing tools, GCC logger assertion and missing UBSan runtime) were resolved
before the final full check passed. Project dependency versions and licence files were not changed.

## Remaining work and blockers

- [ ] Build and run with MSVC: no Windows host/MSVC in this environment.
- [ ] Run Windows smoke/error tests and subs_probe on real target machines.
- [ ] Validate DXGI classification; implement the Vulkan smoke test.
- [ ] Complete first-run calibration once a real clip and engine are available.
- [ ] GitHub CI/rulesets and PR gate: pending at the time of this record.

M0 remains incomplete until real-device acceptance criteria pass. M1 remains next; engine bake-off
requires real clips/devices, model/licence choices and engine integration.
