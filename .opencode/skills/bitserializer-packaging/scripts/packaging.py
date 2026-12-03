#!/usr/bin/env python3
"""Cross-platform packaging helpers for BitSerializer.

Subcommands:
  preflight        Read-only checks for the repository and local package forks.
  about            Read the public GitHub About metadata.
  hashes           Download release archives and print vcpkg/Conan/BCR hashes.
  vcpkg            Install the local port and run tests/acceptance_tests.
  conan            Run the Conan recipe matrix (conan create).
  conan-acceptance Run tests/acceptance_tests against a created Conan package.
  bcr              Validate a BCR module and optionally build a local consumer.
"""

from __future__ import annotations

import argparse
import base64
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import urllib.error
import urllib.request
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable, Sequence

REPO_ROOT = Path(__file__).resolve().parents[4]
USER_AGENT = "BitSerializer-packaging-skill"


@dataclass(frozen=True)
class VersionCapabilities:
    version: str
    archive_options: tuple[str, ...]
    compiled_options: frozenset[str]
    fast_float: bool
    missing_recipe_options: tuple[str, ...]
    orphan_recipe_options: tuple[str, ...]

    def profiles(self) -> dict[str, dict[str, bool]]:
        profiles: dict[str, dict[str, bool]] = {"core": {}}
        for option in self.archive_options:
            profiles[option.removeprefix("with_")] = {option: True}

        compiled = [option for option in self.archive_options if option in self.compiled_options]
        if compiled:
            compiled_profile = {option: True for option in compiled}
            profiles["compiled"] = compiled_profile.copy()
            profiles["builtin"] = compiled_profile.copy()

        all_archives = {option: True for option in self.archive_options}
        profiles["all"] = all_archives
        if self.fast_float:
            profiles["fast-off"] = {"with_fast_float": False}
            profiles["all-fast-off"] = {**all_archives, "with_fast_float": False}
        return profiles


def log(message: str = "") -> None:
    print(message, flush=True)


def load_local_env() -> None:
    path = Path(__file__).resolve().parent.parent / "references" / "local.md"
    if not path.is_file():
        return
    for line in read_text(path).splitlines():
        match = re.match(r"\s*\$env:([A-Za-z_][A-Za-z0-9_]*)\s*=\s*['\"]([^'\"]*)['\"]", line)
        if match and not os.environ.get(match.group(1)):
            os.environ[match.group(1)] = match.group(2)


def die(message: str) -> "NoReturn":
    log(f"error: {message}")
    raise SystemExit(1)


def run(
    command: Sequence[object],
    *,
    cwd: Path | None = None,
    dry_run: bool = False,
    capture: bool = False,
    check: bool = True,
) -> subprocess.CompletedProcess[str] | None:
    parts = [str(part) for part in command]
    log("> " + " ".join(parts))
    if dry_run:
        return None
    return subprocess.run(
        parts,
        cwd=str(cwd) if cwd else None,
        check=check,
        text=True,
        capture_output=capture,
    )


def output(command: Sequence[object], *, cwd: Path | None = None) -> str:
    parts = [str(part) for part in command]
    result = subprocess.run(parts, cwd=str(cwd) if cwd else None, check=True, text=True, capture_output=True)
    return result.stdout.strip()


def find_tool(name: str, candidates: Iterable[str | Path] = ()) -> Path | None:
    found = shutil.which(name)
    if found:
        return Path(found)
    for candidate in candidates:
        if candidate and Path(candidate).is_file():
            return Path(candidate)
    return None


def require_tool(name: str) -> Path:
    tool = find_tool(name)
    if not tool:
        die(f"required tool not found: {name}")
    return tool


def repo_root(value: str | None) -> Path:
    if value:
        return Path(value).resolve()
    return REPO_ROOT


def read_text(path: Path) -> str:
    return path.read_text(encoding="utf-8-sig")


def read_cmake_version(root: Path) -> str | None:
    path = root / "CMakeLists.txt"
    if not path.is_file():
        return None
    match = re.search(
        r"project\s*\(\s*bitserializer\s+VERSION\s+(\d+\.\d+\.\d+)",
        read_text(path),
        re.IGNORECASE | re.DOTALL,
    )
    return match.group(1) if match else None


def package_version(root: Path) -> str:
    version = read_cmake_version(root)
    if not version:
        die("cannot read the project version from CMakeLists.txt")
    return ".".join(version.split(".")[:2])


def bcr_version(root: Path) -> str:
    version = read_cmake_version(root)
    if not version:
        die("cannot read the project version from CMakeLists.txt")
    return version


def version_tuple(value: str) -> tuple[int, ...]:
    return tuple(int(part) for part in re.findall(r"\d+", value)[:3])


def git(args: Sequence[str], *, cwd: Path, check: bool = True) -> str:
    result = subprocess.run(["git", *args], cwd=str(cwd), text=True, capture_output=True, check=False)
    if check and result.returncode != 0:
        die(f"git {' '.join(args)} failed: {result.stderr.strip() or result.stdout.strip()}")
    return result.stdout.strip()


def git_state(path: Path) -> tuple[str, bool] | None:
    if not (path / ".git").exists():
        return None
    branch = git(["branch", "--show-current"], cwd=path)
    dirty = bool(git(["status", "--porcelain"], cwd=path))
    return branch, dirty


def git_object_exists(root: Path, spec: str) -> bool:
    result = subprocess.run(["git", "-C", str(root), "cat-file", "-e", spec], text=True, capture_output=True)
    return result.returncode == 0


def git_show(root: Path, spec: str) -> str:
    result = subprocess.run(["git", "-C", str(root), "show", spec], text=True, capture_output=True)
    if result.returncode != 0:
        die(f"cannot read {spec} from the repository: {result.stderr.strip()}")
    return result.stdout


def git_paths(root: Path, spec: str) -> list[str]:
    result = subprocess.run(
        ["git", "-C", str(root), "ls-tree", "-r", "--name-only", spec],
        text=True,
        capture_output=True,
        check=False,
    )
    if result.returncode != 0:
        return []
    return [line.strip() for line in result.stdout.splitlines() if line.strip()]


def read_recipe_options(recipe: Path) -> set[str]:
    conan = find_tool("conan")
    if conan:
        result = subprocess.run(
            [str(conan), "inspect", str(recipe), "-f", "json", "-nr"],
            text=True,
            capture_output=True,
            check=False,
        )
        if result.returncode == 0:
            try:
                data = json.loads(result.stdout)
                return {name for name in data.get("default_options", {}) if name.startswith("with_")}
            except json.JSONDecodeError:
                pass
    recipe_file = recipe / "conanfile.py"
    if not recipe_file.is_file():
        die(f"Conan recipe not found: {recipe_file}")
    return set(re.findall(r'"(with_[a-z0-9_]+)"\s*:', read_text(recipe_file)))


def read_option_removals(recipe: Path) -> list[tuple[str, str, str]]:
    """Return (option, comparator, version) guards found in config_options/configure."""
    recipe_file = recipe / "conanfile.py"
    if not recipe_file.is_file():
        return []
    removals: list[tuple[str, str, str]] = []
    indent: int | None = None
    comparator: str | None = None
    threshold: str | None = None
    for line in read_text(recipe_file).splitlines():
        if indent is not None:
            stripped = line.strip()
            if stripped and not stripped.startswith("#"):
                current_indent = len(line) - len(line.lstrip())
                if current_indent <= indent:
                    indent = None
                    comparator = None
                    threshold = None
        match = re.match(r'^(\s*)if\s+Version\(self\.version\)\s*([<>]=?)\s*"([^"]+)"\s*:', line)
        if match:
            indent = len(match.group(1))
            comparator = match.group(2)
            threshold = match.group(3)
            continue
        if indent is None or comparator is None or threshold is None:
            continue
        for removal in re.finditer(r'rm_safe\("([^"]+)"\)', line):
            removals.append((removal.group(1), comparator, threshold))
        for removal in re.finditer(r'del\s+self\.options\.(\w+)', line):
            removals.append((removal.group(1), comparator, threshold))
    return removals


def option_removed(option: str, version: str, removals: Sequence[tuple[str, str, str]]) -> bool:
    current = version_tuple(version)
    for name, comparator, threshold in removals:
        if name != option:
            continue
        bound = version_tuple(threshold)
        if comparator == "<" and current < bound:
            return True
        if comparator == "<=" and current <= bound:
            return True
        if comparator == ">" and current > bound:
            return True
        if comparator == ">=" and current >= bound:
            return True
    return False


def discover_version_capabilities(
    root: Path,
    version: str,
    recipe_options: set[str],
    option_removals: Sequence[tuple[str, str, str]] = (),
) -> VersionCapabilities:
    tag = f"v{version}"
    if not git_object_exists(root, f"refs/tags/{tag}"):
        die(f"git tag {tag} not found; package discovery needs the release source for version {version}")

    available_recipe_options = {
        option for option in recipe_options if not option_removed(option, version, option_removals)
    }
    header_paths = git_paths(root, f"{tag}:include/bitserializer")
    archives = sorted(
        Path(path).name.removesuffix("_archive.h")
        for path in header_paths
        if Path(path).name.endswith("_archive.h")
    )

    archive_options: list[str] = []
    compiled_options: set[str] = set()
    missing_options: list[str] = []
    for archive in archives:
        option = f"with_{archive}"
        if option not in available_recipe_options:
            missing_options.append(option)
            continue
        archive_options.append(option)
        source_paths = git_paths(root, f"{tag}:src/{archive}")
        if any(path.endswith(".cpp") for path in source_paths):
            compiled_options.add(option)

    cmake = git_show(root, f"{tag}:CMakeLists.txt")
    fast_float_source = "find_package(FastFloat" in cmake or "BITSERIALIZER_HAS_FAST_FLOAT" in cmake
    fast_float = "with_fast_float" in available_recipe_options and fast_float_source
    if fast_float_source and "with_fast_float" not in available_recipe_options:
        missing_options.append("with_fast_float")

    source_options = {f"with_{archive}" for archive in archives}
    orphan_options = sorted(
        option
        for option in available_recipe_options
        if option.startswith("with_")
        and option != "with_fast_float"
        and option not in source_options
    )

    return VersionCapabilities(
        version=version,
        archive_options=tuple(archive_options),
        compiled_options=frozenset(compiled_options),
        fast_float=fast_float,
        missing_recipe_options=tuple(missing_options),
        orphan_recipe_options=tuple(orphan_options),
    )


def effective_options(capabilities: VersionCapabilities, profile: str) -> dict[str, bool]:
    profiles = capabilities.profiles()
    if profile not in profiles:
        die(
            f"profile {profile!r} is not available for {capabilities.version}; "
            f"available: {', '.join(sorted(profiles))}"
        )
    options = {option: False for option in capabilities.archive_options}
    if capabilities.fast_float:
        options["with_fast_float"] = True
    options.update(profiles[profile])
    return options


def is_compiled(options: dict[str, bool], capabilities: VersionCapabilities) -> bool:
    return any(options.get(option, False) for option in capabilities.compiled_options)


def matrix_profiles(capabilities: VersionCapabilities, matrix: str) -> list[str]:
    profiles = capabilities.profiles()
    if matrix == "quick":
        names = ["core"]
        if "compiled" in profiles:
            names.append("compiled")
        names.append("all")
        return [name for name in names if name in profiles]
    if matrix == "full":
        return list(profiles)
    names = ["core", *(option.removeprefix("with_") for option in capabilities.archive_options), "compiled", "all"]
    return [name for name in dict.fromkeys(names) if name in profiles]


def print_version_sources(root: Path) -> None:
    cmake = read_cmake_version(root)
    log(f"CMake project: {cmake or 'missing'}")
    module = root / "MODULE.bazel"
    if module.is_file():
        match = re.search(r'module\s*\(.*?version\s*=\s*"([^"]+)"', read_text(module), re.IGNORECASE | re.DOTALL)
        log(f"MODULE.bazel:  {match.group(1) if match else 'missing'}")
    tag = git(["describe", "--tags", "--abbrev=0"], cwd=root, check=False)
    log(f"Latest tag:    {tag or 'missing'}")


def command_preflight(args: argparse.Namespace) -> int:
    root = repo_root(args.repo)
    failures: list[str] = []
    warnings: list[str] = []

    log("== Repository ==")
    log(f"Path: {root}")
    if not (root / ".git").exists():
        failures.append(f"not a Git repository: {root}")
    else:
        state = git_state(root)
        if state:
            branch, dirty = state
            log(f"Branch: {branch}")
            log(f"Status: {'dirty' if dirty else 'clean'}")
            if dirty:
                warnings.append("repository has uncommitted changes")
        tags = git(["tag", "--sort=-v:refname"], cwd=root, check=False).splitlines()
        latest = next((tag for tag in tags if re.match(r"^v\d+\.\d+", tag)), None)
        log(f"Latest version tag: {latest or 'missing'}")
        if not latest:
            failures.append("no version tag found")

    log("")
    log("== Version sources ==")
    print_version_sources(root)
    cmake = read_cmake_version(root)
    if not cmake:
        failures.append("cannot read the project version from CMakeLists.txt")
    config = root / "include" / "bitserializer" / "config.h"
    if config.is_file():
        values = {}
        for name in ("MAJOR", "MINOR", "PATCH"):
            match = re.search(rf"#define\s+BITSERIALIZER_VERSION_{name}\s+(\d+)", read_text(config))
            values[name] = match.group(1) if match else "?"
        config_version = ".".join(values[name] for name in ("MAJOR", "MINOR", "PATCH"))
        log(f"config.h:      {config_version}")
        if cmake and config_version != cmake:
            failures.append(f"config.h version {config_version} differs from CMake {cmake}")

    log("")
    log("== Tools ==")
    vcpkg_root = args.vcpkg_root or os.environ.get("BITSERIALIZER_VCPKG_ROOT") or os.environ.get("VCPKG_ROOT")
    vcpkg_candidates = []
    if vcpkg_root:
        vcpkg_candidates = [Path(vcpkg_root) / "vcpkg.exe", Path(vcpkg_root) / "vcpkg"]
    for name in ("git", "cmake", "conan", "bazel"):
        tool = find_tool(name)
        log(f"{name:<8} {tool if tool else 'NOT FOUND'}")
        if not tool:
            warnings.append(f"tool not found: {name}")
    vcpkg = find_tool("vcpkg", vcpkg_candidates)
    log(f"{'vcpkg':<8} {vcpkg if vcpkg else 'NOT FOUND'}")
    if not vcpkg:
        warnings.append("tool not found: vcpkg")

    log("")
    log("== Working copies ==")
    copies = (
        ("vcpkg fork", args.vcpkg_fork or os.environ.get("BITSERIALIZER_VCPKG_FORK")),
        ("Conan fork", args.conan_fork or os.environ.get("BITSERIALIZER_CONAN_FORK")),
        ("BCR fork", args.bcr_fork or os.environ.get("BITSERIALIZER_BCR_FORK")),
    )
    for name, value in copies:
        if not value:
            warnings.append(f"{name} path is not configured")
            log(f"{name}: not configured")
            continue
        path = Path(value)
        if not path.exists():
            warnings.append(f"{name} does not exist: {path}")
            log(f"{name}: missing {path}")
            continue
        state = git_state(path)
        if not state:
            warnings.append(f"{name} is not a Git repository: {path}")
            log(f"{name}: not a Git repository")
            continue
        branch, dirty = state
        log(f"{name}: {path} [{branch}, {'dirty' if dirty else 'clean'}]")
        if dirty:
            warnings.append(f"{name} has uncommitted changes")

    if args.check_release and cmake:
        log("")
        log("== GitHub release ==")
        tag = "v" + ".".join(cmake.split(".")[:2])
        try:
            request = urllib.request.Request(
                f"https://api.github.com/repos/PavelKisliak/BitSerializer/releases/tags/{tag}",
                headers={"User-Agent": USER_AGENT},
            )
            with urllib.request.urlopen(request, timeout=30) as response:
                release = json.load(response)
            log(f"Release: {release.get('tag_name')} draft={release.get('draft')} prerelease={release.get('prerelease')}")
        except Exception as exc:  # noqa: BLE001 - network diagnostics
            failures.append(f"GitHub release check failed: {exc}")

    conan_fork_value = args.conan_fork or os.environ.get("BITSERIALIZER_CONAN_FORK")
    if conan_fork_value:
        conan_fork_path = Path(conan_fork_value)
        config = conan_fork_path / "recipes" / "bitserializer" / "config.yml"
        if config.is_file() and cmake:
            versions = read_conan_versions(conan_fork_path)
            current = ".".join(cmake.split(".")[:2])
            if current not in versions:
                warnings.append(
                    f"Conan config.yml does not register the current repository version {current}"
                )

    log("")
    log("== Summary ==")
    for warning in warnings:
        log(f"warning: {warning}")
    for failure in failures:
        log(f"failure: {failure}")
    if failures:
        return 1
    log("Preflight passed.")
    return 0


def sha_hex(path: Path, algorithm: str) -> str:
    digest = hashlib.new(algorithm)
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def sha256_integrity(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return "sha256-" + base64.b64encode(digest.digest()).decode("ascii")


def download(url: str, destination: Path) -> None:
    log(f"Downloading {url}")
    request = urllib.request.Request(url, headers={"User-Agent": USER_AGENT})
    with urllib.request.urlopen(request, timeout=120) as response, destination.open("wb") as stream:
        shutil.copyfileobj(response, stream)


def command_about(args: argparse.Namespace) -> int:
    request = urllib.request.Request(
        f"https://api.github.com/repos/{args.repository}",
        headers={"User-Agent": USER_AGENT},
    )
    try:
        with urllib.request.urlopen(request, timeout=30) as response:
            data = json.load(response)
    except Exception as exc:  # noqa: BLE001 - network diagnostics
        die(f"GitHub About request failed: {exc}")
    if args.json:
        print(json.dumps(data, indent=2, ensure_ascii=False))
        return 0
    topics = data.get("topics") or []
    print(f"description: {data.get('description') or ''}")
    print(f"homepage:    {data.get('homepage') or ''}")
    print(f"topics:      {', '.join(topics)}")
    print(f"license:     {(data.get('license') or {}).get('spdx_id') or ''}")
    print("")
    print("Suggested package metadata:")
    print(f"  description: {data.get('description') or ''}")
    print(f"  homepage:    {data.get('homepage') or f'https://github.com/{args.repository}'}")
    print(f"  topics:      {', '.join(topics)}")
    print("  license:     use the repository license file / SPDX, not the GitHub license badge")
    return 0


def command_hashes(args: argparse.Namespace) -> int:
    version = args.version or package_version(repo_root(args.repo))
    out_dir = Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    tag = f"v{version}"
    repository = args.repository
    archive = out_dir / f"bitserializer_v{version}_src.tar.gz"
    asset_url = f"https://github.com/{repository}/releases/download/{tag}/bitserializer_v{version}_src.tar.gz"
    fallback_url = f"https://github.com/{repository}/archive/{tag}.tar.gz"

    if args.dry_run:
        log(f"would download {asset_url}")
        return 0

    try:
        download(asset_url, archive)
        source_url = asset_url
    except urllib.error.HTTPError as error:
        if error.code != 404:
            raise
        log(f"Release asset not found, falling back to {fallback_url}")
        download(fallback_url, archive)
        source_url = fallback_url
    sha512 = sha_hex(archive, "sha512")
    sha256 = sha_hex(archive, "sha256")
    integrity = sha256_integrity(archive)

    log("")
    log("Version sources")
    log(f"  Git tag:          {tag}")
    log(f"  BCR module:       {bcr_version(repo_root(args.repo))}")
    log("")
    log("vcpkg")
    log(f"  URL:    {source_url}")
    log(f"  SHA512: {sha512}")
    log("")
    log("Conan")
    log(f"  URL:    {source_url}")
    log(f"  SHA256: {sha256}")
    log("")
    log("BCR")
    log(f"  URL:          {source_url}")
    log(f"  integrity:    {integrity}")
    log(f"  strip_prefix: {repository.split('/')[-1]}-{version}")
    log("")
    log(f"Archive: {archive}")

    if not args.keep_archives:
        archive.unlink(missing_ok=True)
    return 0


def manifest_json(
    version: str,
    triplet: str,
    features: Sequence[str],
    baseline: str,
    overlay_ports: Sequence[str] = (),
    no_default_features: bool = False,
) -> dict:
    dependency: dict = {"name": "bitserializer"}
    if features:
        dependency["features"] = list(features)
    if no_default_features:
        dependency["default-features"] = False
    manifest = {
        "name": "bitserializer-acceptance",
        "version-string": "0.0.0",
        "dependencies": [dependency, "gtest"],
        "builtin-baseline": baseline,
    }
    if overlay_ports:
        manifest["vcpkg-configuration"] = {"overlay-ports": list(overlay_ports)}
    return manifest


def vcpkg_triplet_crt_linkage(vcpkg_root: Path, triplet: str) -> str:
    for candidate in (
        vcpkg_root / "triplets" / f"{triplet}.cmake",
        vcpkg_root / "triplets" / "community" / f"{triplet}.cmake",
    ):
        if candidate.is_file():
            match = re.search(r"set\s*\(\s*VCPKG_CRT_LINKAGE\s+([A-Za-z]+)\s*\)", read_text(candidate))
            if match:
                return match.group(1).lower()
    return "dynamic"


def command_vcpkg(args: argparse.Namespace) -> int:
    root = repo_root(args.repo)
    acceptance = root / "tests" / "acceptance_tests" / "CMakeLists.txt"
    if not acceptance.is_file():
        die(f"acceptance tests not found under {root}")

    vcpkg_root = args.vcpkg_root or os.environ.get("BITSERIALIZER_VCPKG_ROOT") or os.environ.get(
        "BITSERIALIZER_VCPKG_FORK"
    ) or os.environ.get("VCPKG_ROOT")
    if not vcpkg_root:
        die("set BITSERIALIZER_VCPKG_ROOT or pass --vcpkg-root")
    vcpkg_root_path = Path(vcpkg_root)
    toolchain = vcpkg_root_path / "scripts" / "buildsystems" / "vcpkg.cmake"
    if not toolchain.is_file():
        die(f"vcpkg CMake toolchain not found: {toolchain}")

    feature_map = {
        "json-archive": "BUILD_JSON_ARCHIVE",
        "rapidjson-archive": "BUILD_RAPIDJSON_ARCHIVE",
        "pugixml-archive": "BUILD_PUGIXML_ARCHIVE",
        "rapidyaml-archive": "BUILD_RAPIDYAML_ARCHIVE",
        "csv-archive": "BUILD_CSV_ARCHIVE",
        "msgpack-archive": "BUILD_MSGPACK_ARCHIVE",
    }
    features = [feature.strip() for feature in args.features.split(",") if feature.strip()]
    allowed_features = set(feature_map) | {"fast-float"}
    unknown = [feature for feature in features if feature not in allowed_features]
    if unknown:
        die(f"unknown feature(s): {', '.join(unknown)}")

    work_dir = Path(args.work_dir)
    if args.clean and work_dir.exists():
        log(f"Removing {work_dir}")
        shutil.rmtree(work_dir)
    manifest_dir = work_dir / "manifest"
    build_dir = work_dir / f"build-{args.triplet}-{args.build_type}"
    manifest_dir.mkdir(parents=True, exist_ok=True)
    build_dir.mkdir(parents=True, exist_ok=True)

    baseline = output(["git", "-C", str(vcpkg_root_path), "rev-parse", "HEAD"])
    overlay_ports: list[str] = []
    if args.overlay_port:
        overlay_ports.append(args.overlay_port)
    else:
        local_port = vcpkg_root_path / "ports" / "bitserializer"
        if local_port.is_dir():
            overlay_ports.append(str(local_port))
    manifest_path = manifest_dir / "vcpkg.json"
    manifest_path.write_text(
        json.dumps(
            manifest_json(package_version(root), args.triplet, features, baseline, overlay_ports, args.no_default_features),
            indent=2,
        ) + "\n",
        encoding="ascii",
    )
    log(f"Manifest: {manifest_path}")
    log(f"Baseline: {baseline}")

    cmake = str(require_tool("cmake"))
    ctest = str(require_tool("ctest"))
    cmake_args = [
        "-S",
        str(root / "tests" / "acceptance_tests"),
        "-B",
        str(build_dir),
        "-G",
        args.generator,
        f"-DCMAKE_BUILD_TYPE={args.build_type}",
        f"-DCMAKE_TOOLCHAIN_FILE={toolchain}",
        f"-DVCPKG_TARGET_TRIPLET={args.triplet}",
        f"-DVCPKG_MANIFEST_DIR={manifest_dir}",
        "-DCMAKE_POSITION_INDEPENDENT_CODE=ON",
    ]
    if os.name == "nt":
        crt = vcpkg_triplet_crt_linkage(vcpkg_root_path, args.triplet)
        runtime = "MultiThreaded$<$<CONFIG:Debug>:Debug>" + ("DLL" if crt == "dynamic" else "")
        cmake_args.append(f"-DCMAKE_MSVC_RUNTIME_LIBRARY={runtime}")
    for feature, cmake_option in feature_map.items():
        value = "ON" if feature in features else "OFF"
        cmake_args.append(f"-D{cmake_option}={value}")

    run([cmake, *cmake_args], cwd=root, dry_run=args.dry_run)
    run([cmake, "--build", str(build_dir), "--config", args.build_type, "--parallel"], cwd=root, dry_run=args.dry_run)
    if not args.skip_tests:
        jobs = str(os.cpu_count() or 4)
        run(
            [ctest, "--test-dir", str(build_dir), "-C", args.build_type, "--output-on-failure", "-j", jobs],
            cwd=root,
            dry_run=args.dry_run,
        )
    log("")
    log(f"vcpkg acceptance tests completed: {args.triplet}, {args.build_type}")
    return 0


def read_conan_versions(conan_fork: Path) -> list[str]:
    config = conan_fork / "recipes" / "bitserializer" / "config.yml"
    if not config.is_file():
        die(f"Conan config.yml not found: {config}")
    versions = re.findall(r'^\s*"([^"]+)"\s*:\s*$', read_text(config), re.MULTILINE)
    if not versions:
        die(f"no versions found in {config}")
    return sorted(versions, key=version_tuple)


def conan_create_command(
    conan: str,
    recipe: Path,
    version: str,
    options: dict[str, bool],
    build_type: str,
    shared: bool | None,
) -> list[str]:
    command = [
        conan,
        "create",
        str(recipe),
        "--name=bitserializer",
        f"--version={version}",
        "--build=missing",
        "-s",
        f"build_type={build_type}",
    ]
    for option, value in options.items():
        command.extend(["-o", f"bitserializer/*:{option}={value}"])
    if shared is not None:
        command.extend(["-o", f"*:shared={shared}"])
    return command


def cleanup_test_package(recipe: Path) -> None:
    test_package = recipe / "test_package"
    build_dir = test_package / "build"
    presets = test_package / "CMakeUserPresets.json"
    if build_dir.is_dir():
        shutil.rmtree(build_dir, ignore_errors=True)
    if presets.is_file():
        presets.unlink(missing_ok=True)


def command_conan(args: argparse.Namespace) -> int:
    root = repo_root(args.repo)
    conan_fork = Path(args.conan_fork or os.environ.get("BITSERIALIZER_CONAN_FORK", ""))
    if not conan_fork.is_dir():
        die("set BITSERIALIZER_CONAN_FORK or pass --conan-fork")
    recipe = conan_fork / "recipes" / "bitserializer" / "all"
    if not recipe.is_dir():
        die(f"Conan recipe not found: {recipe}")

    versions = read_conan_versions(conan_fork)
    registered_versions = list(versions)
    if args.version:
        versions = [args.version]
    elif args.versions:
        if args.versions == "latest":
            versions = [versions[-1]]
        elif args.versions != "all":
            versions = [value.strip() for value in args.versions.split(",") if value.strip()]

    if args.matrix == "none" and not args.profiles:
        die("--matrix none requires --profiles")
    if args.matrix == "quick" and not args.version and not args.versions:
        versions = [versions[-1]]

    if args.build_types:
        build_types = [value.strip() for value in args.build_types.split(",") if value.strip()]
    elif args.matrix == "full":
        build_types = ["Debug", "Release"]
    else:
        build_types = ["Release"]

    requested_profiles = None
    if args.profiles:
        requested_profiles = [value.strip() for value in args.profiles.split(",") if value.strip()]

    recipe_options = read_recipe_options(recipe)
    option_removals = read_option_removals(recipe)
    conan = str(require_tool("conan"))
    if args.clean:
        run([conan, "remove", "bitserializer/*", "--confirm"], cwd=conan_fork, dry_run=args.dry_run)
        cleanup_test_package(recipe)
    failures: list[str] = []
    total = 0

    repo_version = package_version(root)
    if repo_version not in registered_versions:
        message = f"current repository version {repo_version} is not registered in Conan config.yml"
        log(f"warning: {message}")
        if args.strict:
            failures.append(message)
        if git_object_exists(root, f"refs/tags/v{repo_version}"):
            release = discover_version_capabilities(root, repo_version, recipe_options, option_removals)
            for mismatch in (
                f"source archives without a recipe option: {', '.join(release.missing_recipe_options)}"
                if release.missing_recipe_options
                else "",
                f"recipe options without a source archive: {', '.join(release.orphan_recipe_options)}"
                if release.orphan_recipe_options
                else "",
            ):
                if mismatch:
                    message = f"{repo_version}: {mismatch}"
                    log(f"warning: {message}")
                    if args.strict:
                        failures.append(message)

    for version in versions:
        capabilities = discover_version_capabilities(root, version, recipe_options, option_removals)
        mismatches: list[str] = []
        if capabilities.missing_recipe_options:
            mismatches.append(
                f"{version}: source archives without a recipe option: "
                f"{', '.join(capabilities.missing_recipe_options)}"
            )
        if capabilities.orphan_recipe_options:
            mismatches.append(
                f"{version}: recipe options without a source archive: "
                f"{', '.join(capabilities.orphan_recipe_options)}"
            )
        for mismatch in mismatches:
            log(f"warning: {mismatch}")
        if mismatches and args.strict:
            failures.extend(mismatches)
            continue

        available = capabilities.profiles()
        if requested_profiles is None:
            profiles = matrix_profiles(capabilities, args.matrix)
        else:
            profiles = [profile for profile in requested_profiles if profile in available]
            missing_profiles = [profile for profile in requested_profiles if profile not in available]
            if missing_profiles:
                message = f"{version}: profile(s) not available: {', '.join(missing_profiles)}"
                log(f"warning: {message}")
                if args.strict:
                    failures.append(message)

        for profile in profiles:
            options = effective_options(capabilities, profile)
            compiled = is_compiled(options, capabilities)
            if compiled:
                if args.shared == "both":
                    shared_modes: list[bool | None] = [False, True]
                elif args.shared == "dynamic":
                    shared_modes = [True]
                else:
                    shared_modes = [False]
            else:
                shared_modes = [None]

            for build_type in build_types:
                for shared in shared_modes:
                    total += 1
                    command = conan_create_command(conan, recipe, version, options, build_type, shared)
                    mode = "header-only" if shared is None else ("shared" if shared else "static")
                    log("")
                    log(f"== {version} / {profile} / {build_type} / {mode} ==")
                    try:
                        run(command, cwd=conan_fork, dry_run=args.dry_run)
                    except subprocess.CalledProcessError as exc:
                        message = f"{version} / {profile} / {build_type} / {mode}: exit {exc.returncode}"
                        failures.append(message)
                        log(f"error: {message}")
                        if args.fail_fast:
                            return 1
    log("")
    log(f"Conan matrix: {total} configuration(s), {len(failures)} failure(s)")
    for failure in failures:
        log(f"  FAILED {failure}")
    cleanup_test_package(recipe)
    return 1 if failures else 0


def command_conan_acceptance(args: argparse.Namespace) -> int:
    root = repo_root(args.repo)
    conan_fork = Path(args.conan_fork or os.environ.get("BITSERIALIZER_CONAN_FORK", ""))
    if not conan_fork.is_dir():
        die("set BITSERIALIZER_CONAN_FORK or pass --conan-fork")
    recipe = conan_fork / "recipes" / "bitserializer" / "all"
    if not recipe.is_dir():
        die(f"Conan recipe not found: {recipe}")
    version = args.version or package_version(root)
    capabilities = discover_version_capabilities(
        root, version, read_recipe_options(recipe), read_option_removals(recipe)
    )
    if capabilities.missing_recipe_options:
        log(
            "warning: source archives without a recipe option: "
            + ", ".join(capabilities.missing_recipe_options)
        )
    if capabilities.orphan_recipe_options:
        log(
            "warning: recipe options without a source archive: "
            + ", ".join(capabilities.orphan_recipe_options)
        )
    options = effective_options(capabilities, args.profile)
    shared = True if args.shared else None
    compiled = is_compiled(options, capabilities)
    if not compiled:
        shared = None

    work_dir = Path(args.work_dir)
    if args.clean and work_dir.exists():
        shutil.rmtree(work_dir)
    consumer_dir = work_dir / "consumer"
    conan_dir = work_dir / "conan"
    build_dir = work_dir / f"build-{args.build_type}"
    consumer_dir.mkdir(parents=True, exist_ok=True)
    conan_dir.mkdir(parents=True, exist_ok=True)
    build_dir.mkdir(parents=True, exist_ok=True)

    gtest_requirement = f"gtest/{args.gtest_version}" if args.gtest_version else "gtest/[>=1.14 <2]"
    option_lines = "\n".join(
        f'        "bitserializer/*:{option}": {"True" if value else "False"},' for option, value in options.items()
    )
    shared_line = f'        "bitserializer/*:shared": True,' if shared else ""
    consumer = f'''from conan import ConanFile


class AcceptanceTestConan(ConanFile):
    settings = "os", "arch", "compiler", "build_type"
    generators = "CMakeToolchain", "CMakeDeps"
    default_options = {{
{option_lines}
{shared_line}
    }}

    def requirements(self):
        self.requires("bitserializer/{version}")
        self.requires("{gtest_requirement}")
'''
    (consumer_dir / "conanfile.py").write_text(consumer + "\n", encoding="ascii")
    log(f"Consumer: {consumer_dir / 'conanfile.py'}")

    conan = str(require_tool("conan"))
    install_command = [
        conan,
        "install",
        str(consumer_dir),
        f"-of={conan_dir}",
        "-s",
        f"build_type={args.build_type}",
        # Keep the Conan toolchain generator in sync with the CMake generator used below.
        # Without this, Conan defaults to Visual Studio on Windows and sets a platform that
        # Ninja rejects.
        "-c",
        f"tools.cmake.cmaketoolchain:generator={args.generator}",
        "--build=missing",
    ]
    run(install_command, cwd=conan_fork, dry_run=args.dry_run)
    if args.dry_run:
        return 0

    toolchain = next(conan_dir.rglob("conan_toolchain.cmake"), None)
    if not toolchain:
        die(f"conan_toolchain.cmake was not generated under {conan_dir}")

    cmake = str(require_tool("cmake"))
    ctest = str(require_tool("ctest"))
    cmake_args = [
        "-S",
        str(root / "tests" / "acceptance_tests"),
        "-B",
        str(build_dir),
        "-G",
        args.generator,
        f"-DCMAKE_BUILD_TYPE={args.build_type}",
        f"-DCMAKE_TOOLCHAIN_FILE={toolchain}",
        "-DCMAKE_POSITION_INDEPENDENT_CODE=ON",
    ]
    for option, cmake_flag in (
        ("with_json", "BUILD_JSON_ARCHIVE"),
        ("with_csv", "BUILD_CSV_ARCHIVE"),
        ("with_msgpack", "BUILD_MSGPACK_ARCHIVE"),
        ("with_pugixml", "BUILD_PUGIXML_ARCHIVE"),
        ("with_rapidyaml", "BUILD_RAPIDYAML_ARCHIVE"),
        ("with_rapidjson", "BUILD_RAPIDJSON_ARCHIVE"),
    ):
        cmake_args.append(f"-D{cmake_flag}={'ON' if options.get(option) else 'OFF'}")

    run([cmake, *cmake_args], cwd=root, dry_run=args.dry_run)
    run([cmake, "--build", str(build_dir), "--config", args.build_type, "--parallel"], cwd=root, dry_run=args.dry_run)
    if not args.skip_tests:
        jobs = str(os.cpu_count() or 4)
        run(
            [ctest, "--test-dir", str(build_dir), "-C", args.build_type, "--output-on-failure", "-j", jobs],
            cwd=root,
            dry_run=args.dry_run,
        )
    log("")
    log(f"Conan acceptance tests completed: {version} / {args.profile} / {args.build_type}")
    return 0


def command_bcr(args: argparse.Namespace) -> int:
    root = repo_root(args.repo)
    version = args.version or bcr_version(root)
    bcr_fork = Path(args.bcr_fork or os.environ.get("BITSERIALIZER_BCR_FORK", ""))
    if not bcr_fork.is_dir():
        die("set BITSERIALIZER_BCR_FORK or pass --bcr-fork")
    module_dir = bcr_fork / "modules" / args.module / version
    if not module_dir.is_dir():
        die(f"BCR module version directory not found: {module_dir}")

    bazel = str(require_tool("bazel"))
    bazel_startup: list[str] = []
    output_user_root = os.environ.get("BITSERIALIZER_BAZEL_OUTPUT_USER_ROOT")
    if output_user_root:
        bazel_startup.append(f"--output_user_root={output_user_root}")
    if os.name == "nt" and not os.environ.get("BAZEL_SH"):
        log("warning: BAZEL_SH is not set; Bazel tests on Windows may fail")

    if args.update_integrity:
        run([bazel, *bazel_startup, "run", "--", "//tools:update_integrity", args.module, f"--version={version}"], cwd=bcr_fork, dry_run=args.dry_run)
    if not args.skip_validation:
        run([bazel, *bazel_startup, "run", "--", "//tools:bcr_validation", f"--check={args.module}@{version}"], cwd=bcr_fork, dry_run=args.dry_run)

    if args.build_consumer:
        consumer_dir = Path(args.work_dir) / "consumer"
        if consumer_dir.exists():
            shutil.rmtree(consumer_dir)
        consumer_dir.mkdir(parents=True, exist_ok=True)

        module_text = read_text(root / "MODULE.bazel")
        match = re.search(r'bazel_dep\s*\(\s*name\s*=\s*"rules_cc"\s*,\s*version\s*=\s*"([^"]+)"', module_text)
        if not match:
            die("cannot read the rules_cc version from MODULE.bazel")
        (consumer_dir / "MODULE.bazel").write_text(
            f'bazel_dep(name = "bitserializer", version = "{version}")\n'
            f'bazel_dep(name = "rules_cc", version = "{match.group(1)}")\n',
            encoding="ascii",
        )
        (consumer_dir / "BUILD.bazel").write_text(
            'load("@rules_cc//cc:cc_binary.bzl", "cc_binary")\n\n'
            'cc_binary(\n'
            '    name = "consumer",\n'
            '    srcs = ["main.cpp"],\n'
            '    deps = ["@bitserializer//:json_archive"],\n'
            ')\n',
            encoding="ascii",
        )
        (consumer_dir / "main.cpp").write_text(
            "#include <bitserializer/bit_serializer.h>\n"
            "#include <bitserializer/json_archive.h>\n"
            "#include <iostream>\n"
            "#include <string>\n\n"
            "struct Point\n"
            "{\n"
            "    int x = 0;\n"
            "    int y = 0;\n\n"
            "    template <class TArchive>\n"
            "    void Serialize(TArchive& archive)\n"
            "    {\n"
            "        archive << BitSerializer::KeyValue(\"x\", x);\n"
            "        archive << BitSerializer::KeyValue(\"y\", y);\n"
            "    }\n"
            "};\n\n"
            "int main()\n"
            "{\n"
            "    Point source{ 1, 2 };\n"
            "    std::string json;\n"
            "    BitSerializer::SaveObject<BitSerializer::Json::JsonArchive>(source, json);\n"
            "    Point target;\n"
            "    BitSerializer::LoadObject<BitSerializer::Json::JsonArchive>(target, json);\n"
            "    std::cout << json << std::endl;\n"
            "    return (target.x == source.x && target.y == source.y) ? 0 : 1;\n"
            "}\n",
            encoding="ascii",
        )
        registry = bcr_fork.resolve().as_uri()
        run(
            [bazel, *bazel_startup, "build", "//...", f"--registry={registry}", "--lockfile_mode=off"],
            cwd=consumer_dir,
            dry_run=args.dry_run,
        )
    log("")
    log(f"BCR check completed: {args.module}@{version}")
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    subparsers = parser.add_subparsers(dest="command", required=True)

    preflight = subparsers.add_parser("preflight", help="run read-only repository and tool checks")
    preflight.add_argument("--repo")
    preflight.add_argument("--vcpkg-fork")
    preflight.add_argument("--vcpkg-root")
    preflight.add_argument("--conan-fork")
    preflight.add_argument("--bcr-fork")
    preflight.add_argument("--check-release", action="store_true")
    preflight.set_defaults(func=command_preflight)

    hashes = subparsers.add_parser("hashes", help="compute release archive hashes")
    hashes.add_argument("--repo")
    hashes.add_argument("--version")
    hashes.add_argument("--repository", default="PavelKisliak/BitSerializer")
    hashes.add_argument("--out-dir", default=str(Path(tempfile.gettempdir()) / "bitserializer-packaging" / "archives"))
    hashes.add_argument("--keep-archives", action="store_true")
    hashes.add_argument("--dry-run", action="store_true")
    hashes.set_defaults(func=command_hashes)

    about = subparsers.add_parser("about", help="read the public GitHub About metadata")
    about.add_argument("--repository", default="PavelKisliak/BitSerializer")
    about.add_argument("--json", action="store_true")
    about.set_defaults(func=command_about)

    vcpkg = subparsers.add_parser("vcpkg", help="run acceptance tests against the vcpkg port")
    vcpkg.add_argument("--repo")
    vcpkg.add_argument("--vcpkg-root")
    vcpkg.add_argument("--triplet", default="x64-windows")
    vcpkg.add_argument("--build-type", default="Release")
    vcpkg.add_argument(
        "--features",
        default="json-archive,fast-float,csv-archive,msgpack-archive,pugixml-archive,rapidyaml-archive",
    )
    vcpkg.add_argument("--work-dir", default=str(Path(tempfile.gettempdir()) / "bitserializer-packaging" / "vcpkg-acceptance"))
    vcpkg.add_argument("--generator", default="Ninja")
    vcpkg.add_argument("--no-default-features", action="store_true", help="disable the vcpkg default features (fast-float)")
    vcpkg.add_argument("--overlay-port", help="overlay port directory; defaults to <vcpkg-root>/ports/bitserializer")
    vcpkg.add_argument("--clean", action="store_true")
    vcpkg.add_argument("--skip-tests", action="store_true")
    vcpkg.add_argument("--dry-run", action="store_true")
    vcpkg.set_defaults(func=command_vcpkg)

    conan = subparsers.add_parser("conan", help="run the Conan recipe matrix")
    conan.add_argument("--repo")
    conan.add_argument("--conan-fork")
    conan.add_argument("--version")
    conan.add_argument("--versions", help="all, latest, or a comma-separated list")
    conan.add_argument("--matrix", choices=("quick", "standard", "full", "none"), default="standard")
    conan.add_argument("--profiles", help="comma-separated profile names")
    conan.add_argument("--build-types", help="comma-separated build types")
    conan.add_argument("--shared", choices=("both", "static", "dynamic"), default="both")
    conan.add_argument("--fail-fast", action="store_true")
    conan.add_argument("--strict", action="store_true", help="fail when the source archive set and recipe options diverge")
    conan.add_argument("--clean", action="store_true", help="remove cached bitserializer packages and test_package build files first")
    conan.add_argument("--dry-run", action="store_true")
    conan.set_defaults(func=command_conan)

    acceptance = subparsers.add_parser("conan-acceptance", help="run acceptance tests against a created Conan package")
    acceptance.add_argument("--repo")
    acceptance.add_argument("--conan-fork")
    acceptance.add_argument("--version")
    acceptance.add_argument("--profile", default="all")
    acceptance.add_argument("--build-type", default="Release")
    acceptance.add_argument("--shared", action="store_true")
    acceptance.add_argument("--gtest-version")
    acceptance.add_argument("--work-dir", default=str(Path(tempfile.gettempdir()) / "bitserializer-packaging" / "conan-acceptance"))
    acceptance.add_argument("--generator", default="Ninja")
    acceptance.add_argument("--clean", action="store_true")
    acceptance.add_argument("--skip-tests", action="store_true")
    acceptance.add_argument("--dry-run", action="store_true")
    acceptance.set_defaults(func=command_conan_acceptance)

    bcr = subparsers.add_parser("bcr", help="validate a BCR module and optionally build a consumer")
    bcr.add_argument("--repo")
    bcr.add_argument("--bcr-fork")
    bcr.add_argument("--module", default="bitserializer")
    bcr.add_argument("--version")
    bcr.add_argument("--work-dir", default=str(Path(tempfile.gettempdir()) / "bitserializer-packaging" / "bcr-check"))
    bcr.add_argument("--update-integrity", action="store_true")
    bcr.add_argument("--skip-validation", action="store_true")
    bcr.add_argument("--build-consumer", action="store_true")
    bcr.add_argument("--dry-run", action="store_true")
    bcr.set_defaults(func=command_bcr)

    return parser


def main(argv: Sequence[str] | None = None) -> int:
    load_local_env()
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        return args.func(args)
    except KeyboardInterrupt:
        return 130


if __name__ == "__main__":
    raise SystemExit(main())
