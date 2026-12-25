# Changelog

All notable changes are listed here, newest first. The draft release workflow also requests generated notes; this file is the human-edited summary. Format: Keep a Changelog; versions follow Semantic Versioning.

## [Unreleased]

### Added

- The Fedora desktop demo now has a separate acceptance track from hardware certification.
- Windows `subs_probe` accepts `--calibration record.json` to compare initial and adjusted plans without disclosing command metadata.
- Linux and Windows packaging builds and runs a C++17 client against the staged header and shared library before creating an archive.
- Core library: device planner with tier rules and calibration step-down, window packer, structured JSON logging, engine interface, C interface for other languages.
- Windows M0 device probe and subs_probe diagnostic CLI: OS, native x64 status, CPU, physical cores, RAM, caller-available disk space, DXGI adapters and power status. Reports the initial file engine and GPU decision. Validates paths, preserves output on failure and contains exceptions and logging failures. Portable tests pass on Linux including ASan/UBSan; the final Windows code and tests cross-compile with MinGW. Hosted MSVC tests and a diagnostic smoke check passed (see [dated evidence](docs/m0-acceptance.md)); physical target PCs remain unverified; GPU classification is a heuristic and Vulkan stays disabled until a smoke test exists.
- Tooling: size and complexity limits, module-boundary and file-size checks, Conventional Commit check.
- Calibration harness with separate file and live model inputs and explicit simulation labels. Both templates are checked before launch. Invalid timing limits and truncated PCM are rejected, and substituted paths remain literal. Each repetition gets a fresh output path. The harness rejects invalid elapsed times and keeps full precision near planner thresholds.
- CI runs calibration tests, exercises the Windows probe and checks the merge decision against failed and missing jobs.
- Regression tests at the exact RAM, disk, file speed and live speed boundaries.
- CI/CD: staged Linux and Windows library tests, nightly sanitizers and fuzzing, CodeQL, dependency checks, documentation and development image validation. The tag workflow prepares draft core releases with checksums, source inventory and provenance.
- Contributor guidance, review ownership, PR checklist and bug, device and feature forms.

### Fixed

- Reject malformed numbers before conversion and unordered speech before splitting. Pack directly into windows without an intermediate list or overflowing the final timestamp.
- Contain failed and recursive log delivery, preserve callback state and encode fields as valid JSON. Keep the first value when repaired UTF-8 keys collide.
- Logging concurrency test now checks the parsed JSON object, avoiding an ignored-result error with GCC 16 while strengthening its assertion.
