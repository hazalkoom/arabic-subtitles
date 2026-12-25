"""Exercise the release payload and fail closed before exposing any bundle."""
import subprocess
import sys
import tarfile
from pathlib import Path

import pytest

import package_core as core

NOTICES = {
    "VERSION": "VERSION", "LICENSE": "LICENSE", "THIRD_PARTY.md": "THIRD_PARTY.md",
    "docs/bindings.md": "docs/bindings.md", "include/core_c.h": "src/core/core_c.h",
}
TARGETS = [
    ("linux-x64", "release", "lib/libsubscore.so", "libsubscore.so"),
    ("windows-x64", "windows", "bin/subscore.dll", "Release/subscore.dll"),
]


@pytest.fixture
def package_tree(tmp_path, monkeypatch) -> Path:
    monkeypatch.setattr(core, "ROOT", tmp_path)
    monkeypatch.setattr(core, "validate_host", lambda target: None)
    sources = list(NOTICES.values()) + ["build/windows/Release/subscore.lib"]
    sources += [f"build/{build}/{binary}" for _, build, _, binary in TARGETS]
    sources += [f"build/{build}/_deps/json-src/LICENSE.MIT" for _, build, _, _ in TARGETS]
    for relative in sources:
        path = tmp_path / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(b"0.1.0\n" if relative == "VERSION" else relative.encode())
    return tmp_path


@pytest.mark.parametrize("target,build,destination,binary", TARGETS)
def test_archive_contains_verified_payload(package_tree, monkeypatch, target, build, destination, binary) -> None:
    root, checked = package_tree, []
    monkeypatch.setenv("PYTEST_ADDOPTS", "--collect-only")

    def run(command, **kwargs):
        env = kwargs["env"]
        assert "PYTEST_ADDOPTS" not in env and env["PYTEST_DISABLE_PLUGIN_AUTOLOAD"] == "1"
        assert env["PYTHONDONTWRITEBYTECODE"] == "1"
        library = Path(env["SUBSCORE_LIB"])
        assert library.is_absolute() and library.is_relative_to(root / "dist")
        assert library.read_bytes() == (root / f"build/{build}/{binary}").read_bytes()
        assert command == [sys.executable, "-m", "pytest", "-q", "-p", "no:cacheprovider", str(root / "tests/abi")]
        assert kwargs["cwd"] == library.parent and kwargs["check"]
        assert kwargs["timeout"] == core.ABI_TIMEOUT_SECONDS
        assert not list((root / "dist").glob("*.tar.gz"))
        checked.append(library)

    monkeypatch.setattr(core.subprocess, "run", run)
    monkeypatch.setattr(core, "check_native", lambda target, root: None)
    archive = core.package(target, "v0.1.0")
    expected = {**NOTICES, destination: f"build/{build}/{binary}"}
    expected["licenses/nlohmann-json-LICENSE.MIT"] = f"build/{build}/_deps/json-src/LICENSE.MIT"
    if target == "windows-x64":
        expected["lib/subscore.lib"] = "build/windows/Release/subscore.lib"
    with tarfile.open(archive, "r:gz") as bundle:
        files = {m.name: bundle.extractfile(m).read() for m in bundle.getmembers() if m.isfile()}
    prefix = f"arabic-subtitles-v0.1.0-{target}"
    assert files == {f"{prefix}/{name}": (root / source).read_bytes() for name, source in expected.items()}
    assert archive == root / "dist" / f"{prefix}.tar.gz"
    assert len(checked) == 1 and not checked[0].exists()


@pytest.mark.parametrize("stage", ["configure", "build", "ctest"])
def test_native_failure_prevents_archive(package_tree, monkeypatch, stage) -> None:
    def run(command, **kwargs):
        assert kwargs["check"] and kwargs["timeout"] > 0
        step = "ctest" if command[0] == "ctest" else "build" if "--build" in command else "configure"
        if step == "ctest":
            assert 0 < int(command[command.index("--timeout") + 1]) < kwargs["timeout"]
        if step == stage:
            raise subprocess.CalledProcessError(1, command)

    monkeypatch.setattr(core, "check_abi", lambda path: None)
    monkeypatch.setattr(core.subprocess, "run", run)
    monkeypatch.setattr(core.shutil, "make_archive", lambda *args: pytest.fail("archive attempted"))
    with pytest.raises(subprocess.CalledProcessError):
        core.package("linux-x64", "v0.1.0")
    assert list((package_tree / "dist").iterdir()) == []


def test_abi_failure_prevents_archive(package_tree, monkeypatch) -> None:
    def fail(command, **kwargs):
        raise subprocess.CalledProcessError(1, command)

    monkeypatch.setattr(core.subprocess, "run", fail)
    monkeypatch.setattr(core.shutil, "make_archive", lambda *args: pytest.fail("archive attempted"))
    with pytest.raises(subprocess.CalledProcessError):
        core.package("linux-x64", "v0.1.0")
    assert list((package_tree / "dist").iterdir()) == []


@pytest.mark.parametrize("tag", ["v0.1.0", "v0.1.0-rc.1", "v0.1.0-rc.12"])
def test_valid_tags(package_tree, tag) -> None:
    assert core.package_name("linux-x64", tag) == f"arabic-subtitles-{tag}-linux-x64"


@pytest.mark.parametrize("tag", ["0.1.0", "v0.2.0", "v0.1.0-rc.0", "v0.1.0-rc.01", "v0.1.0-other", "v0.1.0/../x"])
def test_invalid_tags_do_not_create_output(package_tree, tag) -> None:
    with pytest.raises(ValueError, match="tag must be"):
        core.package("linux-x64", tag)
    assert not (package_tree / "dist").exists()


@pytest.mark.parametrize("version", ["01.1.0", "0.01.0", "0.1.00", "0.1", "0.1.0-rc.1"])
def test_invalid_versions_do_not_create_output(package_tree, version) -> None:
    (package_tree / "VERSION").write_text(version, encoding="utf-8")
    with pytest.raises(ValueError, match="VERSION"):
        core.package("linux-x64", f"v{version}")
    assert not (package_tree / "dist").exists()


@pytest.mark.parametrize("missing", [True, False])
def test_binary_required(package_tree, monkeypatch, missing) -> None:
    binary = package_tree / "build/release/libsubscore.so"
    if missing:
        binary.unlink()
    else:
        binary.write_bytes(b"")
    monkeypatch.setattr(core, "check_abi", lambda path: pytest.fail("incomplete package"))
    with pytest.raises(ValueError, match="libsubscore.so"):
        core.package("linux-x64", "v0.1.0")
    assert not list((package_tree / "dist").glob("*"))


def test_previous_bundle_is_preserved(package_tree) -> None:
    archive = package_tree / "dist/arabic-subtitles-v0.1.0-linux-x64.tar.gz"
    archive.parent.mkdir()
    archive.write_bytes(b"previous")
    with pytest.raises(FileExistsError):
        core.package("linux-x64", "v0.1.0")
    assert archive.read_bytes() == b"previous"


@pytest.mark.parametrize("system,machine", [("Linux", "arm64"), ("Windows", "AMD64"), ("Darwin", "x86_64")])
def test_reject_cross_packaging(monkeypatch, system, machine) -> None:
    monkeypatch.setattr(core.platform, "system", lambda: system)
    monkeypatch.setattr(core.platform, "machine", lambda: machine)
    with pytest.raises(ValueError, match="native"):
        core.validate_host("linux-x64")
