# Using the core from other languages

There is **one** way in: the C interface in `src/core/core_c.h`. Everything crosses it as UTF-8 JSON in a caller-supplied buffer.

## Contract

- `int subs_abi_version(void)` returns the interface version (`SUBS_ABI_VERSION`).
- `int subs_plan(const char* device_json, char* out, int out_cap)`
- `int subs_pack_windows(const char* segments_json, char* out, int out_cap)`
- Return `>= 0`: bytes written, not counting the NUL. Return `< 0`: `-1` bad input, `-2` buffer too small, `-3` internal error.
- No exceptions, no ownership transfer, no C++ types cross the boundary. Use a 64 KB output buffer.
- Changing the shape of an existing JSON message means bumping `SUBS_ABI_VERSION` and updating this page and the tests in `tests/abi/`.

## Python (used by the tools and tested in CI)

```python
import ctypes, json
lib = ctypes.CDLL("libsubscore.so")          # subscore.dll on Windows
lib.subs_plan.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_int]
lib.subs_plan.restype = ctypes.c_int
buf = ctypes.create_string_buffer(65536)
n = lib.subs_plan(json.dumps({"isa": "sse42", "physical_cores": 2, "ram_mb": 3800}).encode(), buf, 65536)
plan = json.loads(buf.raw[:n].decode("utf-8"))   # {"tier": "T0 Legacy", ...}
```

The full test is `tests/abi/test_abi.py`; it runs in CI against the freshly built library.

## Kotlin on Android (design, not built yet)

A thin JNI layer (`android/app/src/main/cpp/bridge.cpp`) declares `external fun plan(deviceJson: String): String` and calls `subs_plan` with a 64 KB stack buffer, converting a negative return into a Kotlin exception at the Kotlin edge. Kotlin parses the JSON with `kotlinx.serialization`. The core is compiled by the Android NDK from the same `CMakeLists.txt`.

## C++ inside the repo

C++ code in `ui`, `worker` and `platform_win` includes core headers directly and uses the typed API (`choose_plan`, `pack_windows`). The C interface exists for other languages; it is not a layer to route C++ through.

## Adding a function

1. Write the typed C++ function and its unit tests first.
2. Add the JSON shape to `core_c.h`'s comment.
3. Implement it in `core_c.cpp` with validation of every input.
4. Add a C++ test (`test_core_c.cpp`), a robustness case, and a Python case.
5. Update this page.
