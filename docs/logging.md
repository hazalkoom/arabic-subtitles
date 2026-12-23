# Structured logging

One JSON object per line (JSON Lines), UTF-8. The C++ core implements this format. Python and Kotlin integrations are planned. The example illustrates a future worker event.

## Record shape

```json
{"ts_ms":1765730000123,"level":"info","component":"worker","event":"worker_loaded","job_id":"job-42","load_ms":2100,"gpu":false}
```

| Field | Meaning |
| --- | --- |
| `ts_ms` | Unix time, milliseconds |
| `level` | `trace`, `debug`, `info`, `warn`, `error` |
| `component` | The module: `planner`, `pipeline`, `worker`, `capture`, `ui`, `models` |
| `event` | A **stable snake_case id**, never a sentence. Searching for `event == "gpu_smoke_failed"` must keep working for years |
| `job_id` | Present inside a job; ties the app's and the worker's lines together |
| other keys | Numbers, booleans and short strings: `duration_ms`, `window_index`, `error_code`, `tier` |

## Rules

1. **No transcript text, no file names, no paths, no user names** at `info` or below. They are private. Callers must omit them. The logger neither detects sensitive fields nor hashes file names.
2. Every error log carries `error_code` (from `ErrorCode`) and, if known, the failing `component`.
3. Log **events and outcomes**, not narration: `window_done` with `duration_ms`, not "finished processing the window".
4. Never log in a hot loop at `info`. Per-window records are `debug`.
5. Keep sinks fast. Delivery is serialized. A callback can replace the sink or job ID for subsequent records. Never wait for another writer inside a callback. Replacing a sink does not wait for in-flight delivery; capture owned state.

## Failure behavior

`write` and its severity wrappers never throw. A callback exception, formatting failure, failed stderr write or recursive emission increments `dropped_records()`. Filtered records do not count. Subsequent writes are still attempted. Constructing arguments before entry, configuring the logger and calling pure formatting helpers can still throw.

Reserved metadata cannot be overridden. The first occurrence of an ordinary key wins, after UTF-8 repair. Null keys are skipped, null component/event names become empty strings and invalid levels format as `unknown`. Nonfinite numbers become JSON null; malformed UTF-8 is replaced with U+FFFD. Finite doubles use the JSON library's round-trip formatting.

## Where logs go

The current default is stderr. Rotating files and clipboard diagnostics are planned.

| Process | Sink |
| --- | --- |
| Future app and worker | A rotating file in the user's local app-data folder: 5 MB, 3 files. Each process writes its own file; both carry `job_id` |
| Tests | An in-memory vector (`set_sink`) |
| Future diagnostics | The last 200 lines plus device info are copied to the clipboard by "Copy diagnostics". Nothing is sent anywhere |

## Other languages (planned)

- **Python:** `logging` with a JSON formatter producing the same keys.
- **Kotlin:** a Timber tree that writes the same JSON lines.
- Field names and event ids are defined once, in this file.

## Levels in practice

`error`: the user's job failed or an engine died. `warn`: something degraded but continued (GPU smoke test failed, fell back to CPU). `info`: lifecycle events (job started, worker loaded, job finished). `debug`: per-window detail. `trace`: most verbose. The initial minimum level is `info`; callers may change it.
