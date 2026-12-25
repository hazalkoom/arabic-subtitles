include(GoogleTest)
FetchContent_Declare(googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.tar.gz)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(unit_tests
  unit/test_planner.cpp
  unit/test_calibration_record.cpp
  unit/test_window_pack.cpp
  unit/test_isa.cpp
  unit/test_engine_iface.cpp
  unit/test_log.cpp
  unit/test_core_c.cpp
  unit/test_core_c_robustness.cpp
  unit/test_probe_math.cpp
  unit/test_probe_parser_edges.cpp
  unit/test_probe_boundary.cpp
  unit/test_device_probe_platform.cpp)
target_link_libraries(unit_tests PRIVATE subs_core subs_platform_win GTest::gtest_main)
subs_apply_flags(unit_tests)
if(WIN32)
  target_sources(unit_tests PRIVATE unit/test_device_probe_win.cpp unit/test_device_probe_win_errors.cpp)
endif()
gtest_discover_tests(unit_tests)

# The Python ABI test loads libsubscore into an unsanitized interpreter, which address and thread
# sanitizers refuse. It runs in the normal (non-sanitized) CI jobs instead.
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND AND NOT SUBS_SANITIZE MATCHES "address|thread")
  add_test(NAME abi_python COMMAND ${Python3_EXECUTABLE} -m pytest -q ${CMAKE_CURRENT_SOURCE_DIR}/abi
           WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(abi_python PROPERTIES ENVIRONMENT "SUBSCORE_LIB=$<TARGET_FILE:subscore>")
endif()
