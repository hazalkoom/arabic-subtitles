# ADR 0005: Build ggml with runtime CPU variants and backends as DLLs

Status: accepted

## Context

A build with AVX2 enabled crashes on Celeron N4020 and N5100 (SSE4.2 only). Configuring whisper.cpp v1.9.6 showed that a default portable build compiles with AVX2 on.

## Decision

Use `GGML_NATIVE=OFF`, `GGML_BACKEND_DL=ON`, `GGML_CPU_ALL_VARIANTS=ON`, `BUILD_SHARED_LIBS=ON`, and no `/arch` flag on any target. Vulkan is its own DLL, loaded only after a smoke test passes.

## Consequences

One build runs on every x86-64 CPU and picks the fastest variant. Cost: about 14 extra DLLs (around 20 MB, estimated) and a call to `ggml_backend_load_all()` at worker start.
