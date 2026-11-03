# group-11
"""Regression cases for the no-binaries and naming guard."""

import importlib.util
import contextlib
import io
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest import mock


CHECKER = Path(__file__).resolve().parents[2] / "tools/check_repository.py"
SPEC = importlib.util.spec_from_file_location("group11_repository_check", CHECKER)
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class SourceGuardTests(unittest.TestCase):
    def test_expected_outputs_are_allowed_without_group_comment(self):
        self.assertEqual(MODULE.validate_file("tests/T10.out", b"GPA 1 8.13\n"), [])

    def test_binary_disguised_as_expected_output_is_rejected(self):
        self.assertTrue(MODULE.validate_file("tests/T10.out", b"\x7fELF\x00binary"))

    def test_extensionless_build_product_is_rejected(self):
        self.assertTrue(MODULE.validate_file("acaderp", b"not source"))

    def test_invalid_cpp_filename_is_rejected(self):
        self.assertTrue(MODULE.validate_file("src/Grade.cpp", b"// group-11\n"))

    def test_correct_cpp_name_still_requires_initial_comment(self):
        self.assertTrue(MODULE.validate_file("src/grp_11_Grade.cpp", b"#include <string>\n"))

    def test_shell_shebang_precedes_group_comment(self):
        self.assertEqual(MODULE.validate_file("run_tests.sh", b"#!/bin/sh\n# group-11\n"), [])

    def test_crlf_test_input_is_permitted(self):
        self.assertEqual(MODULE.validate_file("tests/smoke/crlf.in", b"# ignored\r\n\r\n"), [])

    def test_source_under_build_directory_is_rejected(self):
        self.assertTrue(MODULE.validate_file("build/grp_11_Test.cpp", b"// group-11\n"))

    def test_staged_check_reads_index_instead_of_unstaged_fix(self):
        with tempfile.TemporaryDirectory(prefix="group-11-guard-") as directory:
            root = Path(directory)
            subprocess.run(["git", "init", "-q", str(root)], check=True)
            readme = root / "README.md"
            readme.write_text("missing initial group comment\n", encoding="utf-8")
            subprocess.run(["git", "-C", str(root), "add", "README.md"], check=True)
            readme.write_text("<!-- group-11 -->\nfixed only in working tree\n", encoding="utf-8")
            with mock.patch.object(MODULE, "PROJECT", root), \
                    mock.patch("sys.argv", ["check_repository.py", "--staged"]), \
                    contextlib.redirect_stdout(io.StringIO()), \
                    contextlib.redirect_stderr(io.StringIO()):
                self.assertEqual(MODULE.main(), 1)

    def test_unstaged_bad_edit_does_not_change_valid_staged_blob(self):
        with tempfile.TemporaryDirectory(prefix="group-11-guard-") as directory:
            root = Path(directory)
            subprocess.run(["git", "init", "-q", str(root)], check=True)
            readme = root / "README.md"
            readme.write_text("<!-- group-11 -->\nvalid staged source\n", encoding="utf-8")
            subprocess.run(["git", "-C", str(root), "add", "README.md"], check=True)
            readme.write_bytes(b"\x00bad unstaged bytes")
            with mock.patch.object(MODULE, "PROJECT", root), \
                    mock.patch("sys.argv", ["check_repository.py", "--staged"]), \
                    contextlib.redirect_stdout(io.StringIO()), \
                    contextlib.redirect_stderr(io.StringIO()):
                self.assertEqual(MODULE.main(), 0)

    def test_staged_fixture_symlink_is_rejected(self):
        with tempfile.TemporaryDirectory(prefix="group-11-guard-") as directory:
            root = Path(directory)
            subprocess.run(["git", "init", "-q", str(root)], check=True)
            (root / "T10.out").symlink_to("/outside/expected-output")
            subprocess.run(["git", "-C", str(root), "add", "T10.out"], check=True)
            with mock.patch.object(MODULE, "PROJECT", root), \
                    mock.patch("sys.argv", ["check_repository.py", "--staged"]), \
                    contextlib.redirect_stdout(io.StringIO()), \
                    contextlib.redirect_stderr(io.StringIO()):
                self.assertEqual(MODULE.main(), 1)


if __name__ == "__main__":
    unittest.main()
