"""Tests for tools/check_commit_msg.py."""
import pytest

from check_commit_msg import problems


@pytest.mark.parametrize("message", [
    "feat(core): add window packer",
    "fix: stop the worker leaking file handles",
    "refactor(planner)!: rename Tier values",
    "docs(adr): record the worker-process decision",
    "ci: pin actions by commit sha",
    "Merge branch 'main' into feat/x",
])
def test_good_messages_pass(message):
    assert problems(message) == []


@pytest.mark.parametrize("message", [
    "Added window packer",
    "feature(core): add window packer",
    "feat(core): Add window packer",
    "feat(core): add window packer.",
    "feat(core): " + "x" * 80,
    "",
])
def test_bad_messages_are_rejected(message):
    assert problems(message) != []


def test_a_message_file_is_read_like_a_commit_msg_hook(tmp_path):
    from check_commit_msg import main
    good = tmp_path / "COMMIT_EDITMSG"
    good.write_text("feat(core): add logger\n\nbody text\n", encoding="utf-8")
    assert main(["check_commit_msg.py", str(good)]) == 0
    bad = tmp_path / "BAD_MSG"
    bad.write_text("Added logger\n", encoding="utf-8")
    assert main(["check_commit_msg.py", str(bad)]) == 1


@pytest.mark.parametrize("subject", ["fixup! feat: add job", "squash! test: add cases", "Merge branch 'main'", 'Revert "x"'])
def test_temporary_subjects_cannot_land(subject: str) -> None:
    from check_commit_msg import retained_problems
    assert retained_problems(subject)


def test_retained_subject_accepts_conventional_revert() -> None:
    from check_commit_msg import retained_problems
    assert not retained_problems("revert(ci): restore job")


def test_retained_range_rejects_hidden_fixups_and_empty_input(monkeypatch) -> None:
    import io
    import sys
    from check_commit_msg import main
    for text, status in [("", 1), ("fix: pass\nfixup! fix: pass\n", 1), ("feat: plan\ntest: plan\n", 0)]:
        monkeypatch.setattr(sys, "stdin", io.StringIO(text))
        assert main(["check_commit_msg.py", "--subjects"]) == status
