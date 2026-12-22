"""Tests for tools/check_layers.py: build tiny fake source trees and check what the rules catch."""
from pathlib import Path

import check_layers as cl


def write(root: Path, rel: str, text: str):
    path = root / rel
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def test_clean_core_passes(tmp_path):
    write(tmp_path, "src/core/a.cpp", '#include <vector>\n#include "planner.hpp"\n#include <nlohmann/json.hpp>\n')
    assert cl.check(tmp_path) == []


def test_core_must_not_include_qt_windows_or_engines(tmp_path):
    write(tmp_path, "src/core/a.cpp", "#include <QString>\n#include <windows.h>\n#include <whisper.h>\n#include <jni.h>\n")
    assert len(cl.check(tmp_path)) == 4


def test_ui_may_use_qt_but_not_engines(tmp_path):
    write(tmp_path, "src/ui/w.cpp", "#include <QWidget>\n#include <ggml.h>\n")
    messages = cl.check(tmp_path)
    assert len(messages) == 1 and "ggml.h" in messages[0]


def test_worker_may_use_engines_but_not_qt(tmp_path):
    write(tmp_path, "src/worker/e.cpp", "#include <whisper.h>\n#include <QObject>\n")
    messages = cl.check(tmp_path)
    assert len(messages) == 1 and "QObject" in messages[0]


def test_platform_win_may_use_windows_headers(tmp_path):
    write(tmp_path, "src/platform_win/p.cpp", "#include <windows.h>\n#include <dxgi1_6.h>\n")
    assert cl.check(tmp_path) == []


def test_the_real_repo_is_clean():
    assert cl.check(Path(__file__).resolve().parent.parent) == []
