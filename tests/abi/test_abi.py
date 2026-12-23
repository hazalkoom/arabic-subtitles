"""Calls the shared library through its C interface from Python (ctypes).

This is the proof that a second language can use the core: same JSON in, same JSON out.
SUBSCORE_LIB points at the built libsubscore (CTest sets it).
"""
import ctypes
import json
import os

import pytest

LIB_PATH = os.environ.get("SUBSCORE_LIB")
pytestmark = pytest.mark.skipif(not LIB_PATH, reason="SUBSCORE_LIB not set")

BUF_SIZE = 65536


@pytest.fixture(scope="module")
def lib():
    lib = ctypes.CDLL(LIB_PATH)
    for name in ("subs_plan", "subs_pack_windows"):
        fn = getattr(lib, name)
        fn.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_int]
        fn.restype = ctypes.c_int
    lib.subs_abi_version.restype = ctypes.c_int
    return lib


def call(lib, name, payload):
    buf = ctypes.create_string_buffer(BUF_SIZE)
    n = getattr(lib, name)(json.dumps(payload).encode("utf-8"), buf, BUF_SIZE)
    return n, (json.loads(buf.raw[:n].decode("utf-8")) if n >= 0 else None)


def test_abi_version(lib):
    assert lib.subs_abi_version() == 1


def test_plan_for_a_celeron(lib):
    n, plan = call(lib, "subs_plan", {"isa": "sse42", "physical_cores": 2, "ram_mb": 3800})
    assert n > 0
    assert plan["tier"] == "T0 Legacy"
    assert plan["file"]["overnight_quant"] == "q4_0"


def test_plan_rejects_old_windows(lib):
    _, plan = call(lib, "subs_plan", {"os_build": 7601})
    assert plan["tier"] == "Unsupported"


def test_pack_windows(lib):
    segs = [[i * 3500, i * 3500 + 3000] for i in range(100)]
    _, out = call(lib, "subs_pack_windows", {"segments": segs})
    assert len(out["windows"]) == 13


def test_bad_json_returns_an_error_code(lib):
    buf = ctypes.create_string_buffer(64)
    assert lib.subs_plan(b"{broken", buf, 64) == -1


def test_bad_numbers_are_rejected_before_conversion(lib):
    assert call(lib, "subs_plan", {"physical_cores": 2**32 + 2}) == (-1, None)
    assert call(lib, "subs_pack_windows", {"segments": [[411e99, 73000]]}) == (-1, None)
    assert call(lib, "subs_pack_windows", {"segments": [[1, 5], [4, 6]]}) == (-1, None)
    assert call(lib, "subs_pack_windows", {"segments": [], "max_window_ms": 1000.5}) == (-1, None)
