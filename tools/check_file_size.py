#!/usr/bin/env python3
"""Fail if a source file is longer than the limit (AGENTS.md: files stay under 300 lines; tests under 400).

Long files are where unrelated responsibilities pile up. When this check fails, split the file by
responsibility instead of raising the limit.
"""
import sys
from pathlib import Path

SOURCE_LIMIT = 300
TEST_LIMIT = 400
SUFFIXES = {".cpp", ".hpp", ".h", ".py", ".kt"}


def limit_for(path: Path) -> int:
    """Tests may be longer than production code because test tables are long and flat."""
    is_test = "tests" in path.parts or path.name.startswith("test_")
    return TEST_LIMIT if is_test else SOURCE_LIMIT


def too_long(root: Path):
    """Yield (path, line_count, limit) for every file over its limit."""
    for top in ("src", "tests", "tools", "fuzz"):
        for path in (root / top).rglob("*"):
            if path.suffix in SUFFIXES and path.is_file():
                count = len(path.read_text(encoding="utf-8", errors="replace").splitlines())
                if count > limit_for(path):
                    yield path, count, limit_for(path)


def main(argv):
    root = Path(argv[1]) if len(argv) > 1 else Path(".")
    problems = list(too_long(root))
    for path, count, limit in problems:
        print(f"{path}: {count} lines (limit {limit}); split it by responsibility")
    print(f"file size check: {len(problems)} file(s) over the limit")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
