# Using the core from other languages

There is **one** way in: the C interface in `src/core/core_c.h`. The two data functions accept NUL-terminated UTF-8 JSON and write a NUL-terminated response into a caller-supplied buffer.

## Contract

- `int subs_abi_version(void)` returns the interface version (`SUBS_ABI_VERSION`).
- `int subs_plan(const char* device_json, char* out, int out_cap)`
- `int subs_pack_windows(const char* segments_json, char* out, int out_cap)`
- Return `>= 0`: bytes written, not counting the NUL. Return `< 0`: `-1` bad input, `-2` buffer too small, `-3` internal error.
- No exceptions, no ownership transfer, no C++ types cross the boundary. Start with a 64 KB output buffer and retry with more space on `-2`.
- Changing the shape of an existing JSON message means bumping `SUBS_ABI_VERSION` and updating this page and the tests in `tests/abi/`.

## Input limits

Device counts, build numbers and memory sizes must be nonnegative JSON integers up to 2147483647.
For packing, supply at most 200000 ordered, non-overlapping pairs of integer milliseconds in the range
0 through 172800000 (48 hours). End may equal start; empty intervals contribute no speech. Adjacent
intervals are valid. The optional window limit is an integer from 1000 through 30000 ms, default 28000.
Invalid values return `-1` before packing. The version 1 message shapes are unchanged.

## Python (tested in CI)

Run this example from an unpacked native archive with a matching x64 Python interpreter.

```python
import ctypes, json, sys
from pathlib import Path

library = "bin/subscore.dll" if sys.platform == "win32" else "lib/libsubscore.so"
lib = ctypes.CDLL(str(Path(library).resolve(strict=True)))
lib.subs_plan.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_int]
lib.subs_plan.restype = ctypes.c_int
buf = ctypes.create_string_buffer(65536)
n = lib.subs_plan(json.dumps({"isa": "sse42", "physical_cores": 2, "ram_mb": 3800}).encode(), buf, 65536)
if n < 0:
    raise ValueError(f"subs_plan failed: {n}")
plan = json.loads(buf.raw[:n].decode("utf-8"))   # {"tier": "T0 Legacy", ...}
```

In the source tree, CTest sets `SUBSCORE_LIB` to the fresh build for `tests/abi/test_abi.py`. Direct pytest runs skip these tests when the variable is absent. The packager invokes pytest directly with the absolute staged library path because CTest would select the build tree again. Native header and import-library consumption remain untested.

## Kotlin on Android (design, not built yet)

A thin JNI layer (`android/app/src/main/cpp/bridge.cpp`) declares `external fun plan(deviceJson: String): String` and calls `subs_plan` with a 64 KB stack buffer, converting a negative return into a Kotlin exception at the Kotlin edge. Kotlin parses the JSON with `kotlinx.serialization`. The core is compiled by the Android NDK from the same `CMakeLists.txt`.

## C++ inside the repo

The Windows diagnostic calls `choose_plan` through a C++ header. Future C++ UI and worker code should also use the typed API. The C interface exists for other languages; it is not a layer to route C++ through.

## Adding a function

1. Write the typed C++ function and its unit tests first.
2. Add the JSON shape to `core_c.h`'s comment.
3. Implement it in `core_c.cpp` with validation of every input.
4. Add a C++ test (`test_core_c.cpp`), a robustness case, and a Python case.
5. Update this page.
