cmake_minimum_required(VERSION 3.24)
project(arabic_subtitles LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)  # clang-tidy reads compile_commands.json

option(SUBS_BUILD_TESTS "Build the unit tests" ON)
option(SUBS_WARNINGS_AS_ERRORS "Treat warnings as errors (CI turns this on)" OFF)
option(SUBS_BUILD_FUZZ "Build the libFuzzer target (clang only)" OFF)
option(SUBS_COVERAGE "Instrument for gcov/gcovr coverage (Linux GCC or Clang)" OFF)
set(SUBS_SANITIZE "" CACHE STRING "Sanitizers for Linux/Clang builds, e.g. address,undefined or thread")

include(FetchContent)
FetchContent_Declare(json URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz)
FetchContent_MakeAvailable(json)

function(subs_apply_flags target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /utf-8 /permissive- $<$<BOOL:${SUBS_WARNINGS_AS_ERRORS}>:/WX>)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow
                           $<$<BOOL:${SUBS_WARNINGS_AS_ERRORS}>:-Werror>)
    if(SUBS_COVERAGE)
      target_compile_options(${target} PRIVATE --coverage -O0)
      # Concurrent logger tests write to the same coverage counters. Lost updates can give gcov negative hits.
      if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options(${target} PRIVATE -fprofile-update=atomic)
      endif()
      target_link_options(${target} PRIVATE --coverage)
    endif()
    if(SUBS_SANITIZE)
      target_compile_options(${target} PRIVATE -fsanitize=${SUBS_SANITIZE} -fno-omit-frame-pointer)
      target_link_options(${target} PRIVATE -fsanitize=${SUBS_SANITIZE})
    endif()
  endif()
endfunction()

# ---- core: pure C++17, no Qt, no Windows headers, no engine headers (checked by tools/check_layers.py) ----
add_library(subs_core_objs OBJECT
  src/core/planner.cpp
  src/core/calibration_record.cpp
  src/core/window_pack.cpp
  src/core/log.cpp
  src/core/core_c.cpp)
target_include_directories(subs_core_objs PUBLIC src/core)
target_link_libraries(subs_core_objs PUBLIC nlohmann_json::nlohmann_json)
set_target_properties(subs_core_objs PROPERTIES POSITION_INDEPENDENT_CODE ON CXX_VISIBILITY_PRESET hidden)
subs_apply_flags(subs_core_objs)

add_library(subs_core STATIC $<TARGET_OBJECTS:subs_core_objs>)
target_include_directories(subs_core PUBLIC src/core)
target_link_libraries(subs_core PUBLIC nlohmann_json::nlohmann_json)

# the shared library other languages load (Python ctypes, Kotlin JNI, ...)
add_library(subscore SHARED $<TARGET_OBJECTS:subs_core_objs>)
target_link_libraries(subscore PUBLIC nlohmann_json::nlohmann_json)
set_target_properties(subscore PROPERTIES CXX_VISIBILITY_PRESET hidden)
if(SUBS_SANITIZE AND NOT MSVC)
  target_link_options(subscore PRIVATE -fsanitize=${SUBS_SANITIZE})
endif()
if(SUBS_COVERAGE AND NOT MSVC)
  target_link_options(subscore PRIVATE --coverage)  # the objects are instrumented, so the .so needs gcov too
endif()

add_subdirectory(src/platform_win)

if(SUBS_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

if(SUBS_BUILD_FUZZ)
  add_subdirectory(fuzz)
endif()
