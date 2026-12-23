# Glossary

| Term | Meaning |
| --- | --- |
| **ASR** | Automatic speech recognition: audio in, text out |
| **WER** | Word error rate: the share of words that are wrong, missing or extra. 15% means about 1 word in 7 is wrong |
| **CER** | Character error rate: like WER but per character; kinder to Arabic spelling variants |
| **Speed (x real time)** | Audio seconds processed per wall-clock second. 2.0 means a 10-minute video takes 5 minutes; 0.25 means 40 |
| **VAD** | Voice activity detection: finds where speech is, so silence is skipped |
| **Window** | A stretch of up to 28 seconds of packed speech sent to the engine in one call |
| **Quantization** | Storing a model with fewer bits (q4_0, q5_0, q8_0) to make it smaller and faster, at a small cost in accuracy |
| **ISA / AVX2 / SSE4.2** | The instruction set a CPU supports. Old and cheap CPUs lack AVX2, which changes which model format is fast |
| **Tier (T0 to T3)** | How strong a machine is: T0 legacy, T1 basic, T2 standard, T3 strong. Decided by the planner |
| **Calibration** | Measured speeds used to adjust a plan. First-run automation is pending |
| **Lite engine** | The small Moonshine Arabic model proposed for weak devices and for live captions |
| **Worker** | `asr_worker`, the planned process to run the speech engine so a crash cannot take the app down |
| **ABI** | The binary interface between the core and other languages. Here: `core_c.h`, JSON in and JSON out |
| **ADR** | Architecture decision record: a one-page note of a decision and why |
| **SBOM** | Software bill of materials: an inventory with a defined scope. The draft workflow scans source |
