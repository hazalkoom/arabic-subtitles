# Portable probe helpers and the module boundary always build so Linux CI can test conversions,
# bounded parsing, validation, exception containment and publish-on-success.
add_library(subs_platform_win STATIC probe_math.cpp probe_boundary.cpp device_probe.cpp)
target_include_directories(subs_platform_win PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(subs_platform_win PUBLIC subs_core)
subs_apply_flags(subs_platform_win)

# The real Windows probes, DXGI and the executable exist only on Windows.
if(WIN32)
  target_sources(subs_platform_win PRIVATE
    probe_cpu.cpp
    probe_disk.cpp
    probe_error.cpp
    probe_gpu.cpp
    probe_memory.cpp
    probe_os.cpp
    probe_power.cpp)
  target_compile_definitions(subs_platform_win PRIVATE NOMINMAX)
  target_link_libraries(subs_platform_win PUBLIC dxgi)

  add_executable(subs_probe main.cpp)
  target_link_libraries(subs_probe PRIVATE subs_platform_win)
  target_compile_definitions(subs_probe PRIVATE NOMINMAX)
  subs_apply_flags(subs_probe)
endif()
