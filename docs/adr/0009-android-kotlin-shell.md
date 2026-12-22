# ADR 0009: Android uses a Kotlin shell over the shared core

Status: proposed

## Context

Android is the majority of Egyptian devices, but the product only makes sense there after the Windows version proves demand.

## Decision

When the Android gates are met, build a Kotlin + Jetpack Compose app that calls the core through JNI over `core_c.h`, with Moonshine Voice for speech and the platform's MediaCodec for decoding.

## Consequences

Native fit for permissions, overlay and audio capture; reuses the tested core. Cost: a second UI codebase and a second language. Qt for Android was considered and rejected for phones.
