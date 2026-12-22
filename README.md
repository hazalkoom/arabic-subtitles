# Arabic Subtitles

[![CI](https://github.com/hazalkoom/arabic-subtitles/actions/workflows/ci.yml/badge.svg)](https://github.com/hazalkoom/arabic-subtitles/actions/workflows/ci.yml)

The goal is to turn Arabic speech into editable subtitles offline, including on older PCs.

**Current stage — M0, device selection and verification.** You can build the C++ library, run its tests,
and use the Windows diagnostic tool to see which settings the planner recommends.
Speech recognition, SRT/VTT export, live captions and the desktop installer are still planned.
There are no measured transcription accuracy or device speed results for this build.

## Build and test

Use a C++17 compiler, Git, Python 3.12 and a virtual environment on Linux.
The first build needs network access for the pinned packages, JSON library and GoogleTest.

```bash
git clone https://github.com/hazalkoom/arabic-subtitles.git
cd arabic-subtitles
python3.12 -m venv .venv
source .venv/bin/activate
python -m pip install -r tools/requirements.txt
bash tools/check.sh
```

For a shorter development loop, use `bash tools/check.sh --fast`.
For Windows, follow the [Visual Studio instructions](src/platform_win/README.md).

## Contribute

Start with the [roadmap](docs/index.md), [contributor guide](docs/contributing.md) and
[architecture](docs/architecture.md). Report bugs with a small, reproducible example.
Keep private audio, transcripts, local paths and measurement records out of public issues.
Use [private reporting](SECURITY.md) for security problems.

## Documentation map

| Read this | When |
|---|---|
| `docs/index.md` | Start here |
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
