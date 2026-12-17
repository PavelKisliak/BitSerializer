# Conan Center recipe

Working copy: `BITSERIALIZER_CONAN_FORK`.

The recipe lives in `recipes/bitserializer/all/`; versions are registered in `recipes/bitserializer/config.yml`. Conan 2 is required.

## 1. Register the version

Edit `recipes/bitserializer/config.yml`:

```yaml
versions:
  "<version>":
    folder: "all"
```

Edit `recipes/bitserializer/all/conandata.yml`:

```yaml
sources:
  "<version>":
    url: "https://github.com/PavelKisliak/BitSerializer/releases/download/v<version>/bitserializer_v<version>_src.tar.gz"
    sha256: "<sha256 of the release asset>"
```

Keep older versions. Use the immutable release asset for new releases; older versions keep their existing archive URLs.

## 2. Update the recipe options

Edit `recipes/bitserializer/all/conanfile.py`:

- set `description`, `topics` and `homepage` from the public GitHub About text (`packaging.py about`);
- add `with_json` with default `False`;
- add `with_fast_float` with default `True`;
- include `with_json` in `_is_header_only()`: JSON, CSV and MsgPack are compiled archives;
- keep `with_rapidjson`, `with_pugixml`, `with_rapidyaml`, `with_csv` and `with_msgpack`.

The JSON archive should stay opt-in, like the other archives. `fast_float` is a core conversion option, independent of the selected archives; do not make it conditional on the component set.

### Version-dependent recipe logic

Conan Center uses one recipe for every published version. Guard new options and dependency ranges with `Version(self.version)`.

- `with_json` and `with_fast_float` exist only in releases that ship the built-in JSON archive and FastFloat support. Remove them for older versions or reject them explicitly.
- `with_json` must participate in `_is_header_only()`.
- RapidYAML has frequent breaking changes. Keep a version-specific range; the range that fits a new release will not necessarily fit older releases.
- Do not widen an old range to a newer RapidYAML version just to make dependency resolution pass. If the current CCI no longer has a version that satisfies an old range, record the failure and decide with the user; the old archive may not compile against the new API.

Example shape:

```python
def config_options(self):
    ...
    if Version(self.version) < "<feature-release>":
        self.options.rm_safe("with_json")
        self.options.rm_safe("with_fast_float")


def requirements(self):
    ...
    if self.options.get_safe("with_rapidyaml"):
        if Version(self.version) >= "<feature-release>":
            self.requires("rapidyaml/[>=<new-min> <<new-upper>]", transitive_headers=True, transitive_libs=True)
        else:
            self.requires("rapidyaml/[>=<old-min> <=<old-upper>]", transitive_headers=True, transitive_libs=True)
```

`<feature-release>` is the first release that ships the built-in JSON archive and FastFloat support. Take it from the release notes; do not update this threshold on every release.

Use `get_safe()` for options that can be removed, and only pass `BUILD_JSON_ARCHIVE` when the option exists.

### fast_float

Add the current `fast_float` CCI version when `with_fast_float=True`. Discover it with:

```powershell
conan list "fast_float/*" --remote=conancenter
```

```python
self.requires("fast_float/<fast-float-version>", transitive_headers=True)
```

The CCI recipe exposes `FastFloat::fast_float`, which is exactly what the upstream CMake probe expects.

When `with_fast_float=False`, pass `CMAKE_DISABLE_FIND_PACKAGE_FastFloat=ON` to the CMake toolchain so an unrelated FastFloat package cannot change the build. Disable the probe only when `with_rapidyaml` is off: c4core, pulled in by rapidyaml, has its own `with_fast_float` option that defaults to `True` and requires `fast_float`, and the generated c4core CMake config then fails on `find_dependency(FastFloat)` while the probe is disabled. Conan keeps the c4core default from rapidyaml's requirement, so passing `options={"with_fast_float": False}` on the direct c4core requirement does not change it.

`self.options.get_safe()` returns an option object, not a boolean: test it with `if not self.options.get_safe("with_fast_float"):`, not `is False`.

`with_fast_float` changes usage requirements (compile definition and dependency), but a header-only package contains the same headers for both values. `package_info()` adds the requirement and the define from the consumer's option, so use a plain `self.info.clear()` in `package_id()` for header-only packages: both values then share one package ID and binary, which is what ConanCenter CI builds. Keeping `with_fast_float` in the package ID gives identical content separate IDs and leaves non-default values without a binary. Compiled configurations keep the options in the package ID.

### RapidYAML

The historical RapidYAML range may no longer be satisfiable in CCI. Check the versions and keep a version-specific range; do not replace one range for all releases. Discover the available versions with:

```powershell
conan list "rapidyaml/*" --remote=conancenter
```

Use a range that includes the current CCI version and the RapidYAML API supported by this release, and leaves room for compatible updates without crossing the next breaking major version:

```python
self.requires("rapidyaml/[>=<minimum-version> <next-breaking-version>]", transitive_headers=True, transitive_libs=True)
```

Verify `with_rapidyaml=True` with the recipe; do not leave a range that cannot resolve.

### RapidYAML include patch

BitSerializer detects both `ryml.hpp` and `ryml/ryml.hpp` with `__has_include`. The old `_patch_sources()` replacement of `#include "ryml/` is probably obsolete. Remove it if `conan create` succeeds with the CCI RapidYAML layout; keep a narrow patch only if a real failure proves it is still required.

### PugiXml header/library ABI

The current CCI `pugixml/1.15` binary may be compiled with an older C++ standard while its headers expose the `std::string_view` overload when the consumer uses C++17. This causes an unresolved `pugi::xml_node::append_child(std::string_view)` at link time. Use the header-only PugiXml package for the BitSerializer recipe:

```python
self.requires("pugixml/1.15", transitive_headers=True, transitive_libs=True, options={"header_only": True})
```

`--build=missing` does **not** rebuild an existing compatible PugiXml binary. To test the alternative locally, force a rebuild with `--build=pugixml/*` (or remove `pugixml/*` from the cache first). Do not rely on that for the final recipe: CCI consumers can still receive the prebuilt C++14 binary.

### RapidYAML/c4core transitive library

RapidYAML headers inline c4core code. The CCI rapidyaml recipe exposes the c4core headers with `transitive_headers=True` but does not propagate the c4core library, so a consumer that includes the ryml headers fails to link when the libraries are shared (Debug on Windows is the usual case). Require c4core next to rapidyaml with both flags and add it to the archive component:

```python
self.requires("c4core/<version>", transitive_headers=True, transitive_libs=True)
...
self.cpp_info.components["bitserializer-rapidyaml"].requires = [
    "bitserializer-core", "rapidyaml::rapidyaml", "c4core::c4core"]
```

## 3. Update package information

In `package_info()`:

- add a `bitserializer-json` component with CMake target `BitSerializer::json-archive` and library `bitserializer-json{suffix}`;
- make it require `bitserializer-core`;
- when `with_fast_float` is enabled, add `fast_float::fast_float` to the core component and define `BITSERIALIZER_HAS_FAST_FLOAT=1` for header-only consumers;
- keep the existing components and names unchanged.

Use the `d` suffix for Debug libraries, as the existing recipe does.

## 4. Update test_package

Edit `recipes/bitserializer/all/test_package/`:

- pass `WITH_JSON` and `WITH_FAST_FLOAT` from `conanfile.py` to CMake;
- add `json-archive` to the component list when `WITH_JSON` is enabled;
- link `BitSerializer::json-archive` and define `WITH_JSON` in `CMakeLists.txt`;
- add a JSON save/load round-trip to `test_package.cpp`;
- keep the existing XML/YAML/CSV/MsgPack checks.

The test package must exercise every enabled component so a missing `libs` entry or component dependency fails during `conan create`, not in a downstream consumer.

## 5. Recipe matrix

The Conan Center recipe is shared by every version in `recipes/bitserializer/config.yml`. Test all registered versions, not only the new one: a change to a shared option, a dependency range or `package_id()` can break an older release.

The default matrix covers:

- every version in `config.yml`;
- `core` and each archive discovered from the release;
- all compiled archives together (`compiled`) and all archives (`all`);
- static and shared packages for every configuration that contains a compiled archive;
- Release builds.

`--matrix full` adds Debug builds and the `fast-off` / `json-fast-off` profiles.

```bash
python .opencode/skills/bitserializer-packaging/scripts/packaging.py conan --matrix standard --clean
python .opencode/skills/bitserializer-packaging/scripts/packaging.py conan --matrix full --clean
python .opencode/skills/bitserializer-packaging/scripts/packaging.py conan --dry-run --matrix standard
```

`--clean` removes cached `bitserializer/*` packages and the recipe's `test_package/build` / `test_package/CMakeUserPresets.json` before the run. The script also removes those test-package artifacts at the end. Use it when iterating on the recipe, otherwise stale `test_package` build files and packages can hide a regression.

Select a subset explicitly:

```bash
python .opencode/skills/bitserializer-packaging/scripts/packaging.py conan `
    --versions all `
    --profiles core,csv,msgpack,builtin `
    --build-types Release `
    --shared both
```

Notes:

- Header-only configurations do not have a `shared` option; the script skips shared/static duplication for them.
- `with_json` and `with_fast_float` are skipped automatically for versions that do not support them.
- A failed configuration is recorded and the matrix continues; use `--fail-fast` to stop immediately.
- A failure for an old RapidYAML configuration may be a real incompatibility between that BitSerializer release and the current CCI RapidYAML version. Do not hide it by widening the range.
- The matrix discovers archive options from the release tag's `include/bitserializer/*_archive.h` and compiled archives from `src/<archive>/*.cpp`, then intersects them with the recipe options. It warns when the source tree contains an archive without a matching recipe option, or when the recipe exposes an option whose archive no longer exists in the source tree. Use `--strict` to turn either mismatch into a failure.
- `--strict` also fails when the current repository version is missing from `config.yml`. This prevents a clean matrix over older versions from looking like a green run for the release in progress.
- If the git tag for a version is missing, discovery stops instead of guessing the option set.

### When the archive set changes

The script is an accelerator, not the source of truth. When an archive is added or removed, audit every consumer of the archive list manually:

- vcpkg: `vcpkg.json` features, `portfile.cmake` feature mapping, `usage`.
- Conan: `options`, `default_options`, `_is_header_only()`, `generate()`, `package_info()` and `test_package`.
- BCR: `presubmit.yml` build targets and any module test.
- Repository: `BUILD.bazel`, `tests/acceptance_tests`, CI matrices, README supported-format table.
- Release notes and migration guide for deprecations or removals.

For a removal such as the deprecated RapidJSON archive, also guard the recipe by version so older releases keep their historical option while the new release removes it.

After the package is in the local cache, run the acceptance tests:

```bash
python .opencode/skills/bitserializer-packaging/scripts/packaging.py conan-acceptance `
    --version <version> --profile all --build-type Release
```

The acceptance command creates a temporary Conan consumer that requires `bitserializer/<version>` and `gtest`, configures `tests/acceptance_tests` with the Conan toolchain and runs CTest. Use `--shared` for a shared package; `conan create` already runs the recipe's own `test_package` for both static and shared configurations.

Check the package contents and generator output as well:

- headers are present under `include/bitserializer/`;
- the JSON/CSV/MsgPack libraries are present for compiled configurations;
- `lib/cmake` or the generated CMakeDeps files expose the expected components;
- the license is under `licenses/`;
- no build directory or source tree leaked into the package.

## 6. Commit and PR

Branch from the current `conan-io/conan-center-index` master. Suggested commit:

```text
bitserializer: add version <version>
```

Open the PR with the standard CCI template. Keep the template's `Changes to recipe: **bitserializer/<version>**` line, start the Motivation with the release announcement and link, and prefix the details with `Recipe changes since <old>:`, so the bullets are read as recipe changes and not as upstream library features. Mention:

- the new built-in JSON archive and the `with_json` option;
- `with_fast_float=True` by default and its new `fast_float` dependency;
- the RapidYAML range fix;
- removal of the obsolete include patch if applicable;
- the exact `conan create` matrix (versions, profiles, Debug/Release) and that `test_package` passes.

The `Job scheduler` check reports `action_required` right after the PR is opened: CI needs a team member to inspect the PR before the build matrix starts. This is the normal state, not a failure, and it applies to draft PRs too. Record the PR URL, confirm the body rendered as expected, and mark the PR ready for review once it is complete, so it enters the review queue.

Conan Center requires two maintainer approvals, and the queue is long: expect about a week from opening to merge, with the CI approval usually arriving within the first few business days. Do not nudge before the fifth business day, and answer review comments in the thread instead of rewriting the commit history; fold requested fixes into the branch with normal commits and keep the branch rebased when `Related Pull Requests` reports a conflict.

Do not push or open the PR until the user explicitly approves.
