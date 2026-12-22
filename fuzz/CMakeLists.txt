# Only configured with -DSUBS_BUILD_FUZZ=ON and a clang compiler (libFuzzer ships with clang).
# Guide mutation through the code under test, including branches outside the harness.
target_compile_options(subs_core_objs PRIVATE -fsanitize=fuzzer-no-link)
add_executable(fuzz_core_c fuzz_core_c.cpp)
target_link_libraries(fuzz_core_c PRIVATE subs_core)
target_compile_options(fuzz_core_c PRIVATE -fsanitize=fuzzer,address,undefined -g -O1)
target_link_options(fuzz_core_c PRIVATE -fsanitize=fuzzer,address,undefined)
