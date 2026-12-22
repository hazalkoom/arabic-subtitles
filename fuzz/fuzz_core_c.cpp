// libFuzzer target for the C interface: any byte string in, never a crash out.
// Build and run (needs clang): see the `fuzz` job in .github/workflows/nightly.yml.
#include <cstddef>
#include <cstdint>
#include <string>

#include "core_c.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    const std::string input(reinterpret_cast<const char*>(data), size);  // std::string adds the terminating NUL
    char out[4096];
    subs_plan(input.c_str(), out, sizeof out);
    subs_pack_windows(input.c_str(), out, sizeof out);
    return 0;
}
