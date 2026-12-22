# ADR 0003: One C interface with JSON in and JSON out for all languages

Status: accepted

## Context

Python tools, Kotlin on Android and tests all need the core. Binding C++ classes per language is fragile.

## Decision

Expose `core_c.h`: a handful of functions taking UTF-8 JSON and writing JSON into a caller buffer, returning a size or a negative error code. No C++ types or exceptions cross it. `SUBS_ABI_VERSION` is bumped on any shape change.

## Consequences

A tiny, stable, language-neutral surface that is easy to fuzz and to test from Python. Cost: JSON marshalling overhead (irrelevant at our call rates) and hand-written conversion code. C++ code inside the repo uses the typed API directly.
