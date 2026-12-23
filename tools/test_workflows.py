"""Check workflow wiring as well as the gate's decisions on synthetic job results."""
import json
from pathlib import Path

import yaml

from ci_gate import REQUIRED

ROOT = Path(__file__).resolve().parents[1]


def test_gate_observes_all_build_jobs() -> None:
    jobs = yaml.safe_load((ROOT / ".github/workflows/ci.yml").read_text(encoding="utf-8"))["jobs"]
    assert set(jobs) == REQUIRED | {"android", "ci-gate"}
    assert set(jobs["ci-gate"]["needs"]) == REQUIRED | {"android"}
    assert jobs["ci-gate"]["if"] == "always()"


def test_protection_uses_the_gate_and_preserves_history() -> None:
    config = json.loads((ROOT / ".github/rulesets/main.json").read_text(encoding="utf-8"))
    rules = {rule["type"]: rule.get("parameters") for rule in config["rules"]}
    assert config["enforcement"] == "active"
    assert {"required_linear_history", "deletion", "non_fast_forward"} <= rules.keys()
    assert rules["pull_request"]["allowed_merge_methods"] == ["rebase"]
    assert rules["pull_request"]["required_review_thread_resolution"]
    checks = rules["required_status_checks"]
    assert checks["strict_required_status_checks_policy"]
    assert {"context": "ci-gate", "integration_id": 15368} in checks["required_status_checks"]
