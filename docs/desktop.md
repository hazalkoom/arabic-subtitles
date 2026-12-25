# Fedora desktop acceptance

D1 is in development. A green build or a simulated transcript alone cannot pass it.

## Demonstration

1. Record the revision, Fedora version, CPU, memory, installed dependencies and verified model identity. Prepare the model once, then disconnect the network.
2. Launch the desktop window. Check English and Arabic, keyboard controls, file selection, drag and drop and the proposed output path.
3. Generate subtitles for a permitted continuous Standard Arabic lecture of at least 60 minutes in MP4 with AAC audio. Record wall time, peak memory across the processes and cancellation latency.
4. Pause and resume. Interrupt a job, restart and verify that saved work survives without duplicate cues. Change the source and check that incompatible progress is rejected. Cancel or fail an export over an existing file and check that the original survives.
5. Play the UTF-8 SRT with the original video. Compare at least twelve distributed one-minute samples with human references, including the start, middle, end and section boundaries. Record timing, omissions, additions, duplicate phrases and readability exceptions. Do not invent an accuracy target.
6. Reproduce from the setup instructions. Record independent review, actual checks and limitations. Keep recordings, transcripts, logs and paths out of Git and public reports.

## Evidence

Record PASS, FAIL or UNRUN per scenario. A compilation can exercise duration but cannot substitute for a continuous lecture. Testing a single experimental CPU model does not select production defaults or establish [M0 acceptance](m0-acceptance.md).
