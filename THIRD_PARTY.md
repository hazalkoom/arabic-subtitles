# Third-party software and models

Every dependency and model, with its licence, the source, and the date the licence was checked. A new row is required before a dependency is added (AGENTS.md section 7). "Checked" means someone opened the LICENSE file of the exact artifact, not just the repository headline.

| Component | Used for | Licence | Source | Checked | Status |
| --- | --- | --- | --- | --- | --- |
| nlohmann/json 3.12.0 | JSON in the C interface | MIT | github.com/nlohmann/json | 2026-12-14 | in use |
| GoogleTest 1.17.0 | Unit tests (test only, not shipped) | BSD-3-Clause | github.com/google/googletest | 2026-12-14 | in use |
| whisper.cpp / ggml v1.9.6 | Whisper inference | MIT | github.com/ggml-org/whisper.cpp | 2026-12-14 | planned (M1) |
| Moonshine Voice, streaming Arabic model | Lite and live engine | MIT for streaming models; legacy non-streaming non-English models are non-commercial: do not use | github.com/moonshine-ai/moonshine | 2026-12-14 | planned (M1); re-read LICENSE on integration day |
| Dialect Whisper fine-tunes (oddadmix) | Default file models | Apache-2.0 weights; training data private | huggingface.co/oddadmix | confirm per model | planned (M1); downloaded by the app, never re-hosted |
| Silero VAD | Speech detection | MIT | github.com/snakers4/silero-vad | confirm | planned |
| FFmpeg (LGPL build) | Audio decoding | LGPL-2.1+ | ffmpeg.org | confirm build flags | planned; dynamic or subprocess only |
| Qt 6.8 LTS | Windows UI | LGPL-3.0 (dynamic linking) | qt.io | confirm | planned |

Rules: models are downloaded from their original page with attribution and a sha256 check; this repository never contains model files. Nothing here may be GPL or non-commercial.
