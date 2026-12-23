"""Check exact main runs, their actual job attempts and the release output offline."""
import json
from unittest.mock import Mock, mock_open

import pytest
import release_gate as gate

COMMIT, MAIN, TAG_OBJECT = "a" * 40, "b" * 40, "c" * 40


@pytest.fixture
def environment(monkeypatch) -> tuple:
    values = {"TAG": "v0.1.0", "GITHUB_REPOSITORY": "org/repo", "GITHUB_OUTPUT": "output"}
    for name, value in dict(values, GITHUB_SHA=TAG_OBJECT).items():
        monkeypatch.setenv(name, value)
    validator, output = Mock(return_value="archive"), mock_open()
    monkeypatch.setattr(gate.package_core, "package_name", validator)
    monkeypatch.setattr(gate, "open", output, raising=False)
    return validator, output


def run_pages(case: str) -> str:
    run = dict(id=8, run_number=2, run_attempt=3, head_sha=COMMIT, event="push", head_branch="main",
               status="completed", conclusion="success")
    changes = {"sha": ("head_sha", MAIN), "event": ("event", "pull_request"), "branch": ("head_branch", "topic"),
               "failure": ("conclusion", "failure"), "pending": ("status", "in_progress")}
    if case in changes:
        key, value = changes[case]
        run[key] = value
    runs = [] if case == "absent" else [dict(run, run_number=1, status="completed", conclusion="success"), run]
    return json.dumps([{"workflow_runs": runs[:1]}, {"workflow_runs": runs[1:]}])


@pytest.mark.parametrize("case", "ok tag ancestry absent failure pending sha event branch missing skipped duplicate api".split())
def test_gate_is_offline(case, environment, monkeypatch) -> None:
    validator, output = environment
    if case == "tag":
        validator.side_effect = ValueError("invalid tag or VERSION")
    jobs = [] if case == "missing" else [dict(name="ci-gate", status="completed",
                                             conclusion="skipped" if case == "skipped" else "success")]
    if case == "duplicate":
        jobs *= 2

    def fake(*arguments):
        if arguments == ("git", "rev-parse", "HEAD"):
            return COMMIT
        assert arguments[:4] == ("gh", "api", "--method", "GET")
        path = arguments[-1]
        if case == "api":
            raise OSError("API unavailable")
        if "/git/ref/" in path:
            return json.dumps({"object": {"sha": MAIN}})
        if "/compare/" in path:
            assert path.endswith(f"{COMMIT}...{MAIN}")
            return json.dumps({"merge_base_commit": {"sha": MAIN if case == "ancestry" else COMMIT}})
        assert arguments[4:6] == ("--paginate", "--slurp")
        if "/workflows/" in path:
            assert f"event=push&branch=main&head_sha={COMMIT}" in path
            return run_pages(case)
        assert "/runs/8/attempts/3/jobs?" in path
        return json.dumps([{"jobs": []}, {"jobs": jobs}])

    monkeypatch.setattr(gate, "command", fake)
    passed = case == "ok"
    assert gate.main() == (0 if passed else 1)
    validator.assert_called_once_with("linux-x64", "v0.1.0")
    assert output.called == passed
    if passed:
        output().write.assert_called_once_with(f"commit={COMMIT}\n")


def test_api_failure_reports_status_without_raw_output(environment, monkeypatch, caplog) -> None:
    _, output = environment
    failure = gate.subprocess.CalledProcessError(1, ["gh", "api"], stderr="gh: private details (HTTP 403)")
    process = Mock(side_effect=[Mock(stdout=COMMIT), failure])
    monkeypatch.setattr(gate.subprocess, "run", process)
    assert gate.main() == 1
    assert "HTTP 403" in caplog.text
    assert "private details" not in caplog.text
    output.assert_not_called()
