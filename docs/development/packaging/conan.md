# Conan Center

The recipe lives in the Conan Center Index fork under `recipes/bitserializer/`.

## Files

- `recipes/bitserializer/config.yml`
- `recipes/bitserializer/all/conandata.yml`
- `recipes/bitserializer/all/conanfile.py`
- `recipes/bitserializer/all/test_package/`

## Version update

1. Add `"<version>"` to `config.yml`.
2. Add the source URL and SHA256 to `conandata.yml`:

   ```yaml
   "<version>":
     url: "https://github.com/PavelKisliak/BitSerializer/releases/download/v<version>/bitserializer_v<version>_src.tar.gz"
     sha256: "<sha256 of the release asset>"
   ```

3. Update `conanfile.py`:
   - update `description`, `topics` and `homepage` from the public GitHub About text;
   - add `with_json` (default `False`);
   - add `with_fast_float` (default `True`);
   - make `_is_header_only()` account for the compiled JSON archive;
   - require the current CCI `fast_float` version when `with_fast_float=True`;
   - pass `CMAKE_DISABLE_FIND_PACKAGE_FastFloat=ON` when it is disabled;
   - add the `bitserializer-json` component with the `BitSerializer::json-archive` target;
   - keep `fast_float` independent of the selected archives.
4. Fix the RapidYAML range in the same PR. Discover the available versions with `conan list "rapidyaml/*" --remote=conancenter` and use a range that includes the current CCI version and the API supported by this release.
5. Check whether the old `_patch_sources()` replacement of `#include "ryml/` is still needed. Current releases use `__has_include` for both layouts; remove the patch if the package builds without it.
6. Update `test_package` to pass `WITH_JSON` and `WITH_FAST_FLOAT`, link `BitSerializer::json-archive`, and add a JSON round-trip.

If PugiXml fails to link with an unresolved `append_child(std::string_view)`, the CCI `pugixml` binary was compiled with an older C++ standard than the consumer. Use the header-only PugiXml package in the recipe or force a matching C++ standard build. `--build=missing` reuses the existing compatible binary; to test a local rebuild use `--build=pugixml/*` or remove `pugixml/*` from the Conan cache. The final recipe should still handle CCI's prebuilt binary, which may be C++14.

For header-only packages, `with_fast_float` changes usage requirements. Do not let `package_id()` collapse the enabled and disabled configurations into one package.

## Version-dependent recipe logic

Conan Center uses one recipe for every published version. Keep new options and dependency ranges version-aware:

- remove or reject `with_json` and `with_fast_float` for releases that predate them;
- make `with_json` part of the header-only decision;
- keep a separate RapidYAML range per release family, because RapidYAML has frequent breaking changes;
- do not widen an old range to a newer RapidYAML version just to make resolution pass; if an old release cannot build with the current CCI RapidYAML, record it as a known failure.

The `packaging.py` script skips options that are not available for a version and tests every version from `config.yml` by default.

## Local verification

Run the recipe matrix for all registered versions:

```bash
python .opencode/skills/bitserializer-packaging/scripts/packaging.py conan --matrix standard --clean
python .opencode/skills/bitserializer-packaging/scripts/packaging.py conan --matrix full --clean
python .opencode/skills/bitserializer-packaging/scripts/packaging.py conan --dry-run --matrix standard
```

The standard matrix covers every version, `core`, each archive individually, all compiled archives together and all archives, in static and shared modes where compiled archives are present. `--matrix full` adds Debug and fast-float combinations. `--clean` removes cached `bitserializer/*` packages and the recipe's `test_package/build` / `test_package/CMakeUserPresets.json` before the run; the script also removes those test-package artifacts at the end.

Run a selected subset:

```bash
python .opencode/skills/bitserializer-packaging/scripts/packaging.py conan `
    --versions all `
    --profiles core,csv,msgpack,builtin `
    --build-types Release `
    --shared both
```

Header-only configurations do not have a `shared` option. The compiled configurations are tested twice: static and `*:shared=True`. The matrix records a failed configuration and continues; use `--fail-fast` to stop at the first failure.

The matrix discovers archives from the release tag: headers in `include/bitserializer/*_archive.h` and compiled archives from `src/<archive>/*.cpp`, intersected with the recipe options. It warns when a source archive has no matching recipe option or when a recipe option has no source archive; use `--strict` to make either mismatch a failure. `--strict` also fails when the current repository version is missing from `config.yml`, so a matrix over older versions cannot produce a false green for the release in progress. A missing git tag stops discovery instead of guessing.

The script is an accelerator, not the source of truth. When an archive is added, removed or deprecated, audit `vcpkg.json`, `portfile.cmake`, `usage`, Conan options/components/`test_package`, BCR `presubmit.yml`, `BUILD.bazel`, acceptance tests and the README manually.

Run the acceptance suite after a package is in the local cache:

```bash
python .opencode/skills/bitserializer-packaging/scripts/packaging.py conan-acceptance `
    --version <version> --profile all --build-type Release
```

The command derives the BitSerializer version from the repository unless `--version` is passed. It creates a temporary consumer, installs `bitserializer/<version>` and `gtest`, configures `tests/acceptance_tests` with the Conan toolchain and runs CTest. `conan create` already runs the recipe's own `test_package` for both static and shared configurations.

Check the package contents and generated CMake files for missing headers, libraries or components. No source or build tree should be present in the package.

## PR

Suggested commit:

```text
bitserializer: add version <version>
```

Use the standard Conan Center PR template. Keep the `Changes to recipe: **bitserializer/<version>**` line, start the Motivation with the release announcement and link, and prefix the details with `Recipe changes since <old>:`. Then mention the new JSON option, the default `fast_float` dependency, the RapidYAML range fix and the exact `conan create` matrix (versions, profiles, Debug/Release), including that `test_package` passes.

Open the PR ready for review. A first-time contributor sees `Job scheduler: action_required` until a maintainer approves the CI run; this is expected, not a failure. Two maintainer approvals are required, and the queue is long, so expect about a week from opening to merge and do not nudge before the fifth business day. Answer review comments in the thread and fold fixes in with normal commits.
