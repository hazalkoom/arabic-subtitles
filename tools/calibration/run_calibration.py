#!/usr/bin/env python3
"""Run the M0 planner calibration procedure without linking an ASR engine.

Simulation accepts only explicit speeds and is labelled as non-evidence. Real mode invokes
caller-supplied engine commands against a 16 kHz mono PCM WAV and computes audio-seconds per
wall-clock-second from completed processes."""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import re
import shlex
import subprocess
import sys
import tempfile
import time
import wave
from dataclasses import dataclass
from pathlib import Path
from statistics import median
from typing import Sequence

SCHEMA_VERSION = 1
DEFAULT_RUNS = 3
DEFAULT_TIMEOUT_SECONDS = 120.0
DEFAULT_EXPECTED_SECONDS = 20.0
DEFAULT_DURATION_TOLERANCE = 0.5
REQUIRED_PLACEHOLDERS = ("{clip}", "{model}")


class CalibrationError(ValueError):
    """Invalid calibration input or failed engine command."""


@dataclass(frozen=True)
class ClipInfo:
    """Validated PCM clip metadata used by both engine commands."""

    path: Path
    duration_seconds: float
    frames: int
    sha256: str


def sha256_file(path: Path) -> str:
    """Return the SHA-256 digest of a local file for reproducible measurement records."""
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def checked_duration(stream: wave.Wave_read) -> float:
    """Check PCM metadata and the final declared frame, then return seconds."""
    params = stream.getparams()
    format_info = (params.nchannels, params.sampwidth, params.framerate, params.comptype)
    if format_info != (1, 2, 16000, "NONE"):
        raise CalibrationError("clip must be mono, 16-bit PCM at 16 kHz")
    if params.nframes == 0:
        raise CalibrationError("clip is empty")
    # A valid header can outlive a partial copy. Check the final frame without loading the whole clip.
    stream.setpos(params.nframes - 1)
    if len(stream.readframes(1)) != params.nchannels * params.sampwidth:
        raise CalibrationError("clip is truncated")
    return params.nframes / params.framerate


def read_clip(path: Path, expected: float, tolerance: float) -> ClipInfo:
    """Validate the M0 clip format and duration before an engine can run."""
    if not path.is_file():
        raise CalibrationError(f"clip does not exist: {path}")
    try:
        with wave.open(str(path), "rb") as stream:
            duration = checked_duration(stream)
            frames = stream.getnframes()
    except (wave.Error, EOFError, RuntimeError) as error:
        raise CalibrationError(f"clip is not a readable WAV: {path}") from error
    if abs(duration - expected) > tolerance:
        message = f"clip duration {duration:.3f}s is outside {expected:.3f}s ± {tolerance:.3f}s"
        raise CalibrationError(message)
    return ClipInfo(path.resolve(), duration, frames, sha256_file(path))


def require_existing(path: Path, label: str) -> Path:
    """Resolve an existing regular file used by a real calibration."""
    if not path.is_file():
        raise CalibrationError(f"{label} does not exist: {path}")
    return path.resolve()


def parse_command(template: str) -> list[str]:
    """Parse an engine command without invoking a shell."""
    try:
        command = shlex.split(template)
    except ValueError as error:
        raise CalibrationError(f"invalid command quoting: {error}") from error
    if not command:
        raise CalibrationError("engine command must not be empty")
    missing = [item for item in REQUIRED_PLACEHOLDERS if not any(item in arg for arg in command)]
    if missing:
        raise CalibrationError(f"engine command must contain {', '.join(missing)}")
    return command


def expand_command(command: Sequence[str], clip: Path, model: Path, output: Path, run: int) -> list[str]:
    """Replace the documented command placeholders with absolute paths."""
    replacements = {"{clip}": str(clip), "{model}": str(model), "{output}": str(output), "{run}": str(run)}
    return [replace_placeholders(item, replacements) for item in command]


def replace_placeholders(value: str, replacements: dict[str, str]) -> str:
    """Replace all known placeholders in one parsed command argument."""
    return re.sub(r"\{(?:clip|model|output|run)\}", lambda token: replacements[token[0]], value)


def time_command(command: Sequence[str], timeout: float) -> float:
    """Run one external engine invocation and return its wall-clock duration."""
    started = time.perf_counter()
    try:
        result = subprocess.run(
            command, check=False, timeout=timeout,
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
        )
    except (OSError, OverflowError, subprocess.TimeoutExpired) as error:
        raise CalibrationError(f"engine command failed to finish: {error}") from error
    elapsed = time.perf_counter() - started
    if result.returncode != 0:
        raise CalibrationError(f"engine command exited with status {result.returncode}")
    return elapsed


def measure_command(command: Sequence[str], clip: ClipInfo, model: Path, runs: int, timeout: float) -> dict[str, object]:
    """Measure repeated engine runs and summarize speed using the median duration."""
    durations = []
    with tempfile.TemporaryDirectory(prefix="subs-calibration-") as directory:
        for run in range(1, runs + 1):
            output = Path(directory) / f"result-{run}.out"
            durations.append(time_command(expand_command(command, clip.path, model, output, run), timeout))
    if any(not math.isfinite(value) or value <= 0 for value in durations):
        raise CalibrationError("engine duration must be finite and positive")
    median_wall = median(durations)
    speed = clip.duration_seconds / median_wall
    return {"wall_seconds": durations, "median_wall_seconds": median_wall, "speed_x": speed}


def simulation_result(file_speed: float, live_speed: float) -> dict[str, object]:
    """Build a deterministic, explicitly non-evidence simulation result."""
    validate_speed(file_speed, "file_speed_default")
    validate_speed(live_speed, "live_speed_moonshine")
    return {
        "schema_version": SCHEMA_VERSION,
        "mode": "simulated",
        "measurement_status": "simulated_input",
        "acceptance_evidence": False,
        "engine_identity_verified": False,
        "calibration": {"file_speed_default": file_speed, "live_speed_moonshine": live_speed},
        "note": "Explicit speeds only; no engine or clip was run.",
    }


def validate_speed(value: float, name: str) -> None:
    """Reject missing, negative, NaN, or infinite simulated speeds."""
    if value is None or not math.isfinite(value) or value < 0:
        raise CalibrationError(f"{name} must be a finite non-negative number")


def real_result(args: argparse.Namespace) -> dict[str, object]:
    """Validate real inputs, run both commands, and return the measured record."""
    validate_real_options(args)
    clip = read_clip(Path(args.clip), args.expected_seconds, args.duration_tolerance)
    file_model = require_existing(Path(args.file_model), "file model")
    live_model = require_existing(Path(args.live_model), "live model")
    measurements = measure_both(args, clip, file_model, live_model)
    return real_record(args, clip, file_model, live_model, measurements)


def measure_both(
    args: argparse.Namespace, clip: ClipInfo, file_model: Path, live_model: Path
) -> dict[str, object]:
    """Measure each command with the model assigned to that planner path."""
    file_command = parse_command(args.file_command)
    live_command = parse_command(args.live_command)
    return {
        "file": measure_command(file_command, clip, file_model, args.runs, args.timeout),
        "live": measure_command(live_command, clip, live_model, args.runs, args.timeout),
    }


def real_record(
    args: argparse.Namespace, clip: ClipInfo, file_model: Path, live_model: Path,
    measurements: dict[str, object]
) -> dict[str, object]:
    """Assemble measured metadata and planner-compatible calibration values."""
    record = record_metadata(args, clip, file_model, live_model)
    record["measurements"] = measurements
    record["calibration"] = calibration_values(measurements)
    record["commands"] = {"file": args.file_command, "live": args.live_command}
    return record


def record_metadata(
    args: argparse.Namespace, clip: ClipInfo, file_model: Path, live_model: Path
) -> dict[str, object]:
    """Create the reproducibility metadata shared by all real measurements."""
    return {
        "schema_version": SCHEMA_VERSION,
        "mode": "real",
        "measurement_status": "external_engine_command",
        "acceptance_evidence": False,
        "engine_identity_verified": False,
        "clip": {
            "path": str(clip.path),
            "duration_seconds": clip.duration_seconds,
            "frames": clip.frames,
            "sha256": clip.sha256,
        },
        "models": {
            "file": {"path": str(file_model), "sha256": sha256_file(file_model)},
            "live": {"path": str(live_model), "sha256": sha256_file(live_model)},
        },
        "runs": args.runs,
        "timeout_seconds": args.timeout,
    }


def calibration_values(measurements: dict[str, object]) -> dict[str, object]:
    """Extract planner-compatible speeds from completed command measurements."""
    file_result = measurements["file"]
    live_result = measurements["live"]
    return {
        "file_speed_default": file_result["speed_x"],
        "live_speed_moonshine": live_result["speed_x"],
    }


def parser() -> argparse.ArgumentParser:
    """Create the command-line parser for simulation and real measurement modes."""
    result = argparse.ArgumentParser(description=__doc__)
    result.add_argument("--mode", choices=("simulate", "real"), required=True)
    result.add_argument("--output", type=Path, help="write the JSON record to this path")
    result.add_argument("--file-speed-default", type=float)
    result.add_argument("--live-speed-moonshine", type=float)
    result.add_argument("--clip", type=Path)
    result.add_argument("--file-model", type=Path)
    result.add_argument("--live-model", type=Path)
    result.add_argument("--file-command")
    result.add_argument("--live-command")
    result.add_argument("--runs", type=int, default=DEFAULT_RUNS)
    result.add_argument("--timeout", type=float, default=DEFAULT_TIMEOUT_SECONDS)
    result.add_argument("--expected-seconds", type=float, default=DEFAULT_EXPECTED_SECONDS)
    result.add_argument("--duration-tolerance", type=float, default=DEFAULT_DURATION_TOLERANCE)
    return result


def validate_real_options(args: argparse.Namespace) -> None:
    """Reject unsafe run limits before allocating temporary files or invoking a process."""
    if args.runs < 1 or args.runs > 10:
        raise CalibrationError("runs must be between 1 and 10")
    if not all(math.isfinite(x) for x in (args.timeout, args.expected_seconds, args.duration_tolerance)):
        raise CalibrationError("timing limits must be finite")
    if args.timeout <= 0 or args.expected_seconds <= 0 or args.duration_tolerance < 0:
        raise CalibrationError("timeout and expected-seconds must be positive; duration-tolerance cannot be negative")
    for name in ("clip", "file_model", "live_model", "file_command", "live_command"):
        if getattr(args, name) is None:
            raise CalibrationError(f"real mode requires --{name.replace('_', '-')}")


def write_result(result: dict[str, object], output: Path | None) -> None:
    """Write stable JSON to a file when requested and always emit it on stdout."""
    rendered = json.dumps(result, indent=2, sort_keys=True) + "\n"
    if output is not None:
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_text(rendered, encoding="utf-8")
    sys.stdout.write(rendered)


def main(argv: Sequence[str] | None = None) -> int:
    """Parse arguments, run calibration, and return a shell status code."""
    args = parser().parse_args(argv)
    try:
        result = (
            simulation_result(args.file_speed_default, args.live_speed_moonshine)
            if args.mode == "simulate"
            else real_result(args)
        )
        write_result(result, args.output)
    except (CalibrationError, OSError) as error:
        print(f"calibration: error: {error}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
