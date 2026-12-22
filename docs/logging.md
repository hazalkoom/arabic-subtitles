# Structured logging

One JSON object per line (JSON Lines), UTF-8. The same field names are used by C++, Python and Kotlin so logs from every part of the system can be read together.

## Record shape

```json
{"ts_ms":1765730000123,"level":"info","component":"worker","event":"worker_loaded","job_id":"job-42","load_ms":2100,"gpu":false}
```

| Field | Meaning |
|---|---|
| `ts_ms` | Unix time, milliseconds |
| `level` | `trace`, `debug`, `info`, `warn`, `error` |
| `component` | The module: `planner`, `pipeline`, `worker`, `capture`, `ui`, `models` |
| `event` | A **stable snake_case id**, never a sentence. Searching for `event == "gpu_smoke_failed"` must keep working for years |
| `job_id` | Present inside a job; ties the app's and the worker's lines together |
| other keys | Numbers, booleans and short strings: `duration_ms`, `window_index`, `error_code`, `tier` |

## Rules

1. **No transcript text, no file names, no paths, no user names** at `info` or below. They are private. At `debug`, file names are replaced by a short hash.
2. Every error log carries `error_code` (from `ErrorCode`) and, if known, the failing `component`.
3. Log **events and outcomes**, not narration: `window_done` with `duration_ms`, not "finished processing the window".
4. Never log in a hot loop at `info`. Per-window records are `debug`.
5. Logging must never throw or block for long. The sink is called under a mutex; keep sinks fast.

## Where logs go

| Process | Sink |
|---|---|
| App and worker | A rotating file in the user's local app-data folder: 5 MB, 3 files. Each process writes its own file; both carry `job_id` |
| Tests | An in-memory vector (`set_sink`) |
| Diagnostics | The last 200 lines plus device info are copied to the clipboard by "Copy diagnostics". Nothing is sent anywhere |

## Other languages

- **Python:** `logging` with a JSON formatter producing the same keys.
- **Kotlin:** a Timber tree that writes the same JSON lines.
- Field names and event ids are defined once, in this file.

## Levels in practice

`error`: the user's job failed or an engine died. `warn`: something degraded but continued (GPU smoke test failed, fell back to CPU). `info`: lifecycle events (job started, worker loaded, job finished). `debug`: per-window detail. `trace`: off in releases.
