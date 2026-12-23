# Changelog

All notable changes are listed here, newest first. The release workflow also generates notes from commit titles; this file is the human-edited summary. Format: Keep a Changelog; versions follow Semantic Versioning.

## [Unreleased]

### Added

- Core library: device planner with tier rules and calibration step-down, window packer, structured JSON logging, engine interface, C interface for other languages.
- Windows M0 device probe and subs_probe diagnostic CLI: OS, CPU, physical cores, RAM, caller-available disk space, DXGI adapters and power status. Validates paths, preserves output on failure and contains exceptions and logging failures. Portable tests pass on Linux including ASan/UBSan; the final Windows code and tests cross-compile with MinGW. MSVC and real Windows runs remain unverified; GPU classification is a heuristic and Vulkan stays disabled until a smoke test exists.
- Tooling: size and complexity limits, module-boundary and file-size checks, Conventional Commit check.
- Calibration harness with separate file and live model inputs and explicit simulation labels.
- CI runs calibration tests, exercises the Windows probe and checks the merge decision against failed and missing jobs.
- CI/CD: pull-request pipeline with a gate job, nightly checks, release workflow with checksums, SBOM and provenance, CodeQL, docs, CI image.

### Fixed

- Reject malformed numbers before conversion and unordered speech before splitting. Pack directly into windows without an intermediate list or overflowing the final timestamp.
- Contain failed and recursive log delivery, preserve callback state and encode fields as valid JSON.
- Logging concurrency test now checks the parsed JSON object, avoiding an ignored-result error with GCC 16 while strengthening its assertion.
