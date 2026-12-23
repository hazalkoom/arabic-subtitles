#!/usr/bin/env python3
"""Check that a commit message or a PR title follows
Conventional Commits: `type(scope)!: subject`.

Usage:  check_commit_msg.py "feat(core): add window packer"
        check_commit_msg.py .git/COMMIT_EDITMSG       (as a commit-msg hook, see .pre-commit-config.yaml)
        PR_TITLE="..." check_commit_msg.py          (CI passes the title through the environment so
                                                      that a hostile title can never run as shell code)
Exit code 1 and an explanation if the message is rejected.
"""
import os
import re
import sys
from pathlib import Path

TYPES = ("feat", "fix", "perf", "refactor", "test", "docs", "build", "ci", "chore", "revert")
MAX_FIRST_LINE = 72
PATTERN = re.compile(r"^(?P<type>[a-z]+)(\((?P<scope>[a-z0-9][a-z0-9/_-]*)\))?(?P<breaking>!)?: (?P<subject>.+)$")


def problems(message: str) -> list[str]:
    """Return a list of human-readable problems; empty means the message is fine."""
    first_line = message.strip().splitlines()[0] if message.strip() else ""
    if first_line.startswith(("Merge ", "Revert \"", "fixup! ", "squash! ")):
        return []
    found = []
    match = PATTERN.match(first_line)
    if not match:
        return [f"not in the form 'type(scope): subject': {first_line!r}"]
    if match.group("type") not in TYPES:
        found.append(f"unknown type {match.group('type')!r}; use one of {', '.join(TYPES)}")
    if len(first_line) > MAX_FIRST_LINE:
        found.append(f"first line is {len(first_line)} characters; the limit is {MAX_FIRST_LINE}")
    subject = match.group("subject")
    if subject.endswith("."):
        found.append("subject must not end with a period")
    if subject[0].isupper():
        found.append("subject must start with a lower-case letter")
    return found


def retained_problems(subject: str) -> list[str]:
    """Reject temporary hook exceptions in a PR title or retained commit subject."""
    if not PATTERN.fullmatch(subject) or subject != subject.strip():
        return ["expected a Conventional Commit subject"]
    return problems(subject)


def read_message(argv):
    """The message from argv (text, or the path git passes to a commit-msg hook) or from PR_TITLE."""
    if len(argv) <= 1:
        return os.environ.get("PR_TITLE", "")
    candidate = Path(argv[1])
    return candidate.read_text(encoding="utf-8") if candidate.is_file() else argv[1]


def main(argv):
    if argv[1:] == ["--subjects"]:
        subjects = sys.stdin.read().splitlines()
        errors = [f"commit {i}: {err}" for i, line in enumerate(subjects, 1) for err in retained_problems(line)]
        if not subjects:
            errors.append("empty pull request commit range")
    elif len(argv) == 1:
        errors = retained_problems(read_message(argv))
    else:
        errors = problems(read_message(argv))
    for error in errors:
        print(f"commit message: {error}")
    if errors:
        print("See docs/contributing.md, section 'Commits'.")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
