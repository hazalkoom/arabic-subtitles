# Security model

## What we protect

The user's private media and transcripts (they never leave the machine), the integrity of what they run, and the machine itself.

## Attack surface

| Surface | Threat | Mitigation |
|---|---|---|
| **Media files** (decoded by FFmpeg) | A crafted file exploits a decoder bug | FFmpeg runs as a **separate process** with a pinned, updated LGPL build; the app never links it; decode time and output size are capped |
| **Model files** | A tampered or malformed model | Download over HTTPS only; sha256 pinned in a manifest inside the signed app; verify before loading; whisper.cpp pinned at 1.9.4 or newer, which fixed memory-safety bugs on malformed model files |
| **Worker protocol** (JSON lines) | Malformed or oversized messages | Bounded line length, strict schema, validate every field (see `core_c.cpp`), fuzzed nightly |
| **C interface** | Hostile JSON causing huge allocations or loops | Hard limits on counts and ranges, return codes not exceptions, robustness tests and fuzzing under ASan/UBSan |
| **Downloads** | A man-in-the-middle swaps a file | HTTPS plus hash check; no execution of downloaded code, only model data |
| **Installer and updates** | A fake installer | Code signing, `SHA256SUMS`, signed tags, build-provenance attestation; updates arrive through winget or the Store, not a custom updater |
| **Supply chain** | A poisoned dependency or action | Pinned versions, actions pinned by SHA, Dependabot, dependency review, SBOM per release, licence gate |
| **Logs and diagnostics** | Leaking private content | No transcript text or file names at info level; diagnostics are copy-to-clipboard only, nothing is sent |
| **The CI** | A pull request runs code on your machine | Self-hosted runners never run on pull requests; read-only tokens; no secrets in PR workflows |

## Hardening flags (Windows release builds)

`/GS` (stack protection), `/guard:cf` (control-flow guard), `/DYNAMICBASE`, `/HIGHENTROPYVA`, `/NXCOMPAT`, `/CETCOMPAT`; the worker runs with the app's privileges only, never elevated. Android: `targetSdk` current, no cleartext traffic, R8, minimal permissions (the overlay and capture permissions only in the live-caption feature, requested at the moment of use).

## Not in scope

Defending against an attacker who already controls the user's machine, and DRM circumvention: audio from apps that block capture stays uncapturable.

## Privacy stance

No telemetry, no accounts, no network use except explicit model downloads. A privacy statement ships in the README and the app.
