# M0 calibration harness

`tools/calibration/run_calibration.py` records the two planner inputs used by first-run
calibration: the default file engine speed and the Moonshine live speed. It has no speech
engine dependency. The harness never invents a real measurement. Simulation is available for
planner and integration plumbing only, and its JSON is explicitly marked `simulated_input`.

## Explicit simulation

Use simulation only when testing code that consumes a `Calibration` record:

```sh
python3 tools/calibration/run_calibration.py \
  --mode simulate \
  --file-speed-default 0.42 \
  --live-speed-moonshine 0.83 \
  --output /tmp/calibration-simulated.json
```

The output contains the supplied values and has `acceptance_evidence: false`,
`measurement_status: "simulated_input"`, and a note saying that no engine or clip ran.
Simulation values must never be reported as device acceptance results.

## Real command timing

Real mode requires all of the following before it starts a process:

- two model paths (`--file-model` and `--live-model`), each used as `{model}` in its own command;
- a caller-supplied 16 kHz, mono, 16-bit PCM WAV (`--clip`), 20 seconds by default;
- one file command and one live command (`--file-command` and `--live-command`).

The default duration check accepts 20.0 ± 0.5 seconds. Use `--expected-seconds` and
`--duration-tolerance` only when the recorded calibration procedure intentionally uses a
different clip. The command templates must contain `{clip}` and `{model}`. They may also use
`{output}` for a fresh temporary output path per invocation and `{run}` for the one-based repetition number.
Both templates are checked before either measurement starts. Use POSIX quoting even on Windows,
for example `"C:/Program Files/ASR/engine.exe" --input {clip} --model {model}`. Paths inserted
for placeholders stay literal, including spaces. Commands launch without a shell. Empty or
truncated PCM, non-finite timing settings, and malformed templates are rejected. A non-zero exit or timeout
fails the run; the harness does not turn a failed command into a speed. `--runs` defaults to 3
and accepts 1–10. `--timeout` defaults to 120 seconds per invocation. Allow more time on slow machines.

Illustrative example. Replace `my-asr` with your external executable and adapt its flags.
Keep the result private. It contains local paths and command arguments.

```sh
python3 tools/calibration/run_calibration.py \
  --mode real \
  --clip /data/calibration-20s.wav \
  --file-model /data/file-model.bin \
  --live-model /data/live-model.bin \
  --file-command 'my-asr --mode file --model {model} --input {clip} --output {output}' \
  --live-command 'my-asr --mode live --model {model} --input {clip} --output {output}' \
  --runs 3 \
  --output calibration-real.json
```

For each command, the harness records wall-clock seconds for every completed process and
uses the median. Keep the unrounded values for planner decisions near a threshold. Timing includes process startup, model loading and output. Run the live command
without real-time pacing to measure maximum throughput. Speed is `clip_duration_seconds / median_wall_seconds`, expressed as
audio-seconds per wall-clock-second (`x real time`). The JSON also records SHA-256 digests
for the clip and both models, command templates, run count, and timeout so a result can be
reproduced or rejected when inputs differ.

`measurement_status: "external_engine_command"` means an external process completed.
The harness cannot inspect whether that process is an actual ASR engine or whether the model
is appropriate, so it sets `engine_identity_verified: false` and `acceptance_evidence: false`.
An operator must verify the executable, model, clip, and device before treating the measured
speeds as M0 evidence. No engine binaries, models, clips, or dependencies belong in this
repository.

## Planner hand-off

Copy only the two values under `calibration` into the existing C++ `subs::Calibration`
structure. Use the same device, default file engine and settings you timed. Apply the record
once to a fresh plan: `apply_calibration(choose_plan(device), device, calibration)`. Reusing the
same slow result on an already adjusted plan could downgrade it again. See the
[acceptance checks](m0-acceptance.md) for thresholds and remeasurement. The diagnostic does not
consume the record automatically. This harness does not change the C interface, worker protocol, planner thresholds,
or engine implementations.
