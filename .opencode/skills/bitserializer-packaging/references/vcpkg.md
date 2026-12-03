# vcpkg port

Working copy: `BITSERIALIZER_VCPKG_FORK`.

The port lives in `ports/bitserializer/`. Version data is in `versions/b-/bitserializer.json` and `versions/baseline.json` in the current vcpkg layout; use `vcpkg x-add-version` instead of editing those files by hand.

## 1. Update the port manifest

Edit `ports/bitserializer/vcpkg.json`:

- set `"version": "<version>"` to the release version used by vcpkg (two-part);
- set `"description"` from the public GitHub About text (`packaging.py about`), keeping it concise;
- add the built-in JSON archive as an opt-in feature:
  - `json-archive`, no dependencies;
- add the FastFloat acceleration as a feature with a dependency:
  - `fast-float` depends on `fast-float`;
- keep `fast-float` enabled by default through top-level `"default-features": ["fast-float"]`;
- do not add `json-archive` to default features; it stays opt-in like the other archives.

Keep the existing archive features unchanged:

- `rapidjson-archive` (deprecated, still published; keep the deprecation visible in the feature `description`);
- `pugixml-archive`;
- `rapidyaml-archive` (use the current vcpkg `ryml` port);
- `csv-archive`;
- `msgpack-archive`.

Run:

```powershell
vcpkg format-manifest ports/bitserializer/vcpkg.json
```

## 2. Update the portfile

Edit `ports/bitserializer/portfile.cmake`:

- keep `REF "v${VERSION}"` and update `SHA512` from the final archive;
- map `json-archive` to `BUILD_JSON_ARCHIVE` in `vcpkg_check_features`;
- keep the existing archive mappings;
- when `fast-float` is not requested, append `-DCMAKE_DISABLE_FIND_PACKAGE_FastFloat=ON` to the configure options so an accidentally installed FastFloat package cannot change the result;
- when `fast-float` is requested, the declared dependency makes `find_package(FastFloat CONFIG QUIET)` succeed;
- include `BUILD_JSON_ARCHIVE` in the condition that decides whether the `debug/` tree can be removed: JSON, CSV and MsgPack are compiled archives;
- keep `vcpkg_cmake_install`, `vcpkg_copy_pdbs`, `vcpkg_cmake_config_fixup` and the copyright installation;
- install the license with `vcpkg_install_copyright(FILE_LIST ...)` instead of copying it to `share/${PORT}/copyright` by hand, which is the legacy form.

The upstream package config fixes the FastFloat decision at package build time. Do not patch that behaviour; make the vcpkg feature match it.

## 3. Update the usage text

Edit `ports/bitserializer/usage`:

- list `BitSerializer::core`;
- list `BitSerializer::json-archive`;
- keep the other archive targets;
- state that only requested features are available.
- when an archive is added or removed, update the feature list, `portfile.cmake` mapping, `usage` and the local feature matrix together.

Check the generated text as well:

```powershell
vcpkg print-usage bitserializer
```

Use a custom usage file only if the generated text is insufficient.

## 4. Regenerate version data

From the vcpkg root:

```powershell
vcpkg x-add-version bitserializer
```

This updates `versions/b-/bitserializer.json` and `versions/baseline.json`. Confirm that exactly one new version entry was added.

The `git-tree` field is the SHA-1 of the port directory tree, not of the commit:

```powershell
git rev-parse HEAD:ports/bitserializer
```

Consequences:

- any edit under `ports/bitserializer/` requires re-running `x-add-version`, otherwise CI fails with "checked-in files changed but version was not updated";
- amending a commit without touching port files keeps `git-tree` unchanged;
- changing a file mode or permissions also changes the tree.

When the version entry already exists for the current source tree and only the port content changed, refresh it explicitly:

```powershell
vcpkg x-add-version bitserializer --overwrite-version
```

Run `vcpkg x-add-version --all` once before committing; a clean run must report no changes.

`port-version` stays `0` when the upstream version changes. Bump it only for a port-only fix that keeps the same upstream version, and let `x-add-version` write the new entry.

## 5. Verify the installed package

Build and install the port with all relevant features:

```powershell
vcpkg install "bitserializer[json-archive,fast-float,csv-archive,msgpack-archive,pugixml-archive,rapidyaml-archive]:x64-windows-release"
```

Then run the acceptance tests against the installed package:

```bash
python .opencode/skills/bitserializer-packaging/scripts/packaging.py vcpkg `
    --triplet x64-windows-release `
    --features json-archive,fast-float,csv-archive,msgpack-archive,pugixml-archive,rapidyaml-archive
```

The command creates a temporary manifest that requires the local `bitserializer` port, configures `tests/acceptance_tests` with the vcpkg toolchain and runs CTest. It does not modify the BitSerializer repository. It overlays `<vcpkg-root>/ports/bitserializer` by default, so uncommitted port changes are used even though the manifest baseline points at the last commit.

Use `--no-default-features` to test the `fast-float`-disabled configuration, and `--generator "Visual Studio 17 2022"` when the shell does not have the MSVC environment needed by Ninja. The command derives `VCPKG_CRT_LINKAGE` from the triplet and sets `CMAKE_MSVC_RUNTIME_LIBRARY`, so `x64-windows-static` acceptance tests work as well.

Repeat for:

- core only (no archive features);
- JSON only;
- Debug and Release;
- shared builds if the port supports them on the selected triplet;
- `fast-float` disabled (use `default-features=false` in the manifest or omit the feature in a manual install).

Remove the cached package between runs when the port changes:

```powershell
vcpkg remove bitserializer --recurse
```

## 6. Inspect the package tree

Check `installed/<triplet>/` and the package directory:

- `include/bitserializer/` contains core headers and only the archive headers enabled by features;
- `lib/` contains the compiled archive libraries and PDBs when applicable;
- `share/bitserializer/copyright` exists;
- `share/bitserializer/usage` exists and is accurate;
- Debug and Release layouts are consistent;
- the CMake config file is relocated correctly.

## 7. Commit and PR

Branch from the current `microsoft/vcpkg` master, not from an old local branch. Keep the port change and generated version data in one commit.

Suggested commit:

```text
[BitSerializer] Update to v<version>
```

Before writing the PR body, read `.github/pull_request_template.md` from the current branch. The template changes over time, so an old PR from the same project is not a reliable source for the checklist wording.

Use the update-port checklist exactly as written in that template. At minimum:

- changes comply with the maintainer guide;
- SHA512 updated;
- `supports` reviewed;
- CI baseline entries reviewed;
- patches reviewed (none expected for this update);
- `vcpkg x-add-version --all` result committed;
- exactly one version added.

Verify each item before ticking it. The template clauses already allow "no changes were necessary", so tick every relevant box and append a short clarification instead of leaving it blank. Useful checks:

- `vcpkg format-manifest ports/bitserializer/vcpkg.json`;
- `vcpkg x-add-version --all` reports no changes;
- `vcpkg x-ci-verify-versions` exits with status 0 and reports the port as correct;
- `vcpkg install ...` passes the post-build checks;
- search `scripts/ci.baseline.txt` and `scripts/ci.feature.baseline.txt` for the port, remove entries fixed by the update and mention unrelated ones in the PR;
- confirm `ports/bitserializer/patches` is absent or that every patch applies;
- `git diff upstream/master -- versions/b-/bitserializer.json` shows exactly one new entry.

Never tick an item you did not verify.

Match the structure of current port-update PRs: the first line announces the upstream release with a link (`BitSerializer <version> has been released ([release notes](...))`), the second line scopes the list to the package (`Port changes since <old>:`), then an optional bullet list, an optional validation sentence and the checklist. A plain lead-in line is not a heading; do not use Markdown headings such as `Changes:` or `Local testing:`, because they make a port-only change look like an upstream library changelog.

In the PR body, mention the new `json-archive` feature, the `fast-float` default feature and the fact that the built-in JSON archive is compiled. State which feature combinations and triplets were verified locally, and say explicitly what was not tested.

Describe the validation with vcpkg commands and a consumer build (`vcpkg install`, the post-build checks, `find_package` + build/run against the installed package). Do not quote internal test-suite names or raw test counts such as `597/597`: reviewers have no access to them and they read as padding.

Open the PR as a draft first: vcpkg CI runs on drafts, so a failing first-time configuration costs nothing. Switch to "Ready for review" only after the checks are green, because maintainers do not usually review drafts.

If a fix is needed after the push, amend or add a commit, re-run `x-add-version` when port files change, and force-push the topic branch with:

```powershell
git push --force-with-lease origin <branch>
```

Expect the first CI run to cover triplets that are not part of the local matrix: `*-static-md`, `arm64_*`, and the Android sets. Treat those as the first real test of the portfile's platform assumptions and check them before asking for review.

After the PR is merged, nothing else is required: the port lives in `ports/bitserializer/`, and the README badge reads the vcpkg version feed, so it updates without a follow-up commit.

When the installed `vcpkg.exe` warns that the detected root differs from `VCPKG_ROOT`, the command still works; add `--vcpkg-root <path>` or unset the variable to silence the warning.

## Acceptance test notes

- The temporary manifest must set `builtin-baseline` to the current vcpkg fork commit; the command does this.
- The acceptance tests need GoogleTest. The temporary manifest adds `gtest` as a test dependency; it is not a runtime dependency of the port.
- On Windows, run the command from an environment with the MSVC toolchain available (Developer PowerShell or a shell initialized by `vcvarsall`).
