# How the code works: a guided tour

This page walks through the code that exists today, in the order data flows. Read it next to the files. Each section says what the code does, why it is written that way, and a worked example.

## 1. `planner.hpp` and `planner.cpp`: deciding what a machine can do

**Problem.** A Celeron laptop with 4 GB of RAM and a gaming PC need different engines. If we give the laptop the big model, it grinds for hours.

**Idea.** A pure function: `choose_plan(DeviceInfo) -> Plan`. `DeviceInfo` is a plain struct (CPU level, cores, RAM, GPU, Windows build). The function has no side effects, so it is unit tested with 11 simulated machine profiles in `tests/unit/test_planner.cpp`.

**Flow.**

1. `floor_violation` rejects machines below the hard floor (x64, Windows build 17763, 3500 MiB RAM, 1500 MiB available disk).
2. `classify` checks strongest first. T3 needs a working discrete Vulkan GPU with 2000 MiB VRAM and 7000 MiB RAM, or AVX2 with eight cores and 15000 MiB RAM. T2 needs AVX2 and 7000 MiB with six cores, or four with working integrated Vulkan graphics. T1 needs AVX2 and two cores. Other supported devices get T0.
3. `plan_file` chooses Moonshine Tiny for T0 and Whisper medium for T1 and CPU-only T2/T3. Synthetic Vulkan cases can select turbo, or large on a T3 discrete adapter with at least 4000 MiB VRAM. The actual Windows probe keeps Vulkan disabled.
4. `plan_live` decides whether live captions are offered. Legacy machines only after calibration proves they keep up.
5. `apply_power_policy` sets threads (cores minus one from 4 cores up) and eco priority. Battery power halves the thread budget, with a minimum of one.

**Example.** A Celeron N4020 (SSE4.2, 2 cores, 3,800 MiB, no GPU): `has_avx2` is false, so `classify` returns T0. `plan_legacy` returns Moonshine as the default and Whisper small with **q4_0** as an overnight option. This is a recommendation, not measured throughput.

**Calibration.** `apply_calibration` takes measured speeds and corrects the first guess. A measured default below 0.25× steps down one model unless it is already Lite. The heavier model becomes the overnight option. Measured live speed must reach 2×. Apply each measurement to a fresh plan; the [diagnostic](../src/platform_win/README.md) can read a [calibration record](calibration.md) with `--calibration`. The pure `parse_calibration_record` extracts planner speeds without executing command metadata.

## 2. `window_pack.cpp`: fewer, fuller calls

**Problem.** Whisper encodes a padded 30-second window every call, even for a 3-second sentence. One call per sentence wastes most of the work.

**Idea.** Merge neighbouring speech segments into windows of up to 28 seconds and clip long pauses to 400 ms, while remembering where every piece came from so subtitle times can be mapped back.

**Flow.** `ordered` rejects negative, reversed or overlapping intervals. `pack_windows` splits nonempty intervals in place as it walks the input, never adding more than the remaining duration. `place` checks the `clipped_gap` and piece against remaining capacity before calling `append_piece`. A new window starts with zero gap. Invalid input and silence both produce an empty vector in C++; the JSON interface reports invalid input separately.

**Example.** Two 5-second segments, the second starting at 65 s:

```text
source:   0-5 s speech ......60 s silence...... 65-70 s speech
window:   [0-5 s][0.4 s gap][5.4-10.4 s]          duration 10.4 s
to_source(5.2 s)  -> 5.0 s   (inside the clipped pause: end of the first segment)
to_source(5.5 s)  -> 65.1 s  (100 ms into the second segment)
```

In the tests, 100 three-second sentences become 13 windows instead of 100 calls.

## 3. `isa_detect.hpp`: which instructions may we use?

**Problem.** A CPU can advertise AVX but the operating system may not have enabled the wider registers; using AVX then crashes.

**Idea.** Ask the CPU (CPUID) and the OS (XGETBV). Only trust AVX when both agree.

**Flow.** `cpu_reports_avx_and_osxsave` reads CPUID leaf 1. Only if the OS-XSAVE bit is set is it legal to call `xgetbv0`, which reports which register states the OS saves. `os_supports_avx` checks bits 1 and 2 (SSE and AVX state). `wide_isa` then reads leaf 7 for AVX2 and AVX-512, requiring the extra ZMM state bits for AVX-512. The test compares the result with `/proc/cpuinfo` on Linux. The diagnostic reports native x64 separately. ISA code 0 is a fallback and does not prove SSE4.2 support.

## 4. `log.cpp`: structured logging

`make_record` builds ordered JSON and keeps the first value for each repaired key. `write` filters by level and rejects recursive writes. `deliver` serializes callbacks and snapshots the sink and optional job ID under a separate configuration lock. A callback may change the next sink. Delivery errors increment `dropped_records()` without escaping into the caller. See [logging](logging.md) for privacy rules and callback lifetime.

## 5. `core_c.cpp`: the door for other languages

The two data calls use JSON text and a caller-owned output buffer; `subs_abi_version` returns an integer. `run_json_call` is the single place that parses, calls, and turns every exception into a return code, because an exception crossing a C boundary is undefined behaviour. The parser constructs the JSON object first. Packing then validates integer types, range, count, ordering and window bounds before generating pieces, so a hostile `{"segments":[[0,9e18]]}` is rejected instead of looping for hours. `tests/unit/test_core_c_robustness.cpp` throws 10,000 mutated inputs at it under the sanitizers.

## 6. `engine.hpp`: the contract for speech engines

Only the contract and a test mock exist. It defines `IAsrEngine` and `EngineCaps`. The flags in `EngineCaps` (`pads_input`, `word_times`, `confidence`) let the rest of the code adapt to an engine without `if (engine == ...)` branches.
