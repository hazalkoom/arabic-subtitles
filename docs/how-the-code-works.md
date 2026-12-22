# How the code works: a guided tour

This page walks through the code that exists today, in the order data flows. Read it next to the files. Each section says what the code does, why it is written that way, and a worked example.

## 1. `planner.hpp` and `planner.cpp`: deciding what a machine can do

**Problem.** A Celeron laptop with 4 GB of RAM and a gaming PC need different engines. If we give the laptop the big model, it grinds for hours.

**Idea.** A pure function: `choose_plan(DeviceInfo) -> Plan`. `DeviceInfo` is a plain struct (CPU level, cores, RAM, GPU, Windows build). The function has no side effects, so it is unit tested with 11 real machines in `tests/unit/test_planner.cpp`.

**Flow.**

1. `floor_violation` rejects machines below the hard floor (Windows 10 1809, 64-bit, 4 GB, 1.5 GB disk).
2. `classify` assigns a tier by checking from strongest to weakest: `is_strong`, `is_standard`, then T1 if AVX2 with 2+ cores, else T0.
3. `plan_file` picks the engine for that tier. Legacy gets the small Moonshine model; basic gets Whisper medium on CPU; standard gets Whisper turbo on GPU when Vulkan works; strong gets large or turbo on a discrete GPU.
4. `plan_live` decides whether live captions are offered. Legacy machines only after calibration proves they keep up.
5. `apply_power_policy` sets threads (cores minus one from 4 cores up) and eco priority.

**Example.** A Celeron N4020 (SSE4.2, 2 cores, 3,800 MB): `has_avx2` is false, so `classify` returns T0. `plan_legacy` returns Moonshine as the default and Whisper small with **q4_0** as an overnight option. The q4_0 choice comes from `cpu_quant`: on CPUs without AVX2 one report measured q5_0 three to five times slower.

**Calibration.** `apply_calibration` takes measured speeds and corrects the first guess. If the default engine runs below 0.25x real time, `step_file_plan_down` moves down one model and keeps the heavy one as an overnight choice. This is why a wrong first guess is cheap.

*Known debt:* `planner.cpp` is 278 of 300 allowed lines. The next change to it should split it into `planner.cpp`, `calibration.cpp` and `names.cpp`.

## 2. `window_pack.cpp`: fewer, fuller calls

**Problem.** Whisper encodes a padded 30-second window every call, even for a 3-second sentence. One call per sentence wastes most of the work.

**Idea.** Merge neighbouring speech segments into windows of up to 28 seconds and clip long pauses to 400 ms, while remembering where every piece came from so subtitle times can be mapped back.

**Flow.** `split_long_segments` (safety net) then, for each piece, `clipped_gap` measures the pause, `fits` asks whether it still fits, `append_piece` records `{source start, source end, offset in window}`.

**Example.** Two 5-second segments, the second starting at 65 s:

```
source:   0-5 s speech ......60 s silence...... 65-70 s speech
window:   [0-5 s][0.4 s gap][5.4-10.4 s]          duration 10.4 s
to_source(5.2 s)  -> 5.0 s   (inside the clipped pause: end of the first segment)
to_source(5.5 s)  -> 65.1 s  (100 ms into the second segment)
```

In the tests, 100 three-second sentences become 13 windows instead of 100 calls.

## 3. `isa_detect.hpp`: which instructions may we use?

**Problem.** A CPU can advertise AVX but the operating system may not have enabled the wider registers; using AVX then crashes.

**Idea.** Ask the CPU (CPUID) and the OS (XGETBV). Only trust AVX when both agree.

**Flow.** `cpu_reports_avx_and_osxsave` reads CPUID leaf 1. Only if the OS-XSAVE bit is set is it legal to call `xgetbv0`, which reports which register states the OS saves. `os_supports_avx` checks bits 1 and 2 (SSE and AVX state). `wide_isa` then reads leaf 7 for AVX2 and AVX-512, requiring the extra ZMM state bits for AVX-512. The test compares the result with `/proc/cpuinfo` on Linux.

## 4. `log.cpp`: structured logging

One JSON object per line, UTF-8, no dependencies. `format_record` is pure (tested without I/O). `write` filters by level, formats, attaches the `job_id`, and hands the line to a sink under a mutex so lines never interleave (a four-thread test checks 800 lines). `json_escape` escapes only quotes, backslashes and control characters, so Arabic text stays readable. The rules for what may be logged are in `logging.md`.

## 5. `core_c.cpp`: the door for other languages

Every function takes JSON text and returns JSON text into the caller's buffer. `run_json_call` is the single place that parses, calls, and turns every exception into a return code, because an exception crossing a C boundary is undefined behaviour. Inputs are validated against hard limits (`kMaxMediaMs`, `kMaxSegments`, window bounds) before any loop runs, so a hostile `{"segments":[[0,9e18]]}` is rejected instead of looping for hours. `tests/unit/test_core_c_robustness.cpp` throws 10,000 mutated inputs at it under the sanitizers.

## 6. `engine.hpp`: the contract for speech engines

Not implemented yet beyond a test mock. It defines `IAsrEngine` and `EngineCaps`. The flags in `EngineCaps` (`pads_input`, `word_times`, `confidence`) let the rest of the code adapt to an engine without `if (engine == ...)` branches.
