---
name: BitSerializer packaging
description: Use when preparing a BitSerializer release or updating its packages for vcpkg, Conan Center, or the Bazel Central Registry (BCR): release notes (History.md), release preflight, version and hash alignment, port/recipe/module changes, acceptance tests, and PR preparation. Trigger on History.md, release notes, vcpkg port, Conan recipe, BCR module, package release, x-add-version, conan create, source.json, presubmit.yml, packaging PR.
---

# BitSerializer packaging

Prepare package-manager releases for BitSerializer. The authoritative human-readable process lives in [`docs/development/packaging/`](../../../docs/development/packaging/README.md); this skill is the agent-facing workflow and checklist. The helper is one cross-platform Python script (`scripts/packaging.py`), so the same commands work on Windows, Linux and macOS.

## Read first

1. Read [`references/common.md`](references/common.md) for version alignment, hashes, branch rules and shared guardrails; release-note rules live in [`docs/development/workflow.md`](../../../docs/development/workflow.md#release-notes-and-historymd).
2. Read exactly one manager reference unless the task spans several:
   - vcpkg: [`references/vcpkg.md`](references/vcpkg.md)
   - Conan Center: [`references/conan.md`](references/conan.md)
   - Bazel Central Registry: [`references/bcr.md`](references/bcr.md)
3. Read local paths from [`references/local.example.md`](references/local.example.md) and use environment variables instead of committing machine-specific paths.

## Hard rules

- Do not commit, push, open, or update a PR unless the user explicitly asks for that action.
- Confirm before network or build operations: `vcpkg install`, `conan create`, `conan install`, `bazel ...`, `git push`, GitHub API calls that create resources.
- Prefer read-only preflight first. Report findings and the proposed diff before running expensive commands.
- Do not reuse ad-hoc local test projects; they may target old versions and removed components. Use the acceptance tests below.
- Reuse [`tests/acceptance_tests`](../../../tests/acceptance_tests/CMakeLists.txt) for installed-package verification. Do not add another consumer test project unless acceptance tests cannot cover the scenario.
- Preserve encoding and line endings. Use the `edit`/`write` tools, not PowerShell text cmdlets, for repository files.
- Treat package-manager repositories as external: branch from the upstream default branch, keep unrelated changes out, and follow each repository's PR template.
- Scripts discover the archive set from the release tag and the package metadata. They warn when a source archive has no matching recipe option or a recipe option has no source archive; use `--strict` to make that a failure. When an archive is added, removed or deprecated, audit every package surface manually (`vcpkg.json`, `portfile.cmake`, `usage`, Conan options/components/test_package, BCR presubmit targets, `tests/bcr_test_module`, `BUILD.bazel`, acceptance tests, README).

## Version discovery

Do not hardcode the current release version in this skill. Derive it from the repository or the package-manager metadata.

| Artifact | Source |
|---|---|
| Git tag | `git describe --tags --abbrev=0` or the latest GitHub release |
| CMake project | `project(bitserializer VERSION ...)` in `CMakeLists.txt` |
| `config.h` | `BITSERIALIZER_VERSION_*` macros |
| BCR module | `module(version = ...)` in `MODULE.bazel`; use the full three-part CMake version, or the BCR badge in the project README |
| vcpkg port | `ports/bitserializer/vcpkg.json` in the vcpkg fork or the vcpkg badge in the project README |
| Conan recipe | the latest entry in `recipes/bitserializer/config.yml` or the Conan Center badge in the project README |

The git tag and CMake version are the source of truth. BCR uses the full CMake version; vcpkg and Conan follow their existing scheme without the patch component.

## Workflow

### 1. Preflight

Run the read-only preflight:

```bash
python .opencode/skills/bitserializer-packaging/scripts/packaging.py preflight
```

It checks the release tag, version fields, repository state, forks and required tools. Resolve every failure before editing package files.

Compute archive hashes when the release tag is final:

```bash
python .opencode/skills/bitserializer-packaging/scripts/packaging.py hashes
```

### 2. Sync public metadata from GitHub About

Read the public repository description, homepage and topics:

```bash
python .opencode/skills/bitserializer-packaging/scripts/packaging.py about
```

Update the package-manager metadata so the public description stays consistent with the GitHub About text:

- vcpkg: top-level `description` in `vcpkg.json`;
- Conan: `description`, `topics` and `homepage` in `conanfile.py`;
- BCR: `homepage` and `repository` in `metadata.json` (the BCR schema has no description field; the BCR site uses GitHub metadata).

Do not copy the GitHub license badge blindly: GitHub may report `NOASSERTION`. Use the repository license and the SPDX identifier already used by the package.

### 3. Choose the manager

| Task | Reference | Typical working copy |
|---|---|---|
| Update a vcpkg port | `references/vcpkg.md` | `BITSERIALIZER_VCPKG_FORK` |
| Add or update a Conan Center recipe | `references/conan.md` | `BITSERIALIZER_CONAN_FORK` |
| Add or update a BCR module version | `references/bcr.md` | `BITSERIALIZER_BCR_FORK` |

### 4. Edit package metadata

Make the smallest change that matches the release notes. Include release-specific packaging changes (new archives, dependency changes, version ranges) without changing unrelated port features, recipe defaults or module targets.

### 5. Verify the installed package

Use the acceptance tests against the package produced by the package manager:

```bash
python .opencode/skills/bitserializer-packaging/scripts/packaging.py vcpkg --features json-archive,fast-float,csv-archive,msgpack-archive,pugixml-archive,rapidyaml-archive
python .opencode/skills/bitserializer-packaging/scripts/packaging.py conan --matrix standard --clean
python .opencode/skills/bitserializer-packaging/scripts/packaging.py conan --matrix full --clean
python .opencode/skills/bitserializer-packaging/scripts/packaging.py conan-acceptance --profile all
python .opencode/skills/bitserializer-packaging/scripts/packaging.py bcr --build-consumer
```

`conan --matrix standard` tests every version registered in `recipes/bitserializer/config.yml`, each archive individually, the compiled set and all archives, in static and shared modes. `--matrix full` adds Debug, fast-float combinations and the remaining profiles. `--clean` removes cached `bitserializer/*` packages and the recipe's `test_package` build artifacts before the run. Use `--dry-run` to print the matrix without building, and `--strict` to fail when the source archive set and recipe options diverge or when the current repository version is missing from `config.yml`.

These commands configure `tests/acceptance_tests` against the package-manager package and run CTest. They do not replace the package manager's own CI, but they catch missing headers, components, link libraries and runtime dependencies early.

### 6. Prepare the PR

Prepare the diff, local validation evidence and PR description. Ask for explicit approval before pushing or creating a PR. Each manager reference contains the relevant checklist and PR template.

Read the PR template from the branch being pushed, not from an older merged PR in the same repository: templates and checklists change, and an outdated list is a predictable review comment. Follow the shape of current PRs of the same kind (prose paragraph, optional bullets, optional validation note, checklist) instead of inventing headings; a `Changes:` block reads like an upstream library changelog, while the PR is about the package. Open with the release announcement and link, then scope the list with a plain lead-in (`Port changes since <old>:`, `Recipe changes since <old>:`) or with the module title for the BCR.

Describe validation with the package manager's own commands and outcomes (`vcpkg install` and post-build checks, `conan create` and `test_package`, `bazel build`/`bazel test`). Never quote internal test-suite names or raw counts such as `597/597`; reviewers cannot reproduce them and they read as padding.

Open the PR as ready for review, except on vcpkg where a draft is a reasonable way to see the first CI matrix before maintainers look. In BCR a draft skips reviewer assignment, and Conan Center needs a maintainer to approve the CI run, so a draft only delays both. Report the CI result, including the configurations that only CI covers.

## Definition of done

- Version fields agree with the release tag and the CMake project version.
- The public description, homepage and topics match the GitHub About metadata where the package schema supports them.
- All hashes are computed from the final archives and recorded in the correct format.
- The port/recipe/module builds at least the supported feature matrix locally.
- `tests/acceptance_tests` passes against the installed package for the enabled archives.
- The BCR module version is appended to `metadata.json`, its presubmit verifies the consumer targets and runs the archive's own test suite through `bcr_test_module` (or the consumer module at `tests/bcr_test_module` once the archive ships it, by pointing `module_path` there), and `bazel run //tools:bcr_validation` reports no module errors.
- The PR description follows the target repository's template and states what was tested and what was not.
- No credentials, personal paths or unrelated changes are committed.
