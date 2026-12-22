/* core_c.h - the stable C interface to the core library.
 *
 * This is the ONLY way other languages call the core (Python tools, Kotlin/JNI on Android, tests).
 * Rules: UTF-8 JSON in, UTF-8 JSON out, written into a caller-supplied buffer. No C++ types, no ownership
 * transfer, no exceptions cross this boundary. Return value >= 0 is the number of bytes written (not
 * counting the terminating NUL); a negative value is one of the SUBS_ERR_* codes. Bump SUBS_ABI_VERSION
 * whenever the JSON shape of an existing function changes. Documented in docs/bindings.md.
 */
#ifndef SUBS_CORE_C_H
#define SUBS_CORE_C_H

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32)
#define SUBS_API __declspec(dllexport)
#else
#define SUBS_API __attribute__((visibility("default")))
#endif

#define SUBS_ABI_VERSION 1

enum { SUBS_ERR_BAD_INPUT = -1, SUBS_ERR_BUFFER_TOO_SMALL = -2, SUBS_ERR_INTERNAL = -3 };

SUBS_API int subs_abi_version(void);

/* device_json: {"x64":true,"os_build":19045,"isa":"sse42|avx|avx2|avx512","physical_cores":4,"ram_mb":8000,
 *               "disk_free_mb":20000,"gpu":"none|integrated|discrete","vulkan_ok":false,"vram_mb":0,
 *               "on_battery":false}  (every key optional; missing keys take the DeviceInfo defaults)
 * out: the Plan as JSON (tier, reason, file, live, threads, eco_priority, warnings). */
SUBS_API int subs_plan(const char* device_json, char* out, int out_cap);

/* segments_json: {"segments":[[start_ms,end_ms],...],"max_window_ms":28000}  (max_window_ms optional)
 * out: {"windows":[{"duration_ms":N,"parts":[{"src_start_ms":..,"src_end_ms":..,"win_offset_ms":..}]}]} */
SUBS_API int subs_pack_windows(const char* segments_json, char* out, int out_cap);

#ifdef __cplusplus
}
#endif
#endif /* SUBS_CORE_C_H */
