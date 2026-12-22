"""Tests for tools/check_file_size.py."""
from pathlib import Path

import check_file_size as cfs


def make(root: Path, rel: str, lines: int):
    path = root / rel
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("x\n" * lines, encoding="utf-8")


def test_short_files_pass(tmp_path):
    make(tmp_path, "src/core/a.cpp", 299)
    assert list(cfs.too_long(tmp_path)) == []


def test_long_source_file_is_reported(tmp_path):
    make(tmp_path, "src/core/a.cpp", 301)
    assert [p.name for p, _, _ in cfs.too_long(tmp_path)] == ["a.cpp"]


def test_tests_get_a_higher_limit(tmp_path):
    make(tmp_path, "tests/unit/test_a.cpp", 350)
    make(tmp_path, "tests/unit/test_b.cpp", 401)
    assert [p.name for p, _, _ in cfs.too_long(tmp_path)] == ["test_b.cpp"]


def test_the_real_repo_is_within_limits():
    assert list(cfs.too_long(Path(__file__).resolve().parent.parent)) == []
