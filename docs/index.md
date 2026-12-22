# Arabic Subtitles documentation

Offline Arabic speech-to-subtitles for weak and old devices. This page is the map.

## Where the project is

| Milestone | What | State |
|---|---|---|
| M0 | Device probe, planner, test rig | Planner and portable probe boundary are tested; Windows probe and `subs_probe` cross-compile with MinGW, but MSVC and real Windows hardware are unverified, so M0 is not complete |
| M1 | Engine bake-off on real clips and real devices | Next |
| M2 to M4 | Line builder, worker process, Arabic text rules | Planned |
| M5 to M6 | Windows app and installer, first public release | Planned |
| M10 to M12 | Live captions | Planned |
| Android | Gated track | Planned |

## Reading order for a new contributor

1. `architecture.md` for the shape of the system and the rules between modules
2. `how-the-code-works.md` for a walk through the code that exists today
3. `contributing.md` for the working method
4. `testing.md` and `ci-cd.md` for how quality is protected
5. `adr/` when you wonder "why did we do it this way?"

## API reference

Generated from the `///` comments by Doxygen (`doxygen Doxyfile`) and deployed by the docs workflow when GitHub Pages is enabled.
