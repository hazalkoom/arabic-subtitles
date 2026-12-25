# CI and delivery

## Pull requests and main

The [CI workflow](../.github/workflows/ci.yml) runs on pull requests, pushes to main, merge groups and manual dispatch. A PR title or description edit also starts CI. Jobs use hosted machines. The optional development image is not a prerequisite.

```text
changes  -> retained commit subjects on PRs, Android change detection -> Android when applicable
lint     -> formatting, complexity, layers, file sizes, tooling and calibration tests, PR title, workflow and shell lint
unit     -> Linux dev | release + package | ASan and UBSan
tidy     -> clang-tidy on the core
coverage -> native and ABI tests, gcovr (80% of core lines, excluding isa_detect.hpp)
windows  -> VS 2022 x64 Release, native tests, ABI, diagnostic, package
fuzz     -> 20-second C interface smoke test
     all -> ci-gate
```

The [gate](../tools/ci_gate.py) rejects failed, missing, cancelled and unexpected skipped jobs. Android must be skipped when the change detector returns false (currently there is no Android tree). The protected branch requires this one check from GitHub Actions on the current base. Inspect the separate workflow results before merging too:

- **CodeQL:** manual C++ build on Linux for pull requests targeting main, pushes to main and weekly analysis.
- **Dependency review:** checks dependency changes on PRs targeting main, with the failure threshold set to high.
- **Documentation:** on relevant changes, checks Markdown and local links, builds the core reference and checks the HTML index. Doxygen warnings are advisory; generation cannot establish API documentation completeness.
- **Development image:** on relevant changes, builds the Ubuntu image and exercises its tools and a small C++17 program as the development user with networking disabled during the smoke check. A separate container unpacks the checked-out revision and runs `bash tools/check.sh --fast`, including native and ABI tests. This step needs network access for CMake dependencies.

## Reproduce a failure

Start in a clean checkout with the [Linux environment](../README.md#build-and-test) active. Use a fresh build directory per compiler and preset. The build helper selects the active Python interpreter and runs native and ABI tests separately. Sanitized builds intentionally exclude the Python loader. Use a writable filesystem and keep Ninja on PATH. For a moved checkout or stale compiler paths, start a fresh build tree instead of editing the cache.

```bash
bash tools/check.sh --fast
bash tools/check.sh
bash tools/ci_build.sh release
python tools/package_core.py linux-x64
bash tools/ci_build.sh coverage
gcovr -r . --filter 'src/core/' --exclude 'src/core/isa_detect.hpp' --xml coverage.xml --print-summary --fail-under-line 80 build/coverage
bash tools/fuzz_smoke.sh 20
```

Fuzzing also needs Clang with libFuzzer and sanitizer runtimes. See the [Windows instructions](../src/platform_win/README.md) for MSVC, then run `python tools/package_core.py windows-x64`. Each package command requires a native x64 host, a clean destination name under `dist/` and a filesystem supporting hard links. Before archiving, pytest loads the staged shared library. A [separate C++17 project](../tests/package/CMakeLists.txt) then builds with Ninja on Linux or Visual Studio 2022 x64 on Windows, using the staged header and library (including the Windows import library). CTest runs the client against the staged runtime and compares ABI versions. Failure stops packaging. This does not establish runtime availability on a clean PC.

For nightly failures, inspect the failed matrix job and its seven-day log artifact. The [nightly workflow](../.github/workflows/nightly.yml) runs at 02:17 UTC or on demand: Clang 18 TSan, ASan/UBSan with 50 additional native repetitions stopping at first failure, and 600 seconds of fuzzing. It has no real-device speed or transcription quality job.

## Repository administration

On a new repository, review [the setup script](../tools/setup_github.sh) and the JSON rules under `.github/rulesets/` before an administrator runs `bash tools/setup_github.sh OWNER/REPO` with authenticated gh and jq. It changes merge methods and branch cleanup, applies rules and enables reporting and scanning settings. Inspect repository settings after running it; partial failures require follow-up. Update CODEOWNERS for actual maintainers and review canonical repository conditions when moving the project.

Use short topic branches, resolve discussions and rebase through a PR ([ADR 0010](adr/0010-trunk-based-rebase.md)). Verify the new commit and push checks on main. Pages and GHCR require separate manual opt-ins on the canonical main branch after successful validation. Configure Pages first if deploying the API reference. The image job transfers the tested image and tags it by commit.

## Draft core releases

1. Review VERSION, notices and changelog on a PR. After merge, wait for a successful main push run on the resulting commit. Do not tag the pre-rebase PR head. Verify the tag signature through the maintainer process; the workflow checks tag names and CI, not signatures.
2. Only existing release tags matching `vMAJOR.MINOR.PATCH` or a numbered `-rc.N` for VERSION qualify. Treat tags as immutable. [Validation](../tools/release_gate.py) checks main ancestry, the latest matching main push and a single successful gate in that attempt.
3. The [release workflow](../.github/workflows/release.yml) builds on Linux and Windows, tests both staged libraries, and collects a CycloneDX inventory of checked-out source. It does not inventory every compiled or fetched component. Only the final job writes release data. It checks both archives, generates checksums, attests the archives and creates a draft (prerelease for RCs).
4. A human reviews the assets, licences, compatibility, provenance and notes before publication. These are developer libraries, not the desktop app, speech models or installer.
