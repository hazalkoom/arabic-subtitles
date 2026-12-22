# src/core

Pure C++17 logic. No Qt, no Windows headers, no engine headers (enforced by `tools/check_layers.py`).

| File | Purpose |
|---|---|
| `status.hpp` | `Status` and `ErrorCode`: how every function reports failure |
| `planner.hpp/.cpp` | `choose_plan`, `apply_calibration`: machine to tier to engine plan |
| `window_pack.hpp/.cpp` | `pack_windows`: merge speech segments into windows, with a time map back |
| `isa_detect.hpp` | `detect_isa`: which SIMD level the CPU and OS allow |
| `engine.hpp` | `IAsrEngine` and `EngineCaps`: the interface every speech engine implements |
| `log.hpp/.cpp` | Structured JSON-lines logging |
| `core_c.h/.cpp` | The C interface used by Python, Kotlin and tests |

Test it: `ctest --preset dev`. Read it: `docs/how-the-code-works.md`.
