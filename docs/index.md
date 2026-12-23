# Arabic Subtitles documentation

Offline Arabic speech-to-subtitles for weak and old devices. This page is the map.

## Where the project is

| Milestone | What | State |
| --- | --- | --- |
| M0 | Device probe, planner, test rig | [Not accepted](m0-acceptance.md): hosted MSVC and Linux tests have run; physical checks, real inference and startup integration remain open |
| M1 | Engine bake-off on real clips and real devices | Blocked on M0 |
| M2 to M4 | Line builder, worker process, Arabic text rules | Planned |
| M5 to M6 | Windows app and installer, first public release | Planned |
| M10 to M12 | Live captions | Planned |
| Android | Gated track | Planned |

## Reading order for a new contributor

1. [Technical plan](../Technical-Plan.md) and [architecture](architecture.md) for design decisions and module boundaries.
2. [Code tour](how-the-code-works.md) for the implemented library and [Windows diagnostic](../src/platform_win/README.md).
3. [Calibration](calibration.md) for what constitutes a measurement.
4. [Contributing](contributing.md), [testing](testing.md) and [CI and delivery](ci-cd.md) for development and review.
5. [Decision records](adr/README.md) for the reasoning behind individual choices.

## API reference

Generated from the `///` comments by Doxygen (`doxygen Doxyfile`) for the core. The documentation workflow checks the generated index. Deployment requires a manual opt-in on main and a configured Pages site.
