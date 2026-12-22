# ADR 0001: A pure C++17 core shared by every platform

Status: accepted

## Context

The speech libraries we depend on (whisper.cpp, ggml, Moonshine's runtime, ONNX Runtime) are C or C++. The product targets Windows first and Android later, and must run on weak hardware.

## Decision

All logic lives in `src/core`, written in C++17 with no Qt, Windows, JNI or engine headers. Platform shells are thin. `tools/check_layers.py` enforces the boundary.

## Consequences

One implementation to test and reason about; the core compiles for Android and in a Linux container. Cost: UI and platform code are written separately for each shell, and the team needs C++ skills. Rust was considered: stronger memory safety, but every engine library would sit behind FFI and the team's existing skill is C and C++.
