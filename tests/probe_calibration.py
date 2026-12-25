"""Exercise the Windows diagnostic with records from the calibration harness."""
import json
import re
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

HARNESS = Path(__file__).resolve().parents[1] / "tools/calibration/run_calibration.py"
OVERSIZED_BYTES = 64 * 1024 + 1  # One byte beyond the diagnostic's record limit.


def plan(lines: list[str], label: str) -> dict[str, str]:
    line, = [line for line in lines if line.startswith(label + ": ")]
    pairs = re.findall(r" (\w+)=(\S+)", line)
    if len(dict(pairs)) != len(pairs):
        raise AssertionError("Duplicate plan fields")
    return dict(pairs)


def calibrated(probe: Path, record: Path, mode: str) -> dict[str, str]:
    plain = subprocess.run([probe, record.parent], check=True, capture_output=True, text=True, timeout=30)
    command = [probe, record.parent, "--calibration", record]
    result = subprocess.run(command, check=True, capture_output=True, text=True, timeout=30)
    lines = result.stdout.splitlines()
    if lines.count(f"calibration: mode={mode} acceptance_evidence=false") != 1:
        raise AssertionError(lines)
    if "private_marker" in result.stdout + result.stderr or record.name in result.stdout + result.stderr:
        raise AssertionError("Private metadata in diagnostics")
    initial = plan(lines, "initial")["file"]
    if initial != plan(plain.stdout.splitlines(), "file")["engine"]:
        raise AssertionError("Unexpected initial engine")
    adjusted = plan(lines, "adjusted")
    if adjusted["needs_calibration"] != "false" or adjusted["use_gpu"] != "false":
        raise AssertionError(lines)
    return dict(adjusted, initial=initial)


def check_simulation(probe: Path, record: Path, speed: str, expected: str) -> None:
    subprocess.run([
        sys.executable, HARNESS, "--mode", "simulate", "--file-speed-default", "0.25",
        "--live-speed-moonshine", speed, "--output", record,
    ], check=True, stdout=subprocess.DEVNULL, timeout=30)
    fields = calibrated(probe, record, "simulated")
    live = "false" if fields["initial"] == "none" else expected
    if fields["initial"] != fields["file"] or fields["live_supported"] != live:
        raise AssertionError((speed, fields))


def check_external_format(probe: Path, record: Path) -> None:
    data = json.loads(record.read_bytes())
    data.update(mode="real", measurement_status="external_engine_command", commands={"file": "private_marker"})
    data["calibration"]["file_speed_default"] = 0.24
    record.write_text(json.dumps(data), encoding="utf-8")
    fields = calibrated(probe, record, "real")  # Synthetic fixture, not a measurement.
    initial = fields["initial"]
    if initial == "whisper-medium-dialect":
        if (fields["file"], fields["overnight"]) != ("whisper-small-dialect", initial):
            raise AssertionError(fields)
    elif fields["file"] != initial:
        raise AssertionError(fields)


def rejected(command: list[str | Path], path: Path) -> None:
    result = subprocess.run(command, capture_output=True, check=False, timeout=30)
    private = path.name.encode() in result.stderr or b"private_marker" in result.stderr
    if result.returncode != 2 or result.stdout or private:
        raise AssertionError("Expected input rejection without a plan or private metadata")


def smoke_test(probe: Path, record: Path) -> None:
    check_simulation(probe, record, "1.99", "false")
    check_simulation(probe, record, "2.0", "true")
    check_external_format(probe, record)
    for path in (record, record.with_name("missing directory")):
        rejected([probe, path], path)
    oversized = record.read_bytes().ljust(OVERSIZED_BYTES, b" ")
    record.unlink()
    for payload in (None, b'{"private_marker":', oversized):
        if payload is not None:
            record.write_bytes(payload)
        rejected([probe, record.parent, "--calibration", record], record)


if __name__ == "__main__":
    with TemporaryDirectory() as folder:
        smoke_test(Path(sys.argv[1]).resolve(), Path(folder) / "calibration record.json")
