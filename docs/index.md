# Arabic Subtitles documentation

Offline Arabic speech-to-subtitles for weak and old devices. This page is the map.

## Where the project is

| Milestone | What | State |
| --- | --- | --- |
| M0 | Device probe, planner, test rig | [Not accepted](m0-acceptance.md): hosted MSVC and Linux tests have run; physical checks, real inference and startup integration remain open |
| M1 | Engine bake-off on real clips and real devices | Blocked on M0 |
| D1 | Fedora desktop: Standard Arabic video to timed SRT, including recovery | In development, see [acceptance](desktop.md) |
| D2 | Subtitle readability, timing and measured quality | Planned |
| D3 | Windows desktop on the shared pipeline | Planned |
| D4 | Hardware optimization and M0/M1 evidence | Planned |
| D5 | Installation and first public app release | Planned |
| D6 | Batches, dialects and more formats | Planned |
| D7 | Live captions | Planned |
| D8 | Android | Planned |

[ADR 0011](adr/0011-product-first.md) changes delivery order. Historical M2–M4 components feed D1–D2, M5–M6 map to D3–D5, and M10–M12 to D7. Their old numbers remain in historical records.

## Reading order for a new contributor

1. [Technical plan](../Technical-Plan.md) and [architecture](architecture.md) for design decisions and module boundaries.
2. [Code tour](how-the-code-works.md) for the implemented library and [Windows diagnostic](../src/platform_win/README.md).
3. [Calibration](calibration.md) for what constitutes a measurement.
4. [Contributing](contributing.md), [testing](testing.md) and [CI and delivery](ci-cd.md) for development and review.
5. [Decision records](adr/README.md) for the reasoning behind individual choices.

## API reference

Generated from the `///` comments by Doxygen (`doxygen Doxyfile`) for the core. The documentation workflow checks the generated index. Deployment requires a manual opt-in on main and a configured Pages site.
