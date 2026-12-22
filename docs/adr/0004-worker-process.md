# ADR 0004: Speech engines run in a separate worker process

Status: accepted

## Context

Weak machines fail by running out of memory, crashing GPU drivers or hitting unsupported instructions. An in-process engine takes the whole app down.

## Decision

`asr_worker.exe` hosts the engines behind `IAsrEngine` and talks JSON lines over stdin and stdout; PCM goes through temp files. The app restarts it with a smaller model or on CPU when it dies.

## Consequences

Crashes become recoverable events. Cost: a second executable to sign and ship, and an IPC protocol to keep stable and fuzz.
