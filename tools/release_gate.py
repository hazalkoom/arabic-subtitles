"""Require a valid release tag and successful main push CI for HEAD."""
import json
import logging
import os
import re
import subprocess

import package_core


def command(*arguments: str) -> str:
    """Run a read-only command and propagate failures."""
    try:
        return subprocess.run(arguments, check=True, capture_output=True, text=True, timeout=30).stdout.strip()
    except subprocess.CalledProcessError as error:
        # Keep the HTTP status without echoing arbitrary server text in release logs.
        status = re.search(r"\bHTTP [1-5][0-9]{2}\b", error.stderr or "")
        detail = f" ({status[0]})" if status else ""
        raise ValueError(f"{arguments[0]} exited with {error.returncode}{detail}") from error


def api(path: str, paginate: bool = False) -> dict | list[dict]:
    """Read GitHub REST data, optionally gathering all response pages."""
    options = ("--paginate", "--slurp") if paginate else ()
    return json.loads(command("gh", "api", "--method", "GET", *options, path))


def records(path: str, key: str) -> list[dict]:
    """Flatten paginated workflow runs or jobs."""
    return [record for page in api(path, True) for record in page[key]]


def exact_run(run: dict, commit: str) -> bool:
    """Match a main push at the release commit."""
    return (run["head_sha"], run["event"], run["head_branch"]) == (commit, "push", "main")


def validate(repository: str, commit: str) -> None:
    """Reject commits outside main or without successful exact-commit CI."""
    root = f"repos/{repository}"
    main = api(f"{root}/git/ref/heads/main")["object"]["sha"]
    if api(f"{root}/compare/{commit}...{main}")["merge_base_commit"]["sha"] != commit:
        raise ValueError("release commit is outside main history")
    path = f"{root}/actions/workflows/ci.yml/runs?event=push&branch=main&head_sha={commit}&per_page=100"
    runs = (run for run in records(path, "workflow_runs") if exact_run(run, commit))
    run = max(runs, key=lambda item: item["run_number"], default={})
    if (run.get("status"), run.get("conclusion")) != ("completed", "success"):
        raise ValueError("latest exact-commit main push CI has not succeeded")
    path = f"{root}/actions/runs/{run['id']}/attempts/{run['run_attempt']}/jobs?per_page=100"
    gates = [job for job in records(path, "jobs") if job["name"] == "ci-gate"]
    if len(gates) != 1 or (gates[0]["status"], gates[0]["conclusion"]) != ("completed", "success"):
        raise ValueError("ci-gate did not succeed in the selected CI attempt")


def main() -> int:
    """Validate TAG and HEAD; append the approved commit to GITHUB_OUTPUT."""
    try:
        package_core.package_name("linux-x64", os.environ["TAG"])
        commit = command("git", "rev-parse", "HEAD")
        validate(os.environ["GITHUB_REPOSITORY"], commit)
        with open(os.environ["GITHUB_OUTPUT"], "a", encoding="utf-8") as output:
            output.write(f"commit={commit}\n")
    except (KeyError, TypeError, ValueError, OSError, subprocess.SubprocessError) as error:
        logging.error("release gate: %s", error)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
