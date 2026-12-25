# src/core

Pure C++17 logic. No Qt, no Windows headers, no engine headers (enforced by `tools/check_layers.py`).

| File | Purpose |
| --- | --- |
| `status.hpp` | `Status` and `ErrorCode`: typed module errors |
| `planner.hpp/.cpp` | `choose_plan`, `apply_calibration`: machine to tier to engine plan |
| `calibration_record.hpp/.cpp` | Validate bounded calibration JSON and extract planner speeds |
| `window_pack.hpp/.cpp` | `pack_windows`: merge speech segments into windows, with a time map back |
| `isa_detect.hpp` | `detect_isa`: which SIMD level the CPU and OS allow |
| `engine.hpp` | `IAsrEngine` and `EngineCaps`: the interface every speech engine implements |
| `log.hpp/.cpp` | Structured JSON-lines logging |
| `core_c.h/.cpp` | The C interface tested by Python; Kotlin is planned |

From the repository root run `bash tools/ci_build.sh dev`. See the [code tour](../../docs/how-the-code-works.md).
