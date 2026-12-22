#!/usr/bin/env python3
"""Enforce the module boundaries from docs/architecture.md by scanning #include lines.

Each source directory has a list of header patterns it must never include. This keeps core free of
Qt, Windows and engine headers, so it compiles unchanged for Android and in the Linux CI container.
Exit code 1 if any rule is broken.
"""
import re
import sys
from pathlib import Path

INCLUDE = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]')

QT = r"^Q[A-Z]\w*$|^Qt\w*/"
WINDOWS = r"^(windows|winsock2|shlobj|wrl|dxgi\w*|d3d\w*|mmdeviceapi|audioclient)\.h$"
ENGINE = r"^(whisper|ggml\w*|moonshine\w*|onnxruntime\w*)(\.h|\.hpp|/.*)$"
JNI = r"^jni\.h$"

# directory prefix -> patterns that must not be included from files under it
RULES = {
    "src/core": [QT, WINDOWS, ENGINE, JNI],
    "src/worker": [QT, JNI],
    "src/ui": [WINDOWS, ENGINE, JNI],
    "src/platform_win": [QT, ENGINE, JNI],
    "src/app": [ENGINE, JNI],
}


def included_headers(path: Path):
    """Yield (line_number, header) for every #include in the file."""
    for number, line in enumerate(path.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
        match = INCLUDE.match(line)
        if match:
            yield number, match.group(1)


def violations_in_file(path: Path, patterns):
    """Return a list of messages for headers in `path` that match a forbidden pattern."""
    found = []
    for number, header in included_headers(path):
        for pattern in patterns:
            if re.search(pattern, header):
                found.append(f"{path}:{number}: forbidden include <{header}>")
    return found


def source_files(root: Path, prefix: str):
    base = root / prefix
    if not base.exists():
        return []
    return [p for p in base.rglob("*") if p.suffix in {".cpp", ".hpp", ".h", ".cc"}]


def check(root: Path):
    """Check every rule under `root`; return all violation messages."""
    messages = []
    for prefix, patterns in RULES.items():
        for path in source_files(root, prefix):
            messages += violations_in_file(path, patterns)
    return messages


def main(argv):
    root = Path(argv[1]) if len(argv) > 1 else Path(".")
    messages = check(root)
    for message in messages:
        print(message)
    print(f"layer check: {len(messages)} violation(s)")
    return 1 if messages else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
