# Arabic Subtitles

[![CI](https://github.com/hazalkoom/arabic-subtitles/actions/workflows/ci.yml/badge.svg)](https://github.com/hazalkoom/arabic-subtitles/actions/workflows/ci.yml)

The goal is to turn Arabic speech into editable subtitles offline, including on older PCs.

**Current focus — [D1, the Fedora desktop demo](docs/desktop.md).** You can build the C++ library, run its tests,
and use the Windows diagnostic tool to inspect device details, the initial tier and file engine.
The [calibration harness](docs/calibration.md) times separate file and live commands when you supply the engines, models and audio.
Speech recognition, SRT/VTT export, live captions and the desktop installer are still planned.
[M0 is not accepted](docs/m0-acceptance.md). Hosted Windows and Linux tests have run, but
physical device checks and measured speech calibration are pending. There is no installable app yet.

## Build and test

Use a writable Linux checkout, Bash, Git, GCC with C++17 and sanitizer support, and Python 3.12
with pip and venv. Activate the environment in each new shell so both Python commands and Ninja
resolve there. Start a new build tree after moving a checkout or changing compilers.
The first build needs network access for the pinned packages, JSON library and GoogleTest.

```bash
git clone https://github.com/hazalkoom/arabic-subtitles.git
cd arabic-subtitles
python3.12 -m venv .venv
source .venv/bin/activate
python -m pip install -r tools/requirements.txt
bash tools/check.sh
```

The optional development container uses Ubuntu 26.04 and Python 3.14. The image workflow runs the fast checks there. Python 3.12 remains the reference environment for the full checks and Windows.

For a shorter development loop, use `bash tools/check.sh --fast`.
See the [CI guide](docs/ci-cd.md) for coverage, fuzzing and package checks.
For Windows, follow the [Visual Studio instructions](src/platform_win/README.md).

## Contribute

Start with the [roadmap](docs/index.md), [contributor guide](docs/contributing.md) and
[architecture](docs/architecture.md). Report bugs with a small, reproducible example.
Keep private audio, transcripts, local paths and measurement records out of public issues.
Use [private reporting](SECURITY.md) for security problems.

## Documentation map

| Read this | When |
| --- | --- |
| [Roadmap](docs/index.md) | Start here |
| [Technical plan](Technical-Plan.md) | Design, trade-offs and implementation status |
| [Calibration](docs/calibration.md) | Timing protocol and simulation limits |
| `docs/architecture.md` | How the modules fit and why |
| `docs/how-the-code-works.md` | A guided tour of the code, with examples |
| `docs/contributing.md` | Branches, commits, pull requests, reviews |
| `docs/testing.md` | Unit, regression, end-to-end, performance, fuzz |
| `docs/ci-cd.md` | The pipeline as a tree, releases, one-time setup |
| `docs/logging.md` | The structured log format |
| `docs/bindings.md` | Calling the core from Python, Kotlin and C |
| `docs/security-model.md` | Threats and mitigations |
| `docs/adr/` | Why each big decision was made |
| `docs/glossary.md` | WER, VAD, quantization and other terms |

## License

MIT for this repository's code (`LICENSE`). Models and third-party libraries have their own licences, listed in `THIRD_PARTY.md`.
