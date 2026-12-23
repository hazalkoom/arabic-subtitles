"""Focused tests for the dependency-free M0 calibration harness."""
import json
import shlex
import subprocess
import sys
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SCRIPT = ROOT / "tools/calibration/run_calibration.py"


def run_cli(*args: str) -> subprocess.CompletedProcess[str]:
    """Run the harness as users do, preserving its real CLI boundary."""
    return subprocess.run([sys.executable, str(SCRIPT), *args], capture_output=True, text=True, check=False)


def write_clip(path: Path, seconds: int = 20) -> None:
    """Write a silent 16 kHz mono PCM clip for command plumbing tests."""
    frames = b"\0\0" * (16000 * seconds)
    with wave.open(str(path), "wb") as stream:
        stream.setnchannels(1)
        stream.setsampwidth(2)
        stream.setframerate(16000)
        stream.writeframes(frames)


def test_simulation_requires_explicit_values_and_is_labelled():
    result = run_cli("--mode", "simulate", "--file-speed-default", "0.4", "--live-speed-moonshine", "1.2")
    assert result.returncode == 0
    payload = json.loads(result.stdout)
    assert payload["measurement_status"] == "simulated_input"
    assert payload["acceptance_evidence"] is False
    assert payload["calibration"] == {"file_speed_default": 0.4, "live_speed_moonshine": 1.2}


def test_simulation_without_values_fails():
    result = run_cli("--mode", "simulate")
    assert result.returncode == 2
    assert "file_speed_default" in result.stderr


def test_real_mode_requires_clip_model_and_commands():
    result = run_cli("--mode", "real")
    assert result.returncode == 2
    assert "--clip" in result.stderr


def test_real_mode_times_external_commands(tmp_path: Path) -> None:
    clip = tmp_path / "clip.wav"
    file_model = tmp_path / "file model.bin"
    live_model = tmp_path / "live model.bin"
    engine = tmp_path / "test engine.py"
    write_clip(clip)
    file_model.write_bytes(b"file")
    live_model.write_bytes(b"live")
    engine.write_text(
        "import sys, wave\n"
        "from pathlib import Path\n"
        "mode, clip, model, output = sys.argv[1:]\n"
        "with wave.open(clip) as audio:\n"
        "    assert audio.getnframes() == 320000\n"
        "if Path(model).read_text() != mode: sys.exit(1)\n"
        "Path(output).write_text('ok')\n",
        encoding="utf-8",
    )
    command = shlex.join([sys.executable, str(engine)])
    args = "{clip} {model} {output}"
    result = run_cli(
        "--mode", "real", "--clip", str(clip),
        "--file-model", str(file_model), "--live-model", str(live_model),
        "--file-command", f"{command} file {args}", "--live-command", f"{command} live {args}", "--runs", "1",
    )
    assert result.returncode == 0, result.stderr
    payload = json.loads(result.stdout)
    assert payload["measurement_status"] == "external_engine_command"
    assert payload["engine_identity_verified"] is False
    assert payload["measurements"]["file"]["speed_x"] > 0
    assert payload["measurements"]["live"]["speed_x"] > 0
    assert payload["acceptance_evidence"] is False
    assert payload["models"]["file"]["sha256"] != payload["models"]["live"]["sha256"]


def test_invalid_live_template_prevents_file_execution(tmp_path: Path) -> None:
    clip = tmp_path / "clip.wav"
    write_clip(clip)
    marker = tmp_path / "started"
    command = shlex.join([sys.executable, "-c", "import pathlib,sys; pathlib.Path(sys.argv[1]).touch()", str(marker)])
    result = run_cli(
        "--mode", "real", "--clip", str(clip), "--file-model", str(clip), "--live-model", str(clip),
        "--file-command", f"{command} {{clip}} {{model}}", "--live-command", "asr {clip}",
    )
    assert result.returncode == 2 and "{model}" in result.stderr
    assert not marker.exists()


def test_truncated_wav_is_rejected_before_launch(tmp_path: Path) -> None:
    clip = tmp_path / "clip.wav"
    write_clip(clip)
    clip.write_bytes(clip.read_bytes()[:-2])
    result = run_cli(
        "--mode", "real", "--clip", str(clip), "--file-model", str(clip), "--live-model", str(clip),
        "--file-command", "asr {clip} {model}", "--live-command", "asr {clip} {model}",
    )
    assert result.returncode == 2 and "truncated" in result.stderr
    assert not result.stdout


def test_real_mode_rejects_nonfinite_limits() -> None:
    for flag in ("--timeout", "--expected-seconds", "--duration-tolerance"):
        for value in ("nan", "inf"):
            result = run_cli("--mode", "real", flag, value)
            assert result.returncode == 2 and "finite" in result.stderr
            assert not result.stdout


def test_paths_with_placeholder_names_stay_literal() -> None:
    from tools.calibration import run_calibration as harness

    clip = Path("{model}") / "test clip.wav"
    model = Path("{run}.bin")
    command = harness.parse_command("asr {clip} {model} {run}")
    assert harness.expand_command(command, clip, model, Path("out"), 2) == ["asr", str(clip), str(model), "2"]


def test_repetitions_have_fresh_outputs() -> None:
    from unittest.mock import patch
    from tools.calibration import run_calibration as harness

    clip = harness.ClipInfo(Path("clip.wav"), 20.0, 320000, "fixture")
    with patch.object(harness, "time_command", return_value=4.0) as invoke:
        harness.measure_command(["asr", "{output}", "{run}"], clip, Path("model"), 3, 120.0)
    commands = [call.args[0] for call in invoke.call_args_list]
    assert [args[2] for args in commands] == ["1", "2", "3"]
    assert len({args[1] for args in commands}) == 3


def test_planner_speeds_preserve_threshold_precision() -> None:
    from unittest.mock import patch
    from tools.calibration import run_calibration as harness

    clip = harness.ClipInfo(Path("clip.wav"), 20.0, 320000, "fixture")
    for duration, threshold in ((80.00003, 0.25), (10.000001, 2.0)):
        with patch.object(harness, "time_command", side_effect=[1.0, duration, 90.0]):
            result = harness.measure_command(["asr"], clip, Path("model"), 3, 120.0)
        assert result["speed_x"] == 20.0 / duration < threshold


def test_unmeasurable_duration_is_a_calibration_error() -> None:
    from unittest.mock import patch
    import pytest
    from tools.calibration import run_calibration as harness

    clip = harness.ClipInfo(Path("clip.wav"), 20.0, 320000, "fixture")
    with patch.object(harness, "time_command", return_value=0.0), pytest.raises(harness.CalibrationError):
        harness.measure_command(["asr"], clip, Path("model"), 1, 120.0)
