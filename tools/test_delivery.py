"""Keep expensive jobs off PRs and publishing out of validation jobs."""
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[1]


def workflow(name: str) -> dict:
    path = ROOT / ".github/workflows" / f"{name}.yml"
    document = yaml.safe_load(path.read_text(encoding="utf-8"))
    if True in document:  # PyYAML can treat 'on' as a boolean.
        document["on"] = document.pop(True)
    return document


def test_write_permissions_are_scoped() -> None:
    allowed = {
        ("docs", "pages"): {"pages", "id-token"},
        ("docker", "publish"): {"packages"},
        ("release", "publish"): {"contents", "id-token", "attestations"},
    }
    for name in ("docs", "docker", "release", "nightly"):
        spec = workflow(name)
        assert spec["permissions"] == {"contents": "read"}
        for key, job in spec["jobs"].items():
            permissions = job.get("permissions", spec["permissions"])
            assert {k for k, v in permissions.items() if v == "write"} == allowed.get((name, key), set())
            assert job["timeout-minutes"] > 0
            assert "self-hosted" not in str(job["runs-on"])


def test_manual_publication_requires_validated_main() -> None:
    cases = [("docs", "check", "pages", "deploy_pages"), ("docker", "validate", "publish", "publish_image")]
    for name, validate, publish, flag in cases:
        spec = workflow(name)
        option = spec["on"]["workflow_dispatch"]["inputs"][flag]
        assert option["type"] == "boolean" and option["default"] is False
        job = spec["jobs"][publish]
        assert job["needs"] == validate and "if" not in spec["jobs"][validate]
        assert "||" not in job["if"]
        assert {term.strip() for term in job["if"].split("&&")} == {
            "github.event_name == 'workflow_dispatch'", "github.ref == 'refs/heads/main'",
            "github.repository == 'hazalkoom/arabic-subtitles'", f"inputs.{flag}",
        }


def test_validation_covers_changes_to_inputs() -> None:
    inputs = {
        "docs": {
            "docs/**", "**/*.md", "src/**", "Doxyfile", ".markdownlint-cli2.yaml",
            "tests/**", "tools/**", ".github/workflows/**", "docker/**", ".devcontainer/**",
        },
        "docker": {"docker/**", ".devcontainer/**", "tools/requirements.txt"},
    }
    for name, paths in inputs.items():
        events = workflow(name)["on"]
        assert set(events) == {"push", "pull_request", "workflow_dispatch"}
        assert events["push"]["branches"] == ["main"]
        for event in ("push", "pull_request"):
            assert paths | {f".github/workflows/{name}.yml"} <= set(events[event]["paths"])


def test_nightly_and_release_triggers() -> None:
    assert set(workflow("nightly")["on"]) == {"schedule", "workflow_dispatch"}
    release = workflow("release")
    assert release["on"] == {"push": {"tags": ["v*"]}}
    assert release["jobs"]["build"]["needs"] == "validate"
    assert set(release["jobs"]["publish"]["needs"]) == {"validate", "build"}


def test_release_stays_a_draft_and_builds_the_validated_commit() -> None:
    jobs = workflow("release")["jobs"]
    checkout, = [s for s in jobs["build"]["steps"] if s.get("uses", "").startswith("actions/checkout@")]
    assert checkout["with"]["ref"] == "${{ needs.validate.outputs.commit }}"
    draft, = [s["run"] for s in jobs["publish"]["steps"] if "gh release create" in s.get("run", "")]
    assert "flags=(--draft --verify-tag " in draft
    assert 'gh release create "$TAG" artifacts/* --repo "$GITHUB_REPOSITORY" "${flags[@]}"' in draft
