#include <core_c.h>

int main() {
    // Release builds disable assert; a mismatched SDK must still fail packaging.
    return subs_abi_version() == SUBS_ABI_VERSION ? 0 : 1;
}
