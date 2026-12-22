"""Exercise the merge decision with modelled GitHub job results."""
import pytest

from ci_gate import failures


def success() -> dict:
    return {
        "changes": {"result": "success", "outputs": {"android": "false"}},
        "android": {"result": "skipped"},
        **{name: {"result": "success"} for name in ("lint", "unit", "tidy", "coverage", "fuzz-smoke")},
        "windows": {"result": "success"},
    }


def test_optional_android_skip_is_explicit() -> None:
    jobs = success()
    assert failures(jobs) == []
    jobs["changes"]["outputs"]["android"] = "true"
    assert failures(jobs) == ["android"]
    jobs["android"]["result"] = "success"
    assert failures(jobs) == []


@pytest.mark.parametrize("result", ["cancelled", "skipped", "failure", "unknown"])
@pytest.mark.parametrize("job", ["changes", "unit", "windows", "new-check"])
def test_required_job_must_succeed(job: str, result: str) -> None:
    jobs = success()
    jobs[job] = {"result": result}
    assert job in failures(jobs)


def test_missing_decision_fails_closed() -> None:
    jobs = success()
    jobs["changes"]["outputs"].clear()
    assert failures(jobs)
    del jobs["changes"]
    assert failures(jobs)
    assert failures({})


def test_missing_required_job_blocks_merge() -> None:
    jobs = success()
    del jobs["unit"]
    assert failures(jobs) == ["unit"]
