cmake_minimum_required(VERSION 3.24)
project(subscore_package_consumer LANGUAGES CXX)

# This is a separate project: no build-tree headers or static subscore target.
if(NOT EXISTS "${PACKAGE_ROOT}/include/core_c.h")
  message(FATAL_ERROR "Missing staged core_c.h")
endif()
add_library(staged_core SHARED IMPORTED)
if(WIN32)
  set(runtime_dir "${PACKAGE_ROOT}/bin")
  set_target_properties(staged_core PROPERTIES IMPORTED_IMPLIB "${PACKAGE_ROOT}/lib/subscore.lib")
  set(runtime "${runtime_dir}/subscore.dll")
else()
  set(runtime_dir "${PACKAGE_ROOT}/lib")
  set(runtime "${runtime_dir}/libsubscore.so")
endif()

set_target_properties(staged_core PROPERTIES IMPORTED_LOCATION "${runtime}")
add_executable(native_consumer main.cpp)
set_target_properties(native_consumer PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
target_include_directories(native_consumer PRIVATE "${PACKAGE_ROOT}/include")
target_link_libraries(native_consumer PRIVATE staged_core)

# Keep the Windows runtime beside the test executable so an earlier search
# directory cannot shadow it. Only the original payload goes into the archive.
if(WIN32)
  add_custom_command(TARGET native_consumer POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${runtime}" "$<TARGET_FILE_DIR:native_consumer>"
    VERBATIM)
endif()

enable_testing()
add_test(NAME staged_abi_version COMMAND native_consumer)
set_tests_properties(staged_abi_version PROPERTIES REQUIRED_FILES "${runtime}")
if(NOT WIN32)
  set_tests_properties(staged_abi_version PROPERTIES
    ENVIRONMENT_MODIFICATION "LD_LIBRARY_PATH=path_list_prepend:${runtime_dir}")
endif()
