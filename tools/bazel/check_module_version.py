#!/usr/bin/env python3
"""Verify that MODULE.bazel matches the CMake project version.

MODULE.bazel is generated from cmake/MODULE.bazel.in during CMake configure.
This check catches a stale committed copy (for example, after bumping the
version in CMakeLists.txt for a release). It also checks that the nested BCR
test module pins the same dependency versions and Bazel version as the root.
"""
from __future__ import annotations

import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
NESTED_MODULE = ROOT / "tests" / "bcr_test_module" / "MODULE.bazel"


def parse_bazel_dep_versions(module_text: str) -> dict[str, str]:
    deps: dict[str, str] = {}
    for match in re.finditer(r"bazel_dep\((.*?)\)", module_text, re.DOTALL):
        body = match.group(1)
        name_match = re.search(r'name\s*=\s*"([^"]+)"', body)
        version_match = re.search(r'version\s*=\s*"([^"]+)"', body)
        if name_match and version_match:
            deps[name_match.group(1)] = version_match.group(1)
    return deps


def main() -> int:
    cmake_text = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    module_text = (ROOT / "MODULE.bazel").read_text(encoding="utf-8")

    cmake_match = re.search(
        r"project\(\s*bitserializer.*?\bVERSION\s+([0-9]+\.[0-9]+\.[0-9]+)",
        cmake_text,
        re.DOTALL,
    )
    module_match = re.search(
        r'^[ \t]*version[ \t]*=[ \t]*"([^"]+)"',
        module_text,
        re.MULTILINE,
    )

    if not cmake_match or not module_match:
        print("Could not determine the version from CMakeLists.txt or MODULE.bazel", file=sys.stderr)
        return 2

    cmake_version = cmake_match.group(1)
    module_version = module_match.group(1)
    if cmake_version != module_version:
        print(
            f"MODULE.bazel version ({module_version}) does not match CMakeLists.txt ({cmake_version}); "
            "run CMake to regenerate MODULE.bazel and commit it",
            file=sys.stderr,
        )
        return 1

    print(f"MODULE.bazel version matches CMakeLists.txt ({cmake_version})")

    if not NESTED_MODULE.is_file():
        print("tests/bcr_test_module/MODULE.bazel is missing", file=sys.stderr)
        return 1
    root_deps = parse_bazel_dep_versions(module_text)
    nested_deps = parse_bazel_dep_versions(NESTED_MODULE.read_text(encoding="utf-8"))
    mismatches: list[str] = []
    checked = 0
    for name, nested_version in sorted(nested_deps.items()):
        if name == "bitserializer":
            continue
        checked += 1
        root_version = root_deps.get(name)
        if root_version is None:
            mismatches.append(f"{name} ({nested_version}) is not declared in MODULE.bazel")
        elif root_version != nested_version:
            mismatches.append(f"{name}: test module pins {nested_version}, MODULE.bazel has {root_version}")
    if mismatches:
        print("tests/bcr_test_module/MODULE.bazel dependency versions do not match MODULE.bazel:", file=sys.stderr)
        for item in mismatches:
            print(f"  {item}", file=sys.stderr)
        return 1
    print(f"tests/bcr_test_module/MODULE.bazel dependency versions match MODULE.bazel ({checked} checked)")

    root_bazelversion = ROOT / ".bazelversion"
    nested_bazelversion = ROOT / "tests" / "bcr_test_module" / ".bazelversion"
    if not root_bazelversion.is_file():
        print(".bazelversion is missing", file=sys.stderr)
        return 1
    if not nested_bazelversion.is_file():
        print("tests/bcr_test_module/.bazelversion is missing", file=sys.stderr)
        return 1
    root_pin = root_bazelversion.read_text(encoding="utf-8").strip()
    nested_pin = nested_bazelversion.read_text(encoding="utf-8").strip()
    if root_pin != nested_pin:
        print(
            f"tests/bcr_test_module/.bazelversion ({nested_pin}) does not match .bazelversion ({root_pin})",
            file=sys.stderr,
        )
        return 1
    print(f"tests/bcr_test_module/.bazelversion matches .bazelversion ({root_pin})")

    return 0


if __name__ == "__main__":
    sys.exit(main())
