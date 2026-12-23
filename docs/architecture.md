# Architecture

## The shape

Target architecture. The worker, UI, media pipeline and mobile shell are planned. The Windows probe supplies device data to the planner today. See the [roadmap](index.md) for the implemented subset.

```text
+---------------------------------------------------------------+
| SHELLS   Windows: Qt 6.8     Android (later): Kotlin + Compose |
+------------------------------+--------------------------------+
                               |  C++ calls (Windows) / core_c.h (everything else)
+------------------------------v--------------------------------+
| CORE (src/core, pure C++17)                                    |
|   planner      DeviceInfo -> Tier -> Plan; calibration         |
|   window_pack  speech segments -> windows + time map           |
|   log          structured JSON lines                           |
|   status       the one error type                              |
|   engine.hpp   the interface every speech engine implements    |
|   core_c       the stable C interface (JSON in, JSON out)      |
+------------------------------+--------------------------------+
                               |  IPC: JSON lines + PCM in a temp file
+------------------------------v--------------------------------+
| asr_worker (src/worker): the only code linking ggml/Moonshine  |
|   adapters: whisper.cpp | Moonshine Voice | (later) Nemotron    |
+---------------------------------------------------------------+
```

## Dependency rules

| Directory | May include | Must not include |
| --- | --- | --- |
| `src/core` | standard library, nlohmann/json | Qt, Windows, JNI, engine headers |
| `src/worker` | core, engine libraries | Qt, JNI |
| `src/platform_win` | core, Windows headers | Qt, engines |
| `src/ui` | core, Qt | Windows headers, engines |
| `src/app` | core, ui, platform_win | engines |

`tools/check_layers.py` checks direct include lines against forbidden header patterns. Review indirect dependencies separately. The point is that the core can be compiled for Android, tested on Linux and bound from Python, none of which is possible if it pulls in Qt or `windows.h`.

## What is coupled and what is not

**Deliberately coupled (cohesive, change together):** the planner and its tier tables; the window packer and its time map; the line builder and Arabic text rules.

**Deliberately decoupled (change independently):**

| Seam | Mechanism | What it buys |
| --- | --- | --- |
| Core and engines | `IAsrEngine` interface plus a separate worker process | Swap or drop an engine without touching the core; an engine crash cannot kill the app |
| Core and platforms | Core takes plain structs (`DeviceInfo`); platform code fills them | The planner is tested on any OS with no mocks |
| Core and other languages | `core_c.h`: JSON in, JSON out, return codes | One binding path for Python, Kotlin and C |
| App and logging backend | `log::set_sink` | Logs go to a file, a ring buffer or a test, with no change in callers |

## Data flow, file mode (planned)

1. Probe the machine, plan a tier, calibrate once.
2. Decode the media to 16 kHz mono PCM (streamed).
3. Find speech (VAD), then **pack** it into windows of up to 28 s (`window_pack`).
4. Send each window to the worker; get text back.
5. Guard (token cap, repetition), clean up, break into subtitle lines, write the SRT atomically.
6. Append every finished window to the journal so a crash resumes instead of restarting.

## Trade-offs we accepted

| Choice | We gain | We pay |
| --- | --- | --- |
| Pure C++ core with a C interface | One implementation for every platform and language | Writing JSON marshalling by hand; some boilerplate |
| Worker process per engine | Crash isolation, easy fallback to CPU or a smaller model | A second executable and an IPC protocol |
| 20-line function limit | Small, nameable, testable units | More functions; reviewers must read names carefully |
| Rebase PRs onto `main` | Linear history with each logical step retained | Commit IDs change during merge |
| No telemetry | Trust and privacy | Bugs are found from user-pasted diagnostics, not from dashboards |

See `adr/` for the full decisions.
