"""Bundle the native shared core only after testing the staged library."""
import argparse
import logging
import os
import platform
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ABI_TIMEOUT_SECONDS = 60
NATIVE_TIMEOUT_SECONDS = 120  # Allow for Visual Studio compiler detection on a cold runner.
CLIENT_TIMEOUT_SECONDS = 30  # Let CTest stop a stalled client before the outer runner timeout.
TARGETS = {"linux-x64": "Linux", "windows-x64": "Windows"}


def validate_host(target: str) -> None:
    """Reject cross-packaging and 32-bit interpreters before staging files."""
    x64 = platform.machine().lower() in {"x86_64", "amd64"} and sys.maxsize > 2**32
    if not x64 or TARGETS.get(target) != platform.system():
        raise ValueError(f"expected a native {target} build host and Python")


def package_name(target: str, tag: str) -> str:
    """Use only the checked-in version or a numbered release candidate."""
    version = (ROOT / "VERSION").read_text(encoding="utf-8").removesuffix("\n")
    if target not in TARGETS:
        raise ValueError("unknown package target")
    if not re.fullmatch(r"(?:0|[1-9][0-9]*)(?:\.(?:0|[1-9][0-9]*)){2}", version):
        raise ValueError("invalid VERSION; expected major.minor.patch")
    if not re.fullmatch(rf"v{re.escape(version)}(?:-rc\.[1-9][0-9]*)?", tag):
        raise ValueError(f"tag must be v{version} or v{version}-rc.N")
    return f"arabic-subtitles-{tag}-{target}"


def stage(target: str, directory: Path) -> Path:
    """Copy the allowlisted payload and return its staged shared library."""
    windows = target == "windows-x64"
    build = ROOT / "build" / ("windows" if windows else "release")
    library = "bin/subscore.dll" if windows else "lib/libsubscore.so"
    files = {name: ROOT / name for name in ("VERSION", "LICENSE", "THIRD_PARTY.md", "docs/bindings.md")}
    files[library] = build / ("Release/subscore.dll" if windows else "libsubscore.so")
    files["include/core_c.h"] = ROOT / "src/core/core_c.h"
    files["licenses/nlohmann-json-LICENSE.MIT"] = build / "_deps/json-src/LICENSE.MIT"
    if windows:
        files["lib/subscore.lib"] = build / "Release/subscore.lib"
    for relative, source in files.items():
        if not source.is_file() or not source.stat().st_size:
            raise ValueError(f"missing or empty input: {relative}")
        destination = directory / relative
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, destination)
    return directory / library


def check_abi(library: Path) -> None:
    """Load the staged file directly; CTest would select the build tree."""
    env = dict(os.environ, SUBSCORE_LIB=str(library), PYTHONDONTWRITEBYTECODE="1", PYTEST_DISABLE_PLUGIN_AUTOLOAD="1")
    env.pop("PYTEST_ADDOPTS", None)
    env.pop("PYTEST_PLUGINS", None)
    args = [sys.executable, "-m", "pytest", "-q", "-p", "no:cacheprovider", str(ROOT / "tests/abi")]
    subprocess.run(args, env=env, cwd=library.parent, timeout=ABI_TIMEOUT_SECONDS, check=True)


def check_native(target: str, root: Path) -> None:
    """Build and run an independent C++17 client using only staged SDK files."""
    build = root.parent / "consumer-build"
    generator = ["-G", "Visual Studio 17 2022", "-A", "x64"] if target == "windows-x64" else ["-G", "Ninja"]
    configure = ["cmake", "-S", ROOT / "tests/package", "-B", build, *generator,
                 "-DCMAKE_BUILD_TYPE=Release", f"-DPACKAGE_ROOT:PATH={root.as_posix()}"]
    compile_client = ["cmake", "--build", build, "--config", "Release"]
    run = ["ctest", "--test-dir", build, "-C", "Release", "--no-tests=error", "--output-on-failure",
           "--timeout", str(CLIENT_TIMEOUT_SECONDS)]
    for command in (configure, compile_client, run):
        subprocess.run(command, cwd=root.parent, check=True, timeout=NATIVE_TIMEOUT_SECONDS)


def package(target: str, tag: str) -> Path:
    """Create a new archive in dist without replacing any previous result."""
    name = package_name(target, tag)
    validate_host(target)
    dist = ROOT / "dist"
    dist.mkdir(exist_ok=True)
    archive = dist / f"{name}.tar.gz"
    if archive.exists():
        raise FileExistsError(archive)
    with tempfile.TemporaryDirectory(dir=dist) as temporary:
        root = Path(temporary) / name
        check_abi(stage(target, root))
        check_native(target, root)
        bundle = shutil.make_archive(str(Path(temporary) / name), "gztar", temporary, name)
        # A same-volume hard link publishes the complete file only if the name is still free.
        os.link(bundle, archive)
    return archive


def main() -> int:
    """Package a native build using an explicit tag or a local smoke version."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("target", choices=TARGETS)
    parser.add_argument("--tag")
    args = parser.parse_args()
    try:
        tag = args.tag if args.tag is not None else "v" + (ROOT / "VERSION").read_text(encoding="utf-8").strip()
        archive = package(args.target, tag)
    except (ValueError, OSError, subprocess.SubprocessError, shutil.Error) as error:
        logging.error("packaging failed: %s", error)
        return 1
    logging.info("created %s", archive.name)
    return 0


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
