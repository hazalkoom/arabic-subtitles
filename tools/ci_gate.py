"""Evaluate the direct dependencies of ci-gate. Only Android can be optional."""
import json
import os
import sys


REQUIRED = {"changes", "lint", "unit", "tidy", "coverage", "windows", "fuzz-smoke"}


def failures(jobs: dict) -> list[str]:
    """Return jobs whose observed state cannot authorize merging."""
    android = jobs.get("changes", {}).get("outputs", {}).get("android")
    failed = sorted(REQUIRED.difference(jobs))
    if android not in ("true", "false") and "changes" not in failed:
        failed.append("changes")
    expected = "success" if android == "true" else "skipped"
    if jobs.get("android", {}).get("result") != expected:
        failed.append("android")
    for name, job in jobs.items():
        if name != "android" and job.get("result") != "success" and name not in failed:
            failed.append(name)
    return failed


if __name__ == "__main__":
    blocked = failures(json.loads(os.environ["CI_NEEDS"]))
    if blocked:
        sys.exit("Required checks did not pass: " + ", ".join(blocked))
