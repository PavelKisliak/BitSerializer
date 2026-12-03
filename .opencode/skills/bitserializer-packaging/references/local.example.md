# Local paths

This repository is public. Keep machine-specific paths out of tracked files.

Copy this file to `local.md` and fill in the paths for your machine. `local.md` is ignored by Git and `packaging.py` loads its `$env:NAME = 'value'` lines automatically. Alternatively, set the environment variables directly.

```powershell
$env:BITSERIALIZER_REPO        = '<path-to-BitSerializer-clone>'
$env:BITSERIALIZER_VCPKG_FORK  = '<path-to-vcpkg-fork>'
$env:BITSERIALIZER_VCPKG_ROOT  = '<path-to-vcpkg-clone-used-for-builds>'
$env:BITSERIALIZER_CONAN_FORK  = '<path-to-conan-center-index-fork>'
$env:BITSERIALIZER_BCR_FORK    = '<path-to-bazel-central-registry-fork>'
```

Optional tools and settings:

```powershell
$env:VCPKG_ROOT    = $env:BITSERIALIZER_VCPKG_ROOT
$env:BAZEL_SH      = '<path-to-Git-bash.exe>'
$env:BITSERIALIZER_BAZEL_OUTPUT_USER_ROOT = '<short-output-base, e.g. C:\bo>'
```

Notes:

- `BITSERIALIZER_VCPKG_FORK` is the vcpkg clone containing the `bitserializer` port and version database.
- `BITSERIALIZER_VCPKG_ROOT` is the vcpkg clone used to build and test packages. It must contain the `bitserializer` port being tested.
- `BITSERIALIZER_CONAN_FORK` is the Conan Center Index fork.
- `BITSERIALIZER_BCR_FORK` is the Bazel Central Registry fork.
- On Windows, run package tests from an environment that has the MSVC toolchain available, for example a Visual Studio Developer PowerShell.
- `BITSERIALIZER_BAZEL_OUTPUT_USER_ROOT` keeps Bazel's output base short, which avoids a long runfiles path on Windows. The `bcr` command passes it as `--output_user_root`.
- Do not commit `local.md`, tokens, GitHub credentials or remotes that contain personal access tokens.
