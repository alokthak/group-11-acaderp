# group-11
"""Check source-only files and Group 11 naming without external packages."""

import argparse
from pathlib import Path, PurePosixPath
import re
import subprocess
import sys


PROJECT = Path(__file__).resolve().parents[1]
BINARY_SUFFIXES = {
    ".a", ".dll", ".dylib", ".exe", ".gch", ".o", ".obj", ".pch",
    ".pdf", ".png", ".jpg", ".jpeg", ".pyc", ".rar", ".so", ".zip",
}


def validate_file(name, data):
    """Return compliance failures for a repository-relative file and its bytes."""
    path = PurePosixPath(name)
    failures = []
    if path.parts[0] in {"build", "output", "tmp", ".git"}:
        failures.append("generated/internal directory must not be committed")
    if path.name in {"acaderp", "a.out", ".DS_Store"} or path.suffix.lower() in BINARY_SUFFIXES:
        failures.append("generated or non-source file is prohibited")
    if data.startswith((b"\x7fELF", b"\xcf\xfa\xed\xfe", b"\xfe\xed\xfa\xcf",
                        b"\xce\xfa\xed\xfe", b"\xfe\xed\xfa\xce", b"PK\x03\x04")):
        failures.append("binary/archive signature detected")
    try:
        text = data.decode("utf-8")
    except UnicodeDecodeError:
        return failures + ["file must be UTF-8 text; possible binary"]
    if any(ord(char) < 32 and char not in "\t\n\r" for char in text):
        failures.append("non-text control bytes detected; possible binary")

    if path.name == "Makefile" or path.suffix in {".in", ".out"}:
        return failures

    lines = text.splitlines()
    first = lines[0] if lines else ""
    if path.suffix in {".cpp", ".h"}:
        if re.fullmatch(r"grp_11_[A-Za-z][A-Za-z0-9_]*\.(cpp|h)", path.name) is None:
            failures.append("C++ filename must be grp_11_Name.cpp or grp_11_Name.h")
        if first != "// group-11":
            failures.append("first line must be // group-11")
    elif path.suffix == ".md":
        if first != "<!-- group-11 -->":
            failures.append("first line must be <!-- group-11 -->")
    elif path.suffix in {".sh", ".py", ".yml", ".yaml"} or path.name in {".gitignore", ".gitattributes"}:
        comment_line = lines[1] if first.startswith("#!") and len(lines) > 1 else first
        if comment_line != "# group-11":
            failures.append("initial comment must be # group-11 (after shebang if present)")
    else:
        failures.append("unrecognized file format; agree a comment/source policy before adding it")
    return failures


def git_bytes(*args):
    return subprocess.check_output(["git", *args], cwd=PROJECT)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--staged", action="store_true", help="validate index contents before commit")
    args = parser.parse_args()
    if args.staged:
        raw = git_bytes("diff", "--cached", "--name-only", "--diff-filter=ACMR", "-z")
    else:
        raw = git_bytes("ls-files", "--cached", "--others", "--exclude-standard", "-z")
    names = sorted(set(item.decode("utf-8") for item in raw.split(b"\0") if item))
    errors = []
    checked = 0
    for name in names:
        if args.staged:
            entry = git_bytes("ls-files", "--stage", "-z", "--", name)
            mode = entry.split(b" ", 1)[0]
            if mode not in {b"100644", b"100755"}:
                errors.append((name, "staged symlinks/submodules are not source files"))
                continue
            data = git_bytes("show", ":" + name)
        else:
            path = PROJECT / name
            if not path.exists():
                continue
            if path.is_symlink() or not path.is_file():
                errors.append((name, "symlinks/non-files need explicit review"))
                continue
            data = path.read_bytes()
        checked += 1
        errors.extend((name, failure) for failure in validate_file(name, data))
    for name, failure in errors:
        print("FAIL {}: {}".format(name, failure), file=sys.stderr)
    if errors:
        return 1
    print("PASS source-only conventions ({} files{})".format(
        checked, ", staged index" if args.staged else ""))
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, subprocess.CalledProcessError) as error:
        print("Repository check failed: {}".format(error), file=sys.stderr)
        sys.exit(1)
