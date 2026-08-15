"""Automated regression suite for the IoT protocol stacks + AES module.

Builds the C test binary via `make`, runs it, and parses its PASS/FAIL
output into pytest assertions -- mirroring the CV's description of
"automated regression testing in Python" against firmware-level components.
"""
from __future__ import annotations

import re
import subprocess
from pathlib import Path

import pytest

PROJECT_ROOT = Path(__file__).resolve().parent.parent


@pytest.fixture(scope="session")
def test_binary_output() -> str:
    """Builds and runs the C test suite once per session, returns its stdout."""
    subprocess.run(["make", "clean"], cwd=PROJECT_ROOT, check=True,
                    capture_output=True)
    build = subprocess.run(["make", "test"], cwd=PROJECT_ROOT,
                            capture_output=True, text=True)
    return build.stdout + build.stderr


def _parse_results(output: str) -> list[tuple[str, str]]:
    """Extracts (status, test name) pairs from the C runner's output."""
    return re.findall(r"^(PASS|FAIL): (.+)$", output, re.MULTILINE)


def test_c_suite_builds_and_runs(test_binary_output: str):
    assert "failure(s)" in test_binary_output


def test_c_suite_reports_zero_failures(test_binary_output: str):
    match = re.search(r"(\d+) failure\(s\)", test_binary_output)
    assert match is not None, "could not find failure count in test output"
    assert int(match.group(1)) == 0


@pytest.mark.parametrize("expected_test", [
    "aes_encrypt_block matches FIPS-197 vector",
    "aes_decrypt_block round-trips to plaintext",
    "AES round-trip on telemetry-style payload",
    "proto_init succeeds with valid args",
    "proto_send succeeds after init",
    "proto_send fails before init",
    "rx_callback invoked exactly once",
    "oversized frame rejected with PROTO_ERR_BUFFER_FULL",
])
def test_expected_case_passed(test_binary_output: str, expected_test: str):
    results = dict((name, status) for status, name in _parse_results(test_binary_output))
    assert expected_test in results, f"test case not found in output: {expected_test}"
    assert results[expected_test] == "PASS"


def test_all_reported_cases_passed(test_binary_output: str):
    results = _parse_results(test_binary_output)
    assert len(results) > 0, "no test cases parsed from C runner output"
    failed = [name for status, name in results if status == "FAIL"]
    assert not failed, f"C test cases failed: {failed}"
