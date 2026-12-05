# Common packaging workflow

Shared rules for vcpkg, Conan Center and the Bazel Central Registry. Read the manager-specific reference after this file.

## Source of truth

The release is defined by the git tag and by `CMakeLists.txt`:

- Git tag: `v<major>.<minor>` from the latest release.
- CMake project version: full three-part version from `CMakeLists.txt`.
- `include/bitserializer/config.h`: generated version macros.
- `MODULE.bazel`: generated from `cmake/MODULE.bazel.in`; its version must match the CMake project version.
- vcpkg and Conan follow their existing two-part scheme; BCR uses the full three-part module version.

Never bump package metadata before the tag and release assets exist. If the tag is wrong, fix the release first; package PRs cannot repair an immutable release tag.

## Release notes and History.md

The release entry in `History.md` is written before tagging and becomes the source for the GitHub release description.

- Keep one logical change per bullet and do not repeat the same change in several sections; there is no `Highlights` section, and a short summary belongs in the GitHub release text instead.
- Keep a bullet at or below 150 characters of rendered text for entries from 0.90 onward. Count the rendered text, not the raw Markdown: a link counts by its label.
- Do not rewrite historical entries only to meet the limit.
- Use the section layout `New features`, `Changes`, `Breaking changes`, `Deprecations`, `Bug fixes`, `Build and packaging`.
- Keep heading levels consistent: release headings at the same level, sections one level below the release they belong to.
- Describe library changes only. Package-manager PR states and internal process notes do not belong in the history file.

## Local linting and hooks

Package-manager repositories change their lint rules frequently. Prefer the current official tooling over an old local hook installation.

At every release, re-read the maintainer guide of each repository and replace deprecated helpers and APIs in the package files. Examples: `vcpkg_install_copyright` instead of a manual `share/<port>/copyright` copy, the current `vcpkg_extract_source_archive(<out-var> ARCHIVE ...)` call form instead of the legacy positional one, and `vcpkg_from_github` or `vcpkg_download_distfile` instead of `vcpkg_from_git` when the source is a GitHub tag or release asset.

- **Conan Center:** the public [`conan-io/hooks`](https://github.com/conan-io/hooks) repository is archived and targets Conan 1.x. CCI runs its current linter and hooks server-side and reports them in the PR checks. Do not rely on stale files under `~/.conan2/hooks`; use `conan create` locally and treat the PR checks as authoritative.
- **vcpkg:** there is no public hook framework. Use `vcpkg format-manifest`, `vcpkg x-add-version`, `vcpkg x-ci-verify-versions`, and `vcpkg install ... --enforce-port-checks`; the maintainer guide and PR review guide are the rule source.
- **BCR:** use `bazel run -- //tools:bcr_validation --check=<module>@<version>`. The `--skip_validation` options are for reproducing known local limitations (for example `source_repo` or `url_stability`), never for hiding a real module error.

When a package repository changes its rules, update this skill and the packaging docs in the same change.

## GitHub About

The public repository description, homepage and topics are maintained in GitHub About. Run:

```bash
python .opencode/skills/bitserializer-packaging/scripts/packaging.py about
```

Use that output as the source for the public package metadata:

| Package | Fields |
|---|---|
| vcpkg | `description` in `vcpkg.json` |
| Conan | `description`, `topics`, `homepage` in `conanfile.py` |
| BCR | `homepage` and `repository` in `metadata.json`; the BCR schema has no description field |

Do not copy the GitHub license badge automatically: GitHub can report `NOASSERTION`. Keep the SPDX identifier from the repository license and the existing package metadata.

## Archive URLs and hashes

The same source tree is consumed through different URLs:

| Consumer | URL | Hash |
|---|---|---|
| vcpkg | `https://github.com/PavelKisliak/BitSerializer/releases/download/v<version>/bitserializer_v<version>_src.tar.gz` via `vcpkg_download_distfile` | SHA512 |
| Conan | the same release asset | SHA256 |
| BCR | the same release asset | `sha256-<base64>` |

Use `packaging.py hashes` to download the release asset and print all three values. Do not copy a hash from an earlier release or from a local zip.

BCR expects the standard `source.json` integrity form. The command converts the SHA256 hex digest to base64 and prefixes it with `sha256-`.

GitHub tag archives are generated on demand. BCR accepts that URL form for releases that predate the source asset, with `@bazel-io skip_check unstable_url` in the PR. New releases ship `bitserializer_v<version>_src.tar.gz` as a release asset; use it everywhere and never keep a hash that fails verification.

## Preflight

Run `packaging.py preflight` before editing. It verifies:

- the repository is a clean Git worktree on the expected branch;
- the release tag exists;
- `CMakeLists.txt`, `config.h` and `MODULE.bazel` versions agree;
- the vcpkg, Conan and BCR working copies exist and are clean enough to branch;
- the required tools are reachable.

The command is read-only. It does not fetch, install, build or push.

The packaging scripts are Python and run on Windows, Linux and macOS. Use `python` on Windows and `python3` where `python` is not available. Use the same commands in a Linux VM or container when GCC/Clang validation is needed; only the MSVC environment setup is Windows-specific.

## Branch and commit rules

- Create a topic branch from the upstream default branch; do not work on `master`.
- Keep one logical change per commit. Follow each repository's commit style:
  - vcpkg: `[BitSerializer] Update to v<version>`.
  - Conan Center: `bitserializer: add version <version>`.
  - BCR: `Add bitserializer@<version>`.
- Do not amend or force-push unless the repository requires it. If a push was already published, never rewrite without `--force-with-lease`.
- Do not include generated build directories, package caches or local paths.
- Do not commit credentials, tokens, `local.md`, or machine-specific fork paths.
- Push the topic branch only on explicit request. vcpkg CI runs on draft PRs, so a draft there costs nothing and hides the first matrix from maintainers until it is green. Open Conan Center and BCR PRs ready for review: CCI needs a maintainer to approve the CI run, and a BCR draft skips reviewer assignment and maintainer notification.

## Acceptance tests

Reuse [`tests/acceptance_tests`](../../../../tests/acceptance_tests/CMakeLists.txt). It is designed to test a complete installed package and reuses the integration test sources. The packaging commands do the following:

1. Configure a temporary manifest or Conan consumer that requires the BitSerializer package with the selected features.
2. Install the package through the package manager.
3. Configure `tests/acceptance_tests` with the package manager toolchain.
4. Build and run CTest.

This verifies the installed headers, CMake components, link libraries, runtime DLLs and optional archive dependencies. It does not verify the package-manager repository CI itself; that runs after the PR is opened.

## Required feature matrix

At minimum, verify:

- core only;
- each archive alone (header-only and compiled);
- all compiled archives together (`compiled` profile);
- all archives (`all` profile);
- `fast_float` enabled and disabled where supported;
- Debug and Release;
- static and shared for configurations with a compiled archive;
- for Conan, every version registered in `recipes/bitserializer/config.yml`.

Add the `rapidjson-archive` case only while the deprecated archive remains published.

## Archive set changes

Archive lists are not stable. A release can add an archive, remove a deprecated one or change whether an archive is header-only. The Conan matrix discovers the available archives from the release tag, but the package surfaces still need a manual audit.

When the archive set changes, check:

- vcpkg manifest features, `portfile.cmake` mapping and `usage`;
- Conan options, default options, header-only detection, requirements, package information and `test_package`;
- BCR presubmit targets and `BUILD.bazel` targets;
- `tests/acceptance_tests`, CI matrices and README tables;
- release notes, migration guide and deprecation policy.

The scripts warn when the source archive set and the recipe options diverge; `--strict` turns that warning into a failure. Do not edit the script to hide the mismatch.

## Common pitfalls

- **Wrong version component.** BCR module versions use the full CMake version, not the git tag or the vcpkg/Conan two-part version.
- **Stale hash.** A tag move or a changed archive source requires a new hash; package repositories reject the old value.
- **Version data mistaken for a commit hash.** The vcpkg `git-tree` field is the SHA-1 of `ports/<port>` (`git rev-parse HEAD:ports/<port>`), not of the commit. Amending the commit without touching port files keeps it valid; editing any port file invalidates it until `x-add-version` runs again.
- **Feature detection keyed to the compiler.** Floating-point `std::from_chars`/`std::to_chars` overloads come from the standard library, not from the compiler: libc++ (Android NDK, Emscripten, FreeBSD) implements only the `float` and `double` overloads, so code that parses `long double` fails to compile there even with a recent clang. Before tagging a release, make sure the library CI built the compiled archives with libc++ (the Linux `-stdlib=libc++` job) or with Android NDK. A release that only passed MSVC and libstdc++ builds can still be broken for Android consumers.
- **Undefined optional dependency.** The upstream build probes for `FastFloat` with `find_package(... QUIET)`. A package manager must either provide the dependency or explicitly disable the probe (`CMAKE_DISABLE_FIND_PACKAGE_FastFloat=ON`), otherwise the result depends on the build machine.
- **Missing compiled archive.** The built-in JSON archive is compiled, like CSV and MsgPack. Header-only packaging and debug-directory cleanup must account for `BUILD_JSON_ARCHIVE`.
- **Ad-hoc test projects.** Do not copy options or recipe syntax from local experiments; use the acceptance tests.
- **Encoding and line endings.** Repository files are normalized to LF by `.gitattributes`; still preserve the current file bytes when editing. New Markdown uses one paragraph or bullet per line.
- **Public skill changes.** This skill is part of the repository. Review changes to its commands with the same care as build scripts.

## PR evidence

Read the target repository's current PR template from the branch being pushed, not from an older merged PR: templates and checklists change, and copying an outdated list is a common review comment.

Do not invent your own section headings (`Changes:`, `Local testing:`, `Summary:`) unless the template asks for them. Port-update and recipe PRs in these repositories are written as a short prose paragraph, an optional bullet list, an optional sentence about local validation, then the template checklist. A heading makes a package-only change look like an upstream changelog and invites confusion about what actually changed in the package.

Open with the release announcement and link, then scope the list to the package with a plain lead-in line (`Port changes since <old>:`, `Recipe changes since <old>:`) or with the module title for the BCR. This keeps the bullets from reading as upstream library features and avoids changelog-style headings.

Tick every checklist item only after verifying it. The template wording usually covers cases where no change was necessary; append a short clarification instead of leaving a box empty, and never tick an item you did not check.

Include in the PR description:

- the released version and the upstream release notes;
- the exact package-manager feature/option matrix tested;
- the package-level test result (consumer build/run, `test_package`, post-build checks), and whether it ran locally or only in CI;
- known limitations, such as untested platforms or a skipped optional archive;
- confirmation that hashes were regenerated from the final archive.

Do not claim a test was run if only the package was built. Distinguish build, install and runtime/acceptance verification.

Describe validation in the target repository's own vocabulary. vcpkg maintainers know `vcpkg install` and the post-build checks; Conan Center maintainers know `conan create` and `test_package`; BCR consumers know `bazel build` and `bazel test` on a module. Internal names from this repository (the acceptance tests) and raw test counts mean nothing to them and read as padding. Never paste a count such as `597/597` or a suite name into a PR description. State the package-manager command, the configuration (triplet or profile, options/features, Debug or Release) and whether a consumer built and ran against the installed package.
