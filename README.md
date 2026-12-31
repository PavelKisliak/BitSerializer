# BitSerializer

![GitHub Release](https://img.shields.io/github/v/release/PavelKisliak/BitSerializer?color=blue) [![Vcpkg Version](https://img.shields.io/vcpkg/v/bitserializer?color=blue)](https://vcpkg.link/ports/bitserializer) [![Conan Center](https://img.shields.io/conan/v/bitserializer?color=blue)](https://conan.io/center/recipes/bitserializer) [![BCR Version](https://img.shields.io/badge/dynamic/json?url=https%3A%2F%2Fbcr.bazel.build%2Fmodules%2Fbitserializer%2Fmetadata.json&query=%24.versions%5B-1%3A%5D&label=BCR%20Version&color=blue)](https://registry.bazel.build/modules/bitserializer) [![MIT license](https://img.shields.io/badge/License-MIT-blue.svg)](license.txt) [![Build Status](https://dev.azure.com/real0793/BitSerializer/_apis/build/status%2FGitHub-BitSerializer?branchName=master)](https://dev.azure.com/real0793/BitSerializer/_build/latest?definitionId=5&branchName=master) [![Coverage](https://img.shields.io/azure-devops/coverage/real0793/BitSerializer/5?branch=master)](https://dev.azure.com/real0793/BitSerializer/_build/latest?definitionId=5&branchName=master)

## Main features:
- One common interface allows easy switching between formats JSON, XML, YAML, CSV and MsgPack.
- Modular architecture lets you include only the serialization archives you need.
- Compile-time validation of format rules (e.g. JSON allows primitives as roots, while CSV only allows arrays).
- Non-intrusive¹, functional serialization style allows branching logic.
- Loading named fields in any order preserves model compatibility across versions.
- Customizable validation produces a detailed list of errors for deserialized values.
- Post-load refiners transform deserialized data, for example, trimming strings or setting default values.
- Seamless handling of optional and required fields, bypassing the need to use `std::optional`.
- Configurable set of policies to control overflow and type mismatch errors.
- Serialization support for almost all STD containers and types (including Unicode strings like `std::u16string`).
- Payload passthrough of unprocessed data structures with minimal serialization overhead.
- Enums can be serialized as integers or strings, giving you full control over representation.
- Efficient deserialization from streams with bounded memory usage (built-in JSON/CSV/MsgPack archives).
- Full Unicode support with automatic detection and transcoding (except YAML).
- Built-in string conversion for enums, classes, chrono types and UTF encoding.

 ¹ Non-intrusive — serialization logic is defined outside user classes, so their source code stays unchanged.<br />

### Supported formats:
| Format | Dependency | Encoding | Pretty format | Payload passthrough | Streaming |
| ------ | ------ | ------ | :---: | :---: | :---: |
| JSON/JSONC | Built-in | UTF8-32 (LE/BE) | ✅ | ✅ | ✅ |
| MsgPack | Built-in | Binary | N/A | ✅ | ✅ |
| CSV | Built-in | UTF8-32 (LE/BE) | N/A | ❌ | ✅ |
| JSON (deprecated) | [RapidJSON](https://github.com/Tencent/rapidjson) | UTF8-32 (LE/BE) | ✅ | ✅ | ❌ |
| XML | [PugiXml](https://github.com/zeux/pugixml) | UTF8-32 (LE/BE) | ✅ | ❌ | ❌ |
| YAML | [RapidYAML](https://github.com/biojppm/rapidyaml) | UTF-8 | N/A | ❌ | ❌ |

Legend: ✅ supported · ❌ not supported · N/A — not applicable to the format

Streaming: incremental processing in chunks with bounded memory usage, so documents larger than available RAM can be loaded from streams. All archives support I/O via `std::stream`, but DOM-based archives (RapidJSON, PugiXml, RapidYAML) keep the whole document in memory.

> [!WARNING]
> The RapidJSON-based JSON archive is deprecated in favor of the built-in implementation (`BitSerializer::Json::JsonArchive`, see `bitserializer/json_archive.h`), which is self-contained, with optional fast_float acceleration for faster floating-point parsing. The built-in implementation is about 3x faster for saving to memory and, with fast_float enabled (the default for this repository and prebuilt packages), roughly 2.2-2.5x faster for loading from memory; without fast_float it is about 1.7-2x faster. Stream I/O is substantially faster in both cases, while offering the same functionality.
>
> The deprecated archive remains available during the transition period — please report any issues at [BitSerializer issues](https://github.com/PavelKisliak/BitSerializer/issues).

### Requirements:
 - C++ 17 (VS 2019, GCC-8, CLang-8, AppleCLang-12, Clang-cl¹).
 - Supported platforms: Windows, Linux, MacOS (x86, x64, arm32, arm64, arm64be²).
 - The RapidJSON, PugiXml and RapidYAML archives depend on third-party libraries; the built-in JSON, CSV and MsgPack archives are self-contained, with optional fast_float acceleration for faster floating-point parsing.

 ¹ Versions of the RapidYaml base library less than v0.11.1 does not support Clang-cl(Windows).<br />
 ² Versions of the RapidYaml base library less than v0.7.1 may be unstable on ARM architecture.

### Limitations:
 - Work without exceptions is not supported.

___
## Table of contents
- [Getting started](#getting-started)
  - [Hello world](#hello-world)
  - [Performance overview](#performance-overview)
  - [How to install](#how-to-install)
    - [VCPKG](#vcpkg)
    - [Conan 2](#conan-2)
    - [Bazel](#bazel)
    - [Installation via CMake on a Unix system](#installation-via-cmake-on-a-unix-system)
    - [How to use with CMake](#how-to-use-with-cmake)
    - [How to use with CMake FetchContent](#how-to-use-with-cmake-fetchcontent)
- [Serializing classes](#serializing-classes)
  - [Serializing class](#serializing-class)
  - [Serializing base class](#serializing-base-class)
  - [Serializing third party class](#serializing-third-party-class)
- [Supported data types](#supported-data-types)
  - [Serialization STD types](#serialization-std-types)
    - [Serialization of std::map](#serialization-of-stdmap)
    - [Serialization of date and time](#serialization-of-date-and-time)
    - [Serialization of std::variant](#serialization-of-stdvariant)
  - [Serializing enum types](#serializing-enum-types)
  - [Unicode support](#unicode-support)
- [Serializing custom types](#serializing-custom-types)
  - [Serializing custom string types](#serializing-custom-string-types)
  - [Serializing a class that represents an array](#serializing-a-class-that-represents-an-array)
- [Formats and I/O](#formats-and-io)
  - [Serializing to multiple formats](#serializing-to-multiple-formats)
  - [Input and output data types](#input-and-output-data-types)
  - [Serialization to streams and files](#serialization-to-streams-and-files)
- [Serialization options](#serialization-options)
- [Advanced loading](#advanced-loading)
  - [Payload passthrough of unprocessed data structures](#payload-passthrough-of-unprocessed-data-structures)
  - [Conditional loading and versioning](#conditional-loading-and-versioning)
  - [Serialization status](#serialization-status)
- [Error handling and validation](#error-handling-and-validation)
  - [Error handling](#error-handling)
  - [Validation of deserialized values](#validation-of-deserialized-values)
  - [Post-load data refinement](#post-load-data-refinement)
  - [Compile-time format validation](#compile-time-format-validation)
- [Additional information](#additional-information)
  - [What else to read](#what-else-to-read)
  - [Thanks](#thanks)

___

## Getting started
A quick overview of BitSerializer: a hello-world example, performance characteristics, and installation instructions.

### Hello world
Let's get started with a traditional "Hello world!" example that demonstrates BitSerializer's serialization features, such as validation (e.g., email and phone number formats), post-load value refinement (trimming whitespace, case conversion, fallbacks), handling optional fields, and converting between formats (JSON to CSV).
The example highlights the flexibility of the library in handling different data types, including `std::chrono`, Unicode strings, and data integrity through required/optional constraints.
```cpp
#include <iostream>
#include "bitserializer/bit_serializer.h"
#include "bitserializer/json_archive.h"
#include "bitserializer/csv_archive.h"
#include "bitserializer/types/std/optional.h"
#include "bitserializer/types/std/vector.h"
#include "bitserializer/types/std/chrono.h"

using namespace BitSerializer;
using JsonArchive = BitSerializer::Json::JsonArchive;
using CsvArchive = BitSerializer::Csv::CsvArchive;

struct User
{
    // Mandatory fields
    uint64_t Id = 0;
    std::u16string Name;
    std::chrono::system_clock::time_point Birthday;
    std::string Email;
    // Regular field (no `std::optional`): an absent or `null` key keeps the default value
    std::string PhoneNumber;
    // Optional field: an absent or `null` value is preserved and skipped when saving
    std::optional<std::u32string> NickName;
    std::string Language;

    template <class TArchive>
    void Serialize(TArchive& archive)
    {
        archive << KeyValue("Id", Id, Required());
        // Using the `Required()` validator with a custom error message (can be ID of localization string)
        archive << KeyValue("Birthday", Birthday, Required("Birthday is required"));
        archive << KeyValue("Name", Name, Required(), Validate::MaxSize(32));
        archive << KeyValue("Email", Email, Required(), Refine::TrimWhitespace(), Validate::Email());
        // Optional field (should be empty or contain a valid phone number)
        archive << KeyValue("PhoneNumber", PhoneNumber, Refine::TrimWhitespace(), Validate::PhoneNumber());
        // `OmitIfNull` skips an empty value when saving (CSV writes an empty cell)
        archive << KeyValue("NickName", OmitIfNull(NickName));
        // Use fallback value "en" if missing data
        archive << KeyValue("Language", Language, Refine::ToLowerCase(), Fallback("en"));
    }
};

int main()  // NOLINT(bugprone-exception-escape)
{
    const char* sourceJson = R"([
{ "Id": 1, "Birthday": "1998-05-15T00:00:00Z", "Name": "John Doe", "Email": "john.doe@example.com", "PhoneNumber": "+(123) 4567890", "NickName": "JD" },
{ "Id": 2, "Birthday": "1993-08-20T00:00:00Z", "Name": "Alice Smith", "Email": "alice.smith@example.com", "PhoneNumber": "+(098) 765-43-21", "NickName": "Ali" },
{ "Id": 3, "Birthday": "2001-03-10T00:00:00Z", "Name": "Ivan Petrov", "Email": "ivan.petrov@example.com", "PhoneNumber": null, "Language": "RU" }
])";

    // Load list of users from JSON
    std::vector<User> users;
    BitSerializer::LoadObject<JsonArchive>(users, sourceJson);

    // Save back to JSON: empty `OmitIfNull` fields are omitted, regular empty fields are written as ""
    SerializationOptions jsonOptions;
    jsonOptions.formatOptions.enableFormat = true;
    jsonOptions.formatOptions.paddingChar = ' ';
    jsonOptions.formatOptions.paddingCharNum = 4;
    std::string json;
    BitSerializer::SaveObject<JsonArchive>(users, json, jsonOptions);

    // Save to CSV: empty fields are written as empty cells
    std::string csv;
    BitSerializer::SaveObject<CsvArchive>(users, csv);

    std::cout << "JSON:\n" << json << "\nCSV:\n" << csv << std::endl;
    return EXIT_SUCCESS;
}
```
Example output:
```
JSON:
[
    {
        "Id": 1,
        "Birthday": "1998-05-15T00:00:00.0000000Z",
        "Name": "John Doe",
        "Email": "john.doe@example.com",
        "PhoneNumber": "+(123) 4567890",
        "NickName": "JD",
        "Language": "en"
    },
    {
        "Id": 2,
        "Birthday": "1993-08-20T00:00:00.0000000Z",
        "Name": "Alice Smith",
        "Email": "alice.smith@example.com",
        "PhoneNumber": "+(098) 765-43-21",
        "NickName": "Ali",
        "Language": "en"
    },
    {
        "Id": 3,
        "Birthday": "2001-03-10T00:00:00.0000000Z",
        "Name": "Ivan Petrov",
        "Email": "ivan.petrov@example.com",
        "PhoneNumber": "",
        "Language": "ru"
    }
]
CSV:
Id,Birthday,Name,Email,PhoneNumber,NickName,Language
1,1998-05-15T00:00:00.0000000Z,John Doe,john.doe@example.com,+(123) 4567890,JD,en
2,1993-08-20T00:00:00.0000000Z,Alice Smith,alice.smith@example.com,+(098) 765-43-21,Ali,en
3,2001-03-10T00:00:00.0000000Z,Ivan Petrov,ivan.petrov@example.com,,,ru
```

> [!NOTE]
> String input (`std::string`, `std::string_view`, or another string type accepted by the archive) is
> treated as already-decoded text and must not contain a BOM. Use the stream/file overloads when the
> source may contain a BOM or another encoding; see [Input and output data types](#input-and-output-data-types).

BitSerializer treats missing fields as optional by default: a missing field keeps the member default, and `Fallback` can substitute a value when the field is absent or skipped by a policy (an explicit `null` is preserved). Use `std::optional` with `OmitIfNull` when absence must be preserved as a distinct state: an empty value is skipped on saving (CSV writes an empty cell). You can enforce mandatory fields using the `Required()` validator. The library's robust validation system collects all invalid fields during deserialization, enabling comprehensive error reporting (with localization support if needed). Additionally, BitSerializer ensures type safety by throwing exceptions for type mismatches or overflow errors, such as when deserializing values that exceed the capacity of the target type.

### Performance overview
BitSerializer prioritizes reliability and usability, but we understand that performance remains a critical factor for serialization libraries.
This chapter provides an overview of the performance characteristics of BitSerializer across various serialization formats, as well as comparisons with the third-party libraries behind the XML/YAML archives and with independent JSON/MsgPack competitors: RapidJSON, msgpack-cxx, PugiXml and RapidYAML.

#### Key performance insights
- Formats implemented natively in BitSerializer (built-in JSON/JSONC, CSV and MsgPack) demonstrate excellent performance due to their DOM-free architecture. This approach eliminates intermediate object tree construction, enabling direct serialization/deserialization to/from streams.
- The XML and YAML archives are built on top of PugiXml and RapidYAML; despite the overhead of the unified BitSerializer abstraction, their benchmark rows match or slightly outperform direct usage of these libraries, largely because number parsing and formatting go through BitSerializer's own faster conversion routines. The built-in JSON/JSONC and MsgPack archives are independent implementations and are compared directly with RapidJSON and msgpack-cxx.
- All formats support non-linear loading of named fields, but maximum performance can be achieved when loading in the same order. This feature is important for compatibility and flexibility when working with complex models (e.g. for updating models).
- Low-level byte scanning and comparison in the built-in archives are SIMD-accelerated (SSE2/NEON) where available, with a portable scalar fallback.
- Hot paths are inlined selectively: performance-critical code gets forced inlining, while larger or cold paths stay out-of-line. This keeps the runtime fast without unnecessarily growing the resulting executable; optimizations that trade a noticeable code-size increase for a marginal speedup are not adopted.
- Floating-point parsing in the built-in JSON archive and `Convert` can optionally use [fast_float](https://github.com/fastfloat/fast_float), auto-detected through the `FastFloat` CMake package (install the `fast-float` vcpkg package or provide `FastFloat` separately). It can be several times faster than `std::from_chars` for `float`/`double`, falls back automatically when the package is unavailable, and adds only a small amount of code to a typical executable. Prebuilt release packages bundle the fast_float headers, so consumers do not need a separate FastFloat package.

#### Comparing "Parsers" and "Serializers" library classes
It is important to note that comparing "Serialization" classes (like BitSerializer) with "Parser" classes (such as RapidJSON, NlohmannJson, PugiXml, or RapidYAML) may not always be entirely fair. These two categories of libraries differ fundamentally in their design and purpose:
- **Parsers:** Typically operate on a DOM-based model, where the entire document is loaded into memory before processing. This approach is well-suited for tasks requiring extensive manipulation of the data structure but can introduce overhead during serialization and deserialization.
- **Serializers:** Focus on streaming serialization, where data is processed incrementally without the need to build an intermediate DOM. This approach is generally faster and more memory-efficient but may lack some of the advanced manipulation features offered by parsers.

It should be noted, that the historical distinction between "DOM parsers" and "stream serializers" is increasingly blurred by modern libraries offering hybrid approaches (e.g. SAX, "on demand").

The benchmark compares the built-in JSON archive with RapidJSON, the MsgPack archive with msgpack-cxx, and the XML/YAML archives with PugiXml and RapidYAML. For XML and YAML the BitSerializer archive is built on the same library: the comparison shows the overhead of the unified abstraction offset by BitSerializer's own number conversion routines, which are faster than the base libraries' built-in conversion (for example, PugiXml's `as_int()`/`as_double()`), especially with clang. For JSON and MsgPack the implementations are independent, so the comparison is closer to a like-for-like performance test.

Most of the compared libraries are DOM-based parsers/serializers, while the BitSerializer built-in archives stream directly into the target object. This distinction explains part of the difference and is why the JSON/MsgPack rows are useful alongside the raw parser comparisons.

#### Comparison of serialized data size
In addition to performance metrics, the size of the serialized output is another important factor to consider when choosing a serialization format.
Below is a comparison of the serialized output sizes (in bytes) for the same test model using different formats:

![image info](benchmarks/archives/benchmark_results/serialization_output_size_chart.png)

For this test model, MsgPack (10863 bytes) is smaller than JSON (12481), YAML (13290) and XML (15636). CSV is the most compact format (8886 bytes), making it a good choice for storage and transmission of tabular data.

#### Performance test methodology
- ***Metrics:*** To evaluate the performance of BitSerializer, we measure the number of fields processed per millisecond (`fields/ms`) during serialization and deserialization. This metric allows us to objectively compare the efficiency of different formats and libraries.
- **Test model:** The [test model](benchmarks/archives/test_model.h) consists of an array of objects containing various data types compatible with all supported formats. This ensures a fair comparison of formats since the same data structure is used for all tests.
- **Library versions:** Third-party library versions are included in the chart labels (RapidJson 1.1.0, PugiXml 1.16.0, RapidYaml 0.16.0, msgpack-cxx 9.0.0); results depend on the library version, compiler and hardware.
- **Environment:** The published chart was produced with clang-cl 19.1.5 in C++23 mode on x64; other compilers and optimization flags may produce different numbers.

#### Performance test results
![image info](benchmarks/archives/benchmark_results/serialization_speed_chart.png)

Raw data: [`serialization_speed_report.json`](benchmarks/archives/benchmark_results/serialization_speed_report.json) (compiled/tested on Win/clang-cl/CXX23).

In the current benchmark, the built-in JSON archive is faster than RapidJSON on both save and load, and MsgPack is faster than msgpack-cxx. The XML and YAML archives perform on par with their base libraries (slightly faster in this run): the overhead of the unified abstraction is offset by BitSerializer's faster number conversion. CSV is the most compact format, but has no direct competitor in this benchmark. For most applications, BitSerializer provides a good combination of reliability, feature completeness and performance.

### How to install
XML and YAML require third-party libraries, while the built-in JSON, CSV and MsgPack archives are self-contained (optional fast_float acceleration can be enabled). You can install only the ones which you need.
The easiest way is to use one of supported package managers, in this case, third-party libraries will be installed automatically.
Please follow [instructions](#what-else-to-read) for specific archives.

#### VCPKG
Just add BitSerializer to manifest file (`vcpkg.json`) in your project:
```json
{
    "dependencies": [
        {
            "name": "bitserializer",
            "features": [ "json-archive", "pugixml-archive", "rapidyaml-archive", "csv-archive", "msgpack-archive" ]
        }
    ]
}
```
The latest available version: [![Vcpkg Version](https://img.shields.io/vcpkg/v/bitserializer?color=blue)](https://vcpkg.link/ports/bitserializer)

Enumerate features which you need, by default all are disabled. Use like as usual in the [Cmake](#how-to-use-with-cmake).

Alternatively, you can install the library via the command line:
```shell
> vcpkg install bitserializer[json-archive,pugixml-archive,rapidyaml-archive,csv-archive,msgpack-archive]
```
In the square brackets enumerated all available formats, install only which you need.

#### Conan 2
The recipe of BitSerializer is available on [Conan-center](https://github.com/conan-io/conan-center-index), just add BitSerializer to `conanfile.txt` in your project and enable archives which you need via options (by default all are disabled):
```
[requires]
bitserializer/x.xx

[options]
bitserializer/*:with_json=True
bitserializer/*:with_pugixml=True
bitserializer/*:with_rapidyaml=True
bitserializer/*:with_csv=True
bitserializer/*:with_msgpack=True
```
Replace `x.xx` with the latest available version: [![Conan Center](https://img.shields.io/conan/v/bitserializer?color=blue)](https://conan.io/center/recipes/bitserializer)

#### Bazel

BitSerializer can be consumed as a Bazel module. The built-in archives (JSON, CSV, MsgPack) require no third-party packages, and the optional `fast_float` dependency is fetched automatically.

The PugiXml and RapidYAML archive targets are header-only wrappers. Add the corresponding third-party module and target explicitly when you use the XML/YAML archives; JSON/CSV/MsgPack-only consumers do not pull PugiXml or RapidYAML into their module graph.

```starlark
# MODULE.bazel
bazel_dep(name = "rules_cc", version = "0.2.28")
bazel_dep(name = "bitserializer", version = "x.xx.x")
# Only when using the XML/YAML archives:
bazel_dep(name = "pugixml", version = "1.15.bcr.1")
bazel_dep(name = "rapidyaml", version = "0.15.2")
```

Replace `x.xx.x` with the latest available version: [![BCR Version](https://img.shields.io/badge/dynamic/json?url=https%3A%2F%2Fbcr.bazel.build%2Fmodules%2Fbitserializer%2Fmetadata.json&query=%24.versions%5B-1%3A%5D&label=BCR%20Version&color=blue)](https://registry.bazel.build/modules/bitserializer)

```starlark
# BUILD.bazel
load("@rules_cc//cc:cc_binary.bzl", "cc_binary")

cc_binary(
    name = "app",
    srcs = ["main.cpp"],
    deps = [
        "@bitserializer//:json_archive",
        "@bitserializer//:csv_archive",
        "@bitserializer//:msgpack_archive",
        # Third-party archives (also add the bazel_dep entries above):
        "@bitserializer//:pugixml_archive",
        "@pugixml//:pugixml",
        "@bitserializer//:rapidyaml_archive",
        "@rapidyaml//:rapidyaml",
    ],
)
```

Every dependency is namespaced by the module repository (`@bitserializer`), so target names such as `json_archive` or `csv_archive` do not collide with other libraries. The `pugixml_archive` and `rapidyaml_archive` targets only expose the BitSerializer headers; linking the third-party target is the consumer's responsibility.

Available targets: `@bitserializer//:core`, `@bitserializer//:json_archive`, `@bitserializer//:csv_archive`, `@bitserializer//:msgpack_archive`, `@bitserializer//:pugixml_archive` and `@bitserializer//:rapidyaml_archive`. The shortform `@bitserializer` is an alias for `@bitserializer//:core`.

If the required version is not available in your Bazel registry yet (or you want to track an unreleased commit), point the dependency at the repository with `git_override`:

```starlark
bazel_dep(name = "bitserializer", version = "x.xx.x")
git_override(
    module_name = "bitserializer",
    remote = "https://github.com/PavelKisliak/BitSerializer.git",
    commit = "<commit-hash>",  # or tag = "<release-tag>"
)
```

#### Installation via CMake on a Unix system
```sh
$ git clone https://github.com/PavelKisliak/BitSerializer.git
$ # Enable only archives which you need (by default all are disabled)
$ cmake bitserializer -B bitserializer/build -DBUILD_JSON_ARCHIVE=ON -DBUILD_PUGIXML_ARCHIVE=ON -DBUILD_RAPIDYAML_ARCHIVE=ON -DBUILD_CSV_ARCHIVE=ON -DBUILD_MSGPACK_ARCHIVE=ON
$ sudo cmake --build bitserializer/build --config Debug --target install
$ sudo cmake --build bitserializer/build --config Release --target install
```
By default, will be built a static library, add the CMake parameter `-DBUILD_SHARED_LIBS=ON` to build shared.
You will also need to install dev-packages of base libraries (the built-in JSON, CSV and MsgPack archives do not require any dependencies), currently available only `libpugixml-dev`, the RapidYaml library needs to be compiled manually.

> [!IMPORTANT]
> Make sure your application and library are compiled with the same options (C++ standard, optimization flags, runtime type, etc.) to avoid binary incompatibility issues.

#### How to use with CMake
```cmake
# Built-in archives require no components. Third-party archives are enabled explicitly.
find_package(bitserializer CONFIG REQUIRED
    COMPONENTS pugixml rapidyaml)
# Link only archives which you need
target_link_libraries(${PROJECT_NAME} PRIVATE
    BitSerializer::json-archive
    BitSerializer::pugixml-archive
    BitSerializer::rapidyaml-archive
    BitSerializer::csv-archive
    BitSerializer::msgpack-archive
)
```

#### How to use with CMake FetchContent
Instead of installing the library, you can download and build it as part of your own CMake project:
```cmake
include(FetchContent)

FetchContent_Declare(bitserializer
    GIT_REPOSITORY https://github.com/PavelKisliak/BitSerializer.git
    GIT_TAG <version-tag>)  # e.g. the latest release tag, or a branch/commit hash

# Enable only archives which you need (by default all are disabled)
set(BUILD_JSON_ARCHIVE    ON CACHE BOOL "" FORCE)
set(BUILD_CSV_ARCHIVE     ON CACHE BOOL "" FORCE)
set(BUILD_MSGPACK_ARCHIVE ON CACHE BOOL "" FORCE)
# Third-party archives (XML, YAML) are also available:
# set(BUILD_PUGIXML_ARCHIVE   ON CACHE BOOL "" FORCE)
# set(BUILD_RAPIDYAML_ARCHIVE ON CACHE BOOL "" FORCE)
# Keep the fetched dependency lean
set(BUILD_TESTS      OFF CACHE BOOL "" FORCE)
set(BUILD_SAMPLES    OFF CACHE BOOL "" FORCE)
set(BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(bitserializer)

target_link_libraries(${PROJECT_NAME} PRIVATE
    BitSerializer::json-archive
    BitSerializer::csv-archive
    BitSerializer::msgpack-archive)
```

The built-in archives (JSON, CSV, MsgPack) are self-contained (optional fast_float acceleration is auto-detected) and are the simplest option for `FetchContent`. Archives based on third-party libraries (`PugiXml`, `RapidYAML`) rely on `find_package()`, so make sure their dependencies are discoverable (for example, by setting the VCPKG toolchain file) before `FetchContent_MakeAvailable()`.

> [!NOTE]
> Replace `<version-tag>` with the [latest release](https://github.com/PavelKisliak/BitSerializer/releases) tag to pin a specific version; `GIT_TAG` can also be a branch name or a commit hash. The built-in JSON archive (`BitSerializer::json-archive`) is available since 0.91.0; if your package manager does not provide it yet, use the release tag with `FetchContent` or a prebuilt package.

> [!TIP]
> Add `GIT_SHALLOW TRUE` to `FetchContent_Declare()` for a faster clone when `GIT_TAG` is a tag or branch (it is ignored for commit hashes):
> ```cmake
> FetchContent_Declare(bitserializer
>     GIT_REPOSITORY https://github.com/PavelKisliak/BitSerializer.git
>     GIT_TAG <version-tag>
>     GIT_SHALLOW TRUE)
> ```
> On CMake 3.24+ you can also prefer an already installed package and only download as a fallback via [`FIND_PACKAGE_ARGS`](https://cmake.org/cmake/help/latest/module/FetchContent.html#command:fetchcontent_declare):
> ```cmake
> FetchContent_Declare(bitserializer
>     GIT_REPOSITORY https://github.com/PavelKisliak/BitSerializer.git
>     GIT_TAG <version-tag>
>     FIND_PACKAGE_ARGS CONFIG)
> ```
> The downloaded sources are cached in `${CMAKE_BINARY_DIR}/_deps` and reused on subsequent configures.

If you prefer not to build the library at all, the [GitHub Releases](https://github.com/PavelKisliak/BitSerializer/releases) page provides prebuilt packages for some platforms and compilers. Each package contains headers, the `share/bitserializer` CMake config, and libraries for all archives, but **not** their third-party dependencies (PugiXml, RapidYAML) — you still need to install those yourself if you use the corresponding archives. Unpack the package and point `find_package()` at its `share/bitserializer` directory:
```cmake
# By default only the core package is required.
# Add COMPONENTS pugixml rapidyaml (or any subset) for third-party archives.
find_package(bitserializer CONFIG REQUIRED
    PATHS ${CMAKE_CURRENT_SOURCE_DIR}/libs/bitserializer/share/bitserializer
    NO_DEFAULT_PATH)
```

> [!NOTE]
> Prebuilt packages embed fast_float (MIT) and bundle its headers under `include/bitserializer/third_party/fast_float`, so a separate FastFloat package is not required; its notice is installed as `share/doc/bitserializer/fast_float.txt`. PugiXml and RapidYAML are not bundled and remain optional external dependencies with their own licenses.

Each package contains both Debug and Release libraries; Windows packages also include PDB files for Debug builds. Debug libraries require the matching Debug runtime/toolset.

> [!IMPORTANT]
> Prebuilt packages are tied to a specific compiler, platform, C++ standard, linkage, and (on Windows) runtime library. Make sure they match your application exactly, or build from source instead.

## Serializing classes
The primary scenario — making a class serializable via the internal `Serialize()` method or an external `SerializeObject()` function.

### Serializing class
There are two ways to serialize a class:

  * Internal public method `Serialize()` - good way for your own classes.
  * External global function `SerializeObject()` - used for third party class (no access to sources).

Below example demonstrates how to implement internal serialization method:
```cpp
#include "bitserializer/bit_serializer.h"
#include "bitserializer/json_archive.h"

using JsonArchive = BitSerializer::Json::JsonArchive;

class TestSimpleClass
{
public:
    TestSimpleClass()
        : testBool(true)
        , testString(L"Hello world!")
    {
        for (size_t i = 0; i < 3; i++)
        {
            for (size_t k = 0; k < 2; k++) {
                testTwoDimensionArray[i][k] = i * 10 + k;
            }
        }
    }

    template <class TArchive>
    void Serialize(TArchive& archive)
    {
        using namespace BitSerializer;
        archive << KeyValue("TestBool", testBool);
        archive << KeyValue("TestString", testString);
        archive << KeyValue("TestTwoDimensionArray", testTwoDimensionArray);
    };

private:
    bool testBool;
    std::wstring testString;
    size_t testTwoDimensionArray[3][2];
};

int main()
{
    auto simpleObj = TestSimpleClass();
    auto result = BitSerializer::SaveObject<JsonArchive>(simpleObj);
    return 0;
}
```
Returns result
```json
{
    "TestBool": true,
    "TestString": "Hello world!",
    "TestTwoDimensionArray": [
        [0, 1],
        [10, 11],
        [20, 21]
    ]
}
```
For serializing a named object please use helper class `KeyValue` which takes `key` and `value` as constructor arguments. Usually the type of key is UTF-8 string, but you are free to use any other convertible type (`std::u16string`, `std::u32string` or any numeric types). For example, MsgPack archive has native support for numbers as keys, they will be converted to string when use with another archives. For get maximum performance, better to avoid any conversions.

> [!TIP]
> For multi-format code, consider using `PropertyValue` instead of `KeyValue` if you want scalar fields to be serialized as XML attributes automatically. See [Serializing to multiple formats](#serializing-to-multiple-formats) for details.

### Serializing base class
To serialize the base class, use the helper method `BaseObject()`, like as in the next example.
```cpp
template <class TArchive>
void Serialize(TArchive& archive)
{
    archive << BaseObject<MyBaseClass>(*this);
    archive << KeyValue("TestInt", TestInt);
};
```
> [!NOTE]
> Version 0.75 and earlier support serialization of the base class only via the internal `Serialize()` method.

### Serializing third party class
As alternative for internal `Serialize()` method also exists approach with defining global functions, it will be useful in next cases:

 - Sources of serializing class cannot be modified (for example from third party library).
 - When class represents list of some values (such as `std::vector`), see [Serializing a class that represents an array](#serializing-a-class-that-represents-an-array).
 - When you strongly follow single responsibility principle and wouldn't like to include serialization code into class.

> [!NOTE]
> Internal `Serialize()` method has higher priority than global one (in v0.75 was a priority for the global function).

You need to implement `SerializeObject()` in the same namespace as the serializing class, or in `BitSerializer`:
```cpp
class TestThirdPartyClass
{
public:
    TestThirdPartyClass(int x, int y) noexcept
        : x(x), y(y)
    { }

    // Example of public property
    int x;

    // Example of property that is only accessible via a getter/setter
    [[nodiscard]] int GetY() const noexcept { return y; }
    void SetY(const int inY) noexcept { this->y = inY; }

private:
    int y;
};

// Serializes TestThirdPartyClass.
template<typename TArchive>
void SerializeObject(TArchive& archive, TestThirdPartyClass& testThirdPartyClass)
{
    // Serialize public property
    archive << KeyValue("x", testThirdPartyClass.x);

    // Serialize private property
    if constexpr (TArchive::IsLoading())
    {
        int y = 0;
        archive << KeyValue("y", y);
        testThirdPartyClass.SetY(y);
    }
    else
    {
        const int y = testThirdPartyClass.GetY();
        archive << KeyValue("y", y);
    }
}
```
[See full sample](samples/serialize_third_party_class/serialize_third_party_class.cpp)

## Supported data types
Types that BitSerializer handles out of the box, without writing any serialization code.

### Serialization STD types
BitSerializer has built-in serialization for all STD containers and most other commonly used types. For add support of required STD type just need to include related header file.
| Types  | Header |
| ------ | ------ |
| std::basic_string<>, std::pmr::basic_string<> | Part of the basic package |
| std::basic_string_view<> (saving only) | Part of the basic package |
| std::byte | Part of the basic package |
| std::atomic | #include "bitserializer/types/std/atomic.h" |
| std::array | #include "bitserializer/types/std/array.h" |
| std::span (C++20) | #include "bitserializer/types/std/span.h" |
| std::vector, std::pmr::vector | #include "bitserializer/types/std/vector.h" |
| std::deque, std::pmr::deque | #include "bitserializer/types/std/deque.h" |
| std::bitset | #include "bitserializer/types/std/bitset.h" |
| std::list, std::pmr::list | #include "bitserializer/types/std/list.h" |
| std::forward_list, std::pmr::forward_list | #include "bitserializer/types/std/forward_list.h" |
| std::queue, std::priority_queue | #include "bitserializer/types/std/queue.h" |
| std::stack | #include "bitserializer/types/std/stack.h" |
| std::set, std::multiset, std::pmr::set, std::pmr::multiset | #include "bitserializer/types/std/set.h" |
| std::unordered_set, std::unordered_multiset,<br>std::pmr::unordered_set, std::pmr::unordered_multiset | #include "bitserializer/types/std/unordered_set.h" |
| std::map, std::multimap, std::pmr::map, std::pmr::multimap | #include "bitserializer/types/std/map.h" |
| std::unordered_map, std::unordered_multimap,<br>std::pmr::unordered_map, std::pmr::unordered_multimap | #include "bitserializer/types/std/unordered_map.h" |
| std::valarray | #include "bitserializer/types/std/valarray.h" |
| std::pair | #include "bitserializer/types/std/pair.h" |
| std::tuple | #include "bitserializer/types/std/tuple.h" |
| std::optional | #include "bitserializer/types/std/optional.h" |
| std::variant | #include "bitserializer/types/std/variant.h" |
| std::monostate | #include "bitserializer/types/std/variant.h" |
| std::unique_ptr, std::shared_ptr | #include "bitserializer/types/std/memory.h" |
| std::chrono::time_point, chrono::duration,<br>chrono::year_month_day, chrono::hh_mm_ss (C++20) | #include "bitserializer/types/std/chrono.h" |
| std::time_t | #include "bitserializer/types/std/ctime.h" |
| std::filesystem::path | #include "bitserializer/types/std/filesystem.h" |

Few words about serialization smart pointers. There is no any system footprints in output archive, for example empty smart pointer will be serialized as `NULL` type in JSON or in any other suitable way for other archive types. When an object is loading into an empty smart pointer, it will be created, and vice versa, when the loaded object is `NULL` or does not exist, the smart pointer will be reset. Polymorphism are not supported you should take care about such types by yourself.

#### Nullable fields and `OmitIfNull`

`std::optional` and smart pointers are saved as `null` (or another representation supported by the format) when they are empty. For schemas where an absent field is different from an explicit `null` (for example a non-required property of an OpenAPI model), wrap the value with `OmitIfNull`:

```cpp
#include "bitserializer/types/std/optional.h" // serializer for the wrapped type

struct User
{
    std::optional<std::string> email;

    template <class TArchive>
    void Serialize(TArchive& archive)
    {
        archive << KeyValue("email", OmitIfNull(email), Validate::Email());
    }
};
```

With this wrapper an empty value is not written at all (the key is omitted), while a non-empty value is saved as usual. Loading works as for any nullable value: an absent key leaves the value empty. CSV is positional, so an empty value is written as an empty cell instead of being omitted; an empty cell of a string column loads as an empty string, so `OmitIfNull` cannot preserve absence for strings in CSV.

`OmitIfNull` is declared in `bitserializer/nullable.h` and is included by the core header. It works with any nullable class that has an explicit boolean conversion and `operator*`: `std::optional<T>`, `std::unique_ptr<T>`, `std::shared_ptr<T>` and custom optional-like types. Raw pointers and `std::weak_ptr` are not supported. Include the serializer header for the wrapped type as usual (`types/std/optional.h`, `types/std/memory.h`). It only applies to named fields (`KeyValue`, `AttributeValue`, `PropertyValue`); array elements are never omitted. `PropertyValue` resolves nullable values to their underlying type, so a nullable string is serialized as an XML attribute.

Custom nullable types can provide a `Serialize()` overload in their namespace or specialize `BitSerializer::Detail::NullableSerializer`. The serializer returns `SerializationResult`: `Value` when a value was loaded or saved, `Null` for an explicit `null`, `Absent` when the value was omitted, and `Mismatch` or `Overflow` when a policy skipped the value. A non-`Value` load must leave the nullable empty. The type must provide a const boolean conversion and `operator*` returning a reference; `operator*` must be available for const and non-const values. Exceptions from these operators propagate to the caller.

Nullable fields follow the serialization status contract described in [Serialization status](#serialization-status): an explicit `null` loads as `Null` (and resets an existing nullable value), while an absent key loads as `Absent`. CSV is positional and cannot represent a real `null`: an empty cell is `Absent` for non-string fields, `Value("")` for string-like fields, and `Value` for `std::nullptr_t`. Consequently, for CSV an empty cell loads into `std::optional<std::string>` as an engaged empty string, while enum/chrono/ctime cells fail conversion (`Mismatch` or an exception according to policy) and `std::filesystem::path` becomes an empty path (`Value`).

XML attributes are also special: a present empty attribute loads as an empty string/`0` (`Value`), and an absent attribute is `Absent` (including for `std::nullptr_t`).

> [!NOTE]
> For nullable values (`std::optional`, smart pointers, custom nullable types), `Required()` accepts an explicit `null` and rejects only an absent or skipped field, while `Validate::NotNull()` rejects an explicit `null`; combine both to require a non-null value. `Refine::Fallback()` does not overwrite an explicit `null`.

`std::span` is a non-owning view. Saving works for both fixed and dynamic extents; loading writes into the existing span elements, so the target must already reference enough storage and the number of loaded items must match the span size. `std::span<const T>` is save-only.

`std::string_view` and other string views are non-owning, so they are save-only. Loading into a view is not supported — use an owning string type (e.g. `std::string`) for deserialization.

#### Serialization of std::map

Serialization of map-like containers (`std::map`, `std::multimap` and their `unordered` variants) has its own specifics, which deserve a separate chapter. By default a `std::map` is stored as a plain object and a `std::multimap` as a dictionary, but you are not limited to that: you can choose the representation explicitly (`MapAsObject`, `MapAsDictionary`, `MapAsPairs`), control how loaded entries are merged into an existing container (`MapLoadMode`), and use almost any type as a key. This chapter covers all of it.

Let's save a simple map to JSON:
```cpp
std::map<std::string, int> scores = { { "Alice", 90 }, { "Bob", 75 }, { "Carol", 82 } };
auto jsonResult = BitSerializer::SaveObject<JsonArchive>(scores);
```
Returns result
```json
{
    "Alice": 90,
    "Bob": 75,
    "Carol": 82
}
```
Loading is symmetric:
```cpp
std::map<std::string, int> loadedScores;
BitSerializer::LoadObject<JsonArchive>(loadedScores, jsonResult);
```

##### Keys are stored as text

All text formats (JSON, XML, YAML, CSV) use text keys, so BitSerializer converts a map key to a string when saving and back to the key type when loading. Binary formats such as MsgPack store the key natively:
```cpp
std::map<int, std::string> testMap = { { 1, "One" }, { 2, "Two" } };
// JSON    -> { "1": "One", "2": "Two" }   (keys become strings)
// MsgPack -> keys stay as numbers 1, 2
```
Out of the box, all the fundamental types (`bool`, `int`, `float`, ...) and many `std` types (`filesystem::path`, `chrono::time_point`, ...) can be used as map keys. To use your own type as a key, make it convertible to and from a string in one of the supported ways:
- implement the internal `ToString()` / `FromString()` methods;
- provide the external `To(in, out)` functions;
- for a string-like type (one that wraps a character buffer), register it with the `BITSERIALIZER_DECLARE_STRING_TYPE` macro - this exposes a zero-copy view and also makes the type usable as a map key.

See [String conversions](docs/bitserializer_convert.md) for details and examples.

##### Choosing a representation

Not every map fits a plain object. A `std::multimap` (and `std::unordered_multimap`) may hold duplicate keys, which a single object cannot represent - so it is stored as a **dictionary** by default. In total, an associative container can be written in one of three representations, each enabled by a small wrapper:

> [!IMPORTANT]
> The way a `std::multimap` is saved was changed and **is not compatible with version 0.85** - it is now serialized as a dictionary (a sequence of single-key objects) instead of a sequence of `{ key, value }` objects. If you need the previous representation (for example, to read data written by an older version), wrap the container with `MapAsPairs`:
> ```cpp
> BitSerializer::SaveObject<JsonArchive>(BitSerializer::MapAsPairs(testMap), output);
> ```
> The `MapAsObject` and `MapAsDictionary` wrappers are also new and are not available in the previous version 0.85.

| Representation | Wrapper | Default for | YAML example |
| --- | --- | --- | --- |
| Object (mapping) | `MapAsObject` | `std::map`, `std::unordered_map` | `One: 1` |
| Dictionary | `MapAsDictionary` | `std::multimap`, `std::unordered_multimap` | `- One: 1` |
| Pairs | `MapAsPairs` | - | `- key: One`<br>`  value: 1` |

- **Object** (the default for `std::map`) - a set of named values; the order of keys is not defined.
- **Dictionary** (the default for `std::multimap`) - a sequence of single-key objects; it preserves the order of elements and allows duplicate keys.
- **Pairs** - a sequence of `{ key, value }` objects with fixed (customizable) field names; it is the only representation that also works in flat formats such as CSV.

A wrapper simply overrides the default representation. For example, a `std::map` can be saved as a dictionary:
```cpp
std::map<std::string, int> testMap = { { "One", 1 }, { "Two", 2 } };
auto yamlResult = BitSerializer::SaveObject<YamlArchive>(BitSerializer::MapAsDictionary(testMap));
```
Returns result
```yaml
- One: 1
- Two: 2
```
A `std::multimap` is saved as a dictionary by default, which keeps duplicate keys:
```cpp
std::multimap<std::string, std::string> tags = { { "color", "red" }, { "color", "blue" } };
auto yamlResult = BitSerializer::SaveObject<YamlArchive>(tags);
```
Returns result
```yaml
- color: red
- color: blue
```
And when a sequence of `{ key, value }` objects fits better - or the target is a flat format such as CSV - use `MapAsPairs`. Its field names are customizable (the defaults are `key` and `value`):
```cpp
BitSerializer::SaveObject<CsvArchive>(BitSerializer::MapAsPairs(tags), outputCsv);
// key,value
// color,red
// color,blue
```

##### Load modes

By default, loading **replaces** the existing content of the container. Sometimes it is more useful to merge the loaded entries into what is already there - this is controlled by `MapLoadMode`:
- `Replace` - clears the container, then loads every entry (default).
- `UpdateExisting` - applies an entry only if its key already exists; new keys are ignored.
- `InsertOrUpdate` - applies every entry, updating existing keys and inserting new ones.

Set the mode for a whole serialization call through `SerializationOptions::mapOptions`, or per value through any wrapper:
```cpp
std::map<std::string, int> testMap = { { "One", 1 } };
const std::string inputJson = R"({"One":10,"Two":2})";

BitSerializer::SerializationOptions options;
options.mapOptions.loadMode = BitSerializer::MapLoadMode::InsertOrUpdate;
BitSerializer::LoadObject<JsonArchive>(testMap, inputJson, options); // testMap becomes { "One": 10, "Two": 2 }

BitSerializer::LoadObject<JsonArchive>(
    BitSerializer::MapAsObject(testMap, BitSerializer::MapLoadMode::UpdateExisting), inputJson);
```
For a unique-key map an existing value is updated in place; for a multimap an entry is appended to the existing key, so duplicate keys are preserved.

##### CSV compatibility

CSV is flat and cannot represent an object with dynamic keys, so the object and dictionary representations are unavailable for a standalone map - use `MapAsPairs`, which stores each entry as a `key`/`value` row.

[See full sample](samples/serialize_map/serialize_map.cpp)

#### Serialization of date and time
The ISO 8601 standard was chosen as the representation for the date, time and duration for text type of archives (JSON, XML, YAML, CSV). The MsgPack archive has its own compact time format. For enable serialization of the `std::chrono` and `time_t`,  just include these headers:
```cpp
#include "bitserializer/types/std/chrono.h"
#include "bitserializer/types/std/ctime.h"
```

The following table contains all supported types with examples of string representations:

| Type | Format | Examples | References |
| ------ | ------ | ------ | ------ |
| `std::time_t` | YYYY-MM-DDThh:mm:ssZ | 1677-09-21T00:12:44Z<br>2262-04-11T23:47:16Z | [ISO 8601/UTC](https://en.wikipedia.org/wiki/ISO_8601) |
| `chrono::time_point` | [±]YYYY-MM-DDThh:mm:ss[.SSS]Z | 1872-01-01T04:55:32.021Z<br>2262-04-11T23:47:16Z<br>9999-12-31T23:59:59.999Z<br>+12376-01-20T00:00:00Z<br>-1241-06-23T00:00:00Z | [ISO 8601/UTC](https://en.wikipedia.org/wiki/ISO_8601)  |
| `chrono::duration` | [±]PnWnDTnHnMnS | P125DT55M41S<br>PT10H20.346S<br>P10DT25M<br>P35W5D | [ISO 8601/Duration](https://en.wikipedia.org/wiki/ISO_8601#Durations)  |
| `chrono::year_month_day` (C++20) | [±]YYYY-MM-DD | 2024-02-29<br>+10000-01-01<br>-0001-12-31 | [ISO 8601/Date](https://en.wikipedia.org/wiki/ISO_8601#Calendar_dates) |
| `chrono::hh_mm_ss` (C++20) | [-]hh:mm:ss[.fff] | 12:34:56.789<br>-12:34:56.789<br>36:00:00 | [ISO 8601/Time](https://en.wikipedia.org/wiki/ISO_8601#Times) |

Time point notes:
- Only UTC representation is supported, fractions of a second are optional ([±]YYYY-MM-DDThh:mm:ss[.SSS]Z).
- ISO-8601 doesn't specify precision for fractions of second, BitSerializer supports up to 9 digits, which is enough for values with nanosecond precision.
- Both decimal separators (dot and comma) are supported for fractions of a second.
- According to standard, to represent years before 0000 or after 9999 uses additional '-' or '+' sign.
- The date range depends on the `std::chrono::duration` type, for example implementation of `system_clock` on Linux has range **1678...2262 years**.
- Keep in mind that `std::chrono::system_clock` has time point with different duration on Windows and Linux, prefer to store time in custom `time_point` if you need predictable range (e.g. `time_point<system_clock, milliseconds>`).
- According to the C++20 standard, the EPOCH date for `system_clock` types is considered as *1970-01-01 00:00:00 UTC* excluding leap seconds.
- `std::chrono::hh_mm_ss` requires an integral duration representation and supports precision up to nanoseconds.
- For avoid mistakes, time points with **steady_clock**  type are not allowed due to floating EPOCH.
- Allowed rounding only fractions of seconds, in all other cases an exception is thrown (according to `OverflowNumberPolicy`).

Duration notes:
- Supported a sign character at the start of the string (ISO 8601-2 extension).
- Durations which contains years, month, or with base UTC (2003-02-15T00:00:00Z/P2M) are not allowed.
- The decimal fraction supported only for seconds part, maximum 9 digits.
- Both decimal separators (dot and comma) are supported for fractions of a second.
- Allowed rounding only fractions of seconds, in all other cases an exception is thrown (according to `OverflowNumberPolicy`).

Since `std::time_t` is equal to `int64_t`, need to use special wrapper `TimeRef`, otherwise time will be serialized as number.
```cpp
template <class TArchive>
void Serialize(TArchive& archive)
{
    archive << KeyValue("Time", TimeRef(timeValue));
}
```

#### Serialization of std::variant
A `std::variant` can hold a value of one of several types, so the serialized data must somehow record **which** alternative is active. There is no single canonical way to do this, and different ecosystems have converged on different conventions. BitSerializer supports the most popular of them and lets you pick the one that best fits your format and use case (only CSV is limited when nested objects are involved).

Because the active type information is stored as part of the value, a variant is serialized as an object - so this feature requires object support in the target archive. Include the header to enable serialization:
```cpp
#include "bitserializer/types/std/variant.h"
```

##### Available representations
| Representation | JSON example (active `User` alternative) | Registration | Objects only |
| --- | --- | --- | --- |
| Index-based | `{ "index": 2, "value": { "name": "Rob", "age": 30 } }` | ❌ No | ❌ No |
| Name-based | `{ "type": "User", "value": { "name": "Rob", "age": 30 } }` | ✅ Yes | ❌ No |
| Discriminated | `{ "type": "User", "name": "Rob", "age": 30 }` | ✅ Yes | ✅ Yes |

- **Index-based** is the default (wrapper: `VariantAsIndexed`). Requires no setup and works with any alternative type, but the index is unstable if the list of alternatives changes.
- **Name-based** (wrapper: `VariantAsNamed`) encodes the type by a stable registered name and supports any alternative type, but nests the value.
- **Discriminated** (wrapper: `VariantAsDiscriminated`) flattens the type name next to the alternative's fields (the OpenAPI `discriminator` style), which is what enables object hierarchies in flat formats such as CSV - but every alternative must be an object type.

All three representations support customizable field names.

The index-based and name-based representations nest the value under a separate key; the discriminated representation merges it with the discriminator. The rest of this section walks through each in detail.

##### Selecting the default representation
By default the active alternative is encoded by its **integer index** (see below). You can change the default for **every** `std::variant` value in a serialization call - including elements of containers and arbitrarily nested variants - via `SerializationOptions::variantOptions`:
```cpp
BitSerializer::SerializationOptions options;
options.variantOptions.mode = BitSerializer::VariantSerializationMode::Named; // Indexed, Named or Discriminated
options.variantOptions.typeKey = "kind";   // discriminator key (Named/Discriminated)
options.variantOptions.valueKey = "payload"; // value key (Indexed/Named)
options.variantOptions.indexKey = "idx";   // index key (Indexed)

std::string jsonResult;
BitSerializer::SaveObject<JsonArchive>(testValue, jsonResult, options);
```
The `Indexed` mode is the default and requires no setup. The `Named` mode requires every alternative to be registered with `BITSERIALIZER_REGISTER_TYPE`, and the alternatives are serialized as `{ type, value }` objects - so it inherits the same constraints as the `VariantAsNamed` wrapper. The `Discriminated` mode requires every alternative to be both registered and an object type - so it inherits the same constraints as the `VariantAsDiscriminated` wrapper. If a selected mode is not available for the given alternatives (e.g. `Discriminated` for a variant holding scalars), a `SerializationException` is thrown at runtime. An explicit `VariantAs*` wrapper always overrides the configured default for that value; because it picks the representation explicitly, an unsupported combination is reported at compile time (`static_assert`) instead of at runtime.

By default the active alternative is encoded by its **integer index**:
```cpp
using VariantType = std::variant<int, std::string, User, std::vector<int>>;
VariantType testValue(User("Alice", 30));
auto jsonResult = BitSerializer::SaveObject<JsonArchive>(testValue);
```
Returns result:
```json
{ "index": 2, "value": { "name": "Alice", "age": 30 } }
```

The index-based representation requires no additional setup, but the index is unstable if the list of alternatives changes. For a more stable and human-readable format, use the `VariantAsNamed` wrapper, which encodes the active type by its **registered name**:
```cpp
VariantType testValue(std::vector<int>{ 1, 2, 3 });
auto jsonResult = BitSerializer::SaveObject<JsonArchive>(VariantAsNamed(testValue));
```
Returns result:
```json
{ "type": "IntVector", "value": [1, 2, 3] }
```

`VariantAsNamed` requires every alternative to be registered with a unique type name via `BITSERIALIZER_REGISTER_TYPE`:
```cpp
BITSERIALIZER_REGISTER_TYPE(User, "User")
BITSERIALIZER_REGISTER_TYPE(std::vector<int>, "IntVector")
BITSERIALIZER_REGISTER_TYPE(int, "Int")
BITSERIALIZER_REGISTER_TYPE(std::string, "String")
```

Registration details:
- It must be placed at **global (file) namespace scope** - it cannot appear inside a function or another namespace.
- It is safe to use in both headers and `.cpp` files (no ODR issues, since all members are inline). Registering in a header is a good way to make the registration available to every translation unit that needs it.
- The registration must be **visible (via `#include`)** in every translation unit that uses `VariantAsNamed` for the type, and each type must be registered **exactly once** in the program.

The field names can be customized. `VariantAsNamed` takes the tag and content key names as optional constructor arguments:
```cpp
auto jsonResult = BitSerializer::SaveObject<JsonArchive>(VariantAsNamed(testValue, "kind", "payload"));
```
Returns result:
```json
{ "kind": "IntVector", "payload": [1, 2, 3] }
```

The **discriminated** representation, `VariantAsDiscriminated`, embeds the type name next to the active alternative's fields instead of wrapping it around a nested value (the OpenAPI `discriminator` style). This is what allows object hierarchies to be represented in flat formats such as CSV:
```cpp
using DiscriminatedVariantType = std::variant<User, Product>;
DiscriminatedVariantType testValue(User("Alice", 30));
auto jsonResult = BitSerializer::SaveObject<JsonArchive>(VariantAsDiscriminated(testValue));
```
Returns result:
```json
{ "type": "User", "name": "Alice", "age": 30 }
```

Every alternative must be an **object type** (has `Serialize()` method or a global `SerializeObject()`), since a scalar or array cannot be flattened; this is enforced at compile time. The discriminator field name is customizable as well:
```cpp
auto jsonResult = BitSerializer::SaveObject<JsonArchive>(VariantAsDiscriminated(testValue, "kind"));
```

`std::monostate` can be used as an alternative to model the variant's empty state. It is serialized as `null` in the indexed and name-based representations, and contributes no fields to the discriminated one (only the discriminator is written):
```cpp
using VariantType = std::variant<std::monostate, User, Product>;
VariantType testValue; // holds std::monostate
auto jsonResult = BitSerializer::SaveObject<JsonArchive>(testValue);
```
Returns result:
```json
{ "index": 0, "value": null }
```
For `VariantAsNamed` / `VariantAsDiscriminated`, register `std::monostate` like any other alternative:
```cpp
BITSERIALIZER_REGISTER_TYPE(std::monostate, "Monostate")
```

##### CSV compatibility
CSV is flat and cannot represent nested objects or arrays, so the representation determines what works:

| Representation | CSV support |
| --- | --- |
| Index-based | Only scalar alternatives (flattened into `index`, `value` columns). |
| Name-based | Only scalar alternatives. |
| Discriminated | Object alternatives (fields become columns); scalar/array alternatives cannot be flattened. |

Since `std::monostate` contributes no fields, a discriminated variant that mixes it with non-empty alternatives cannot be represented in CSV: the rows would have different numbers of columns.

Loading a `VariantAsNamed` / `VariantAsDiscriminated` value that contains an unknown type name respects the `MismatchedTypesPolicy` - with `ThrowError` it throws a `SerializationException`, otherwise the field is skipped.

[See full sample](samples/serialize_variant/serialize_variant.cpp)

### Serializing enum types
Enum types can be serialized as integers or as strings, as you prefer.
By default, enum types are serialized as strings. To serialize them as their underlying integer values, use the `EnumAsInteger` wrapper (the previous `EnumAsBin` name is deprecated):
```cpp
archive << KeyValue("EnumValue", EnumAsInteger(enumValue));
```
To be able to serialize `enum` types as string, you need to register a map with string equivalents in the your HEADER file.
```cpp
// file HttpMethods.h
#pragma once
#include "bitserializer\convert.h"

enum class HttpMethod {
    Delete = 1,
    Get = 2,
    Head = 3
};

BITSERIALIZER_REGISTER_ENUM(HttpMethod, {
    { HttpMethod::Delete,   "delete" },
    { HttpMethod::Get,      "get" },
    { HttpMethod::Head,     "head" }
})

// Optionally, you can declare stream operators (`<<` and `>>`) for the registered enum type
BITSERIALIZER_DECLARE_ENUM_STREAM_OPS(HttpMethod)
```
> [!NOTE]
> In the previous version 0.80, used the REGISTER_ENUM and DECLARE_ENUM_STREAM_OPS macros.

### Unicode support
BitSerializer provides comprehensive Unicode support by enabling serialization of any `std::basic_string` type (e.g., `std::u8string`, `std::u16string`, `std::u32string`) while automatically handling transcoding to the target output format. You can also use any string type as keys, but keep in mind that transcoding incurs additional processing overhead. For optimal performance, prefer UTF-8 strings, as they are natively supported by all archives and minimize transcoding costs. 

The example below demonstrates how BitSerializer seamlessly handles different string types and encodings: 
```cpp
class TestUnicodeClass
{
public:
    template <class TArchive>
    void Serialize(TArchive& archive)
    {
        // Serialize a UTF-8 string with key in UTF-16
        archive << KeyValue(u"Utf16Key", mUtf8StringValue);

        // Serialize a UTF-16 string with key in UTF-32
        archive << KeyValue(U"Utf32Key", mUtf16StringValue);

        // Serialize a UTF-32 string with key in UTF-8
        archive << KeyValue(u8"Utf8Key", mUtf32StringValue);
    };

private:
    std::string mUtf8StringValue;       // UTF-8 encoded string
    std::u16string mUtf16StringValue;   // UTF-16 encoded string
    std::u32string mUtf32StringValue;   // UTF-32 encoded string
};
```
This flexibility allows you to work with various Unicode encodings without worrying about manual transcoding.
However, for best results, use UTF-8 consistently unless your application specifically requires other encodings.

## Serializing custom types
How to adapt non-STD string and container types (for example, from a third-party framework) so they map to native format primitives.

### Serializing custom string types
Most frameworks/engines have their own implementation of the string type, and most likely you will want to add support for serializing these types.
BitSerializer allows you to do this efficiently by using `std::basic_string_view<>` as an intermediate type, which supports any character type.

To declare your own `std::string` alternative (e.g. `MyString`) as a string-like type, use the `BITSERIALIZER_DECLARE_STRING_TYPE` macro.
If the type's method names don't follow the `std::basic_string` convention (`data()`, `size()`, `assign()`), use the `_EXPLICIT` variant to point at them.
Both generate the necessary `StringViewOf()` / `AssignString()` functions (found via ADL) that provide a **zero-copy** view of the string data on save and assign it on load:
```cpp
// Some custom string type
class MyString
{
public:
    MyString() = default;
    MyString(const char* str) : mString(str) { }

    bool operator<(const MyString& rhs) const { return this->mString < rhs.mString; }

    const char* Data() const noexcept { return mString.data(); }
    size_t Size() const noexcept { return mString.size(); }

    void FromString(std::string_view str) { mString = str; }

private:
    std::string mString;
};

// Declares MyString as a string-like type (must be placed in the same namespace as the type)
BITSERIALIZER_DECLARE_STRING_TYPE_EXPLICIT(MyString, &MyString::Data, &MyString::Size, &MyString::FromString)
```

That's all you need for both serialization with and without **key** (objects and arrays). If your class exposes the standard `std::basic_string` style method names `data()`, `size()` and `assign(std::string_view)`, you can use the shorter form:
```cpp
BITSERIALIZER_DECLARE_STRING_TYPE(MyString)
```

The macro relies on the [convert sub-module](docs/bitserializer_convert.md) so that string types can also be used as keys, for example it allows serialization of `std::map<MyString, int>` where `MyString` is used as a key.

Registered string-like types are also supported by the string validators (`Email`, `PhoneNumber`, `Uuid`, `Regex` — include `bitserializer/validate/std/regex.h` — `MinLength`, `MaxLength`, `MinSize`, `MaxSize`) and refiners (`TrimWhitespace`, `ToLowerCase`, `ToUpperCase`), so you can validate and normalize them directly:
```cpp
archive << KeyValue("PhoneNumber", mPhoneNumber, Refine::TrimWhitespace(), Validate::PhoneNumber());
archive << KeyValue("Id", mId, Validate::Uuid());
```

> [!NOTE]
> `BITSERIALIZER_DECLARE_STRING_TYPE` is not available in the previous version 0.85.

```cpp
int main()
{
    // Save list of custom strings to JSON
    std::vector<MyString> srcStrList = { "Red", "Green", "Blue" };
    std::string jsonResult;
    SerializationOptions serializationOptions;
    serializationOptions.formatOptions.enableFormat = true;
    BitSerializer::SaveObject<JsonArchive>(srcStrList, jsonResult, serializationOptions);
    std::cout << "Saved JSON: " << jsonResult << std::endl;

    // Load JSON-object to std::map based on custom strings
    std::map<MyString, MyString> mapResult;
    const std::string srcJson = R"({ "Background": "Blue", "PenColor": "White", "PenSize": "3", "PenOpacity": "50" })";
    BitSerializer::LoadObject<JsonArchive>(mapResult, srcJson);
    std::cout << std::endl << "Loaded map: " << std::endl;
    for (const auto& val : mapResult)
    {
        std::cout << "\t" << Convert::To<std::string>(val.first) << ": " << Convert::To<std::string>(val.second) << std::endl;
    }

    return 0;
}
```
[See full sample](samples/serialize_custom_string/serialize_custom_string.cpp)

### Serializing a class that represents an array
In this chapter described how to serialize your own class that represent a list of values (similar to `std::vector`).
For this purpose, need to implement a global function `SerializeArray()` in the same namespace as the serializing class, or in `BitSerializer`.

Additionally, BitSerializer wants to know the number of elements in the list.
This is optional for a text archives like JSON, but mandatory for a binary archive like MsgPack since it stores the size prior the array elements.
The size of list can be obtained via one of the following ways:

 - Global function `size(const MyArray&)` in the same namespace as the serializing class (highest priority).
 - Standard class method `size()`.
 - By enumerating array elements using iterators (like as for `std::forward_list`).

So, in case if your class has a different signature for the size getter than `size()`, then you need to implement it as a global function.

Please take a look at the following example:
```cpp
// Some custom array type
template <typename T>
class MyArray
{
public:
    MyArray() = default;
    MyArray(std::initializer_list<T> initList)
        : mArray(initList)
    { }

    [[nodiscard]] size_t GetSize() const noexcept { return mArray.size(); }
    void Resize(size_t newSize) { mArray.resize(newSize); }

    [[nodiscard]] const T& At(size_t index) const { return mArray.at(index); }
    [[nodiscard]] T& At(size_t index) { return mArray.at(index); }

    T& PushBack(T&& value) { return mArray.emplace_back(std::forward<T>(value)); }

private:
    std::vector<T> mArray;
};

// Returns the size of the MyArray.
template <class T>
size_t size(const MyArray<T>& cont) noexcept { return cont.GetSize(); }

// Serializes MyArray.
template <class TArchive, class TValue>
void SerializeArray(TArchive& arrayScope, MyArray<TValue>& cont)
{
    if constexpr (TArchive::IsLoading())
    {
        // Resize container when approximate size is known
        if (const auto estimatedSize = arrayScope.GetEstimatedSize(); estimatedSize != 0 && cont.GetSize() < estimatedSize) {
            cont.Resize(estimatedSize);
        }

        // Load
        size_t loadedItems = 0;
        for (; !arrayScope.IsEnd(); ++loadedItems)
        {
            TValue& value = (loadedItems < cont.GetSize()) ? cont.At(loadedItems) : cont.PushBack({});
            Serialize(arrayScope, value);
        }
        // Resize container for case when loaded items less than there are or were estimated
        cont.Resize(loadedItems);
    }
    else
    {
        for (size_t i = 0; i < cont.GetSize(); ++i)
        {
            Serialize(arrayScope, cont.At(i));
        }
    }
}
```
[See full sample](samples/serialize_custom_array/serialize_custom_array.cpp)

Additional recommendations:
 - Don't clear arrays, prefer loading values into existing elements (for better performance).
 - Resize array before loading if estimated size is not zero (but please keep in mind that the actual size may vary).
 - For fixed size arrays, always check the size of the array and the elements actually loaded (throw an exception if they differ).
 - Use [std containers serialization implementation](include/bitserializer/types/std) as examples.

## Formats and I/O
Working with the different output formats, the transport (streams and files), and compile-time format rules.

### Serializing to multiple formats
One of the core advantages of BitSerializer is the ability to serialize objects into multiple formats through a unified interface. The following example demonstrates how to save the same object to JSON and XML with minimal code changes:
```cpp
class Point
{
public:
    Point(int x, int y)
        : x(x), y(y)
    { }

    template <class TArchive>
    void Serialize(TArchive& archive)
    {
        archive << KeyValue("x", x);
        archive << KeyValue("y", y);
    }

    int x, y;
};

int main()
{
    auto testObj = Point(100, 200);

    const auto jsonResult = BitSerializer::SaveObject<JsonArchive>(testObj);
    std::cout << "JSON: " << jsonResult << std::endl;

    const auto xmlResult = BitSerializer::SaveObject<XmlArchive>(testObj);
    std::cout << "XML: " << xmlResult << std::endl;
    return 0;
}
```
Output:
```
JSON: {"x":100,"y":200}
XML: <?xml version="1.0"?><root><x>100</x><y>200</y></root>
```
The serialization logic differs only in the template parameter (`JsonArchive` vs `XmlArchive`). However, there are two aspects worth addressing for production use.

#### Root node naming
As shown above, XML output contains an auto-generated root node named "root" when no explicit name is provided. This behavior ensures structural consistency across formats but can be customized:
```cpp
// Specify explicit root node name for XML
const auto xmlResult = BitSerializer::SaveObject<XmlArchive>(KeyValue("Point", testObj));
```
Output:
```xml
<?xml version="1.0"?><Point><x>100</x><y>200</y></Point>
```

#### Customizing XML structure
By default, all fields are serialized as XML elements. However, XML supports attributes, which can produce more compact and idiomatic output for scalar values. BitSerializer provides three approaches to handle this:

##### Option 1: Manual format detection (explicit control)
Use `if constexpr` to apply format-specific logic:
```cpp
template <class TArchive>
void Serialize(TArchive& archive)
{
    if constexpr (TArchive::archive_type == ArchiveType::Xml)
    {
        archive << AttributeValue("x", x);
        archive << AttributeValue("y", y);
    }
    else
    {
        archive << KeyValue("x", x);
        archive << KeyValue("y", y);
    }
}
```

##### Option 2: Smart wrapper (recommended for multi-format code)
Use `PropertyValue` for automatic adaptation based on archive type and value convertibility:
```cpp
template <class TArchive>
void Serialize(TArchive& archive)
{
    // Scalar types → XML attribute, JSON key
    archive << PropertyValue("x", x);
    archive << PropertyValue("y", y);
    
    // Complex types → XML element, JSON key (automatic fallback)
    archive << PropertyValue("profile", mProfile);
}
```

##### Option 3: Strict XML attributes (XML-only code)
Use `AttributeValue` when targeting XML exclusively:
```cpp
template <class TArchive>
void Serialize(TArchive& archive)
{
    archive << AttributeValue("x", x);
    archive << AttributeValue("y", y);
}
```

> [!NOTE]
> Note: `AttributeValue` causes a compile-time error when used with non-XML archives (JSON, YAML, CSV, MsgPack).

##### Comparison of helper classes
| Approach       | JSON                | XML                                 |
| -------------- | ------------------- | ----------------------------------- |
| KeyValue       | `{"x":100,"y":200}` | `<root><x>100</x><y>200</y></root>` |
| AttributeValue | ❌ Compile error    | `<root x="100" y="200"/>`           |
| PropertyValue  | `{"x":100,"y":200}` | `<root x="100" y="200"/>`           |

> [!NOTE]
> `PropertyValue` automatically falls back to `KeyValue` for complex types (objects, arrays) that cannot be represented as XML attributes. This behavior is determined at compile time using `BitSerializer::Convert::IsConvertible<TValue, std::string>()`.

[See full sample](samples/multiformat_customization/multiformat_customization.cpp)

### Input and output data types

`LoadObject`/`SaveObject` accept two families of data:

| Data | Encoding | BOM |
| ---- | -------- | --- |
| `std::string` / `std::string_view` (or another string type accepted by the archive) | Already decoded text in the archive's native encoding (UTF-8 for most text formats) | Not expected and not stripped; a BOM is treated as text |
| `std::istream` / `std::ostream` | Auto-detected on input, selected via `SerializationOptions` on output | Detected and skipped on input, configurable on output |
| File overloads (`LoadObjectFromFile` / `SaveObjectToFile`) | Same as streams | Same as streams |

String input is not a byte stream: the caller is responsible for decoding. If you read a file
into a string yourself, strip the BOM (for example with `Convert::Utf::DetectEncoding()`) or use
the stream/file overload. Binary formats (MsgPack) use binary buffers and have no BOM.

### Serialization to streams and files
All archives in the BitSerializer support streams as well as serialization to files.
Streams/files support multiple UTF encodings and BOM handling; see
[Input and output data types](#input-and-output-data-types) for the general contract.
BitSerializer can detect encoding of input stream by BOM ([Byte order mark](https://en.wikipedia.org/wiki/Byte_order_mark)) and via data analysis, but the latter is only supported by the built-in JSON, RapidJSON, PugiXml and CSV archives. The output encoding and BOM is configurable via `SerializationOptions`.
The following example shows how to save/load to `std::stream`:
```cpp
class Point
{
public:
    Point() = default;
    Point(int x, int y)
        : x(x), y(y)
    { }

    template <class TArchive>
    void Serialize(TArchive& archive)
    {
        archive << KeyValue("x", x);
        archive << KeyValue("y", y);
    }

    int x = 0, y = 0;
};

int main()
{
    auto testObj = Point(100, 200);

    SerializationOptions serializationOptions;
    serializationOptions.streamOptions.encoding = Convert::Utf::UtfType::Utf8;
    serializationOptions.streamOptions.writeBom = false;

    // Save to string stream
    std::stringstream outputStream;
    BitSerializer::SaveObject<JsonArchive>(testObj, outputStream, serializationOptions);
    std::cout << outputStream.str() << std::endl;

    // Load from string stream
    Point loadedObj;
    BitSerializer::LoadObject<JsonArchive>(loadedObj, outputStream);

    assert(loadedObj.x == testObj.x && loadedObj.y == testObj.y);
    return 0;
}
```
[See full sample](samples/serialize_to_stream/serialize_to_stream.cpp)

For save/load to files, BitSerializer provides the following functions (which are just wrappers of serialization methods to streams):
```cpp
template <typename TArchive, typename TValue, typename TPath>
BitSerializer::SaveObjectToFile<TArchive>(TValue&& object, const TPath& path, const SerializationOptions& serializationOptions = DefaultOptions, bool overwrite = false);

template <typename TArchive, typename TValue, typename TPath>
BitSerializer::LoadObjectFromFile<TArchive>(TValue&& object, const TPath& path, const SerializationOptions& serializationOptions = DefaultOptions);
```

> [!NOTE]
> Note that the stream implementation must support the `seekg()` operation to load fields non-linearly.

> [!NOTE]
> Built-in archives (JSON, CSV, MsgPack) deserialize streams incrementally in chunks with bounded memory usage, so they can handle files much larger than available RAM. Third-party archives (RapidJSON, PugiXml, RapidYAML) are DOM-based and keep the whole document in memory.

## Serialization options

`SerializationOptions` controls output formatting, stream encoding, error policies, validation, and format-specific behavior. Pass it to `SaveObject` / `LoadObject` (or their stream/file overloads) as the last argument. When omitted, `BitSerializer::DefaultOptions` is used. Options are shared across archives; format-specific settings are ignored when they are not applicable.

```cpp
BitSerializer::SerializationOptions options;
options.formatOptions.enableFormat = true;
options.formatOptions.paddingChar = ' ';
options.formatOptions.paddingCharNum = 2;
options.streamOptions.writeBom = false;
options.overflowNumberPolicy = BitSerializer::OverflowNumberPolicy::Skip;

const auto json = BitSerializer::SaveObject<JsonArchive>(object, options);
BitSerializer::LoadObject<JsonArchive>(object, json, options);
```

`DefaultOptions` is a mutable global object. Configure it once at startup, before serialization starts; don't modify it concurrently from multiple threads.

### Formatting options

| Option | Default | Description |
|---|---|---|
| `formatOptions.enableFormat` | `false` | Enables pretty-printing for text archives that support it (JSON/JSONC, XML). |
| `formatOptions.paddingChar` | `'\t'` | Indentation character; use `' '` or `'\t'`. |
| `formatOptions.paddingCharNum` | `1` | Number of indentation characters per level. |

### Stream and encoding options

| Option | Default | Description |
|---|---|---|
| `streamOptions.writeBom` | `true` | Write a BOM at the beginning of output streams and files. String output never includes a BOM. |
| `streamOptions.encoding` | `BitSerializer::Convert::Utf::UtfType::Utf8` | Output encoding for streams and files: UTF-8, UTF-16LE/BE, UTF-32LE/BE. Input encoding is detected automatically. |

### Error handling policies

| Option | Default | Description |
|---|---|---|
| `overflowNumberPolicy` | `ThrowError` | `ThrowError` throws when a number does not fit the target type; `Skip` skips the value. |
| `mismatchedTypesPolicy` | `ThrowError` | `ThrowError` throws when the archive value type is incompatible with the target type; `Skip` skips it. |
| `utfEncodingErrorPolicy` | `ThrowError` | `ThrowError` throws on invalid UTF sequences; `Skip` replaces them with `U+FFFD`. |
| `maxValidationErrors` | `0` | Maximum number of fields with validation errors before `ValidationException` is thrown; `0` means no limit. |

### String and CSV options

| Option | Default | Description |
|---|---|---|
| `trimStringFields` | `false` | Trims leading/trailing whitespace from every string-like value during deserialization, including nested strings. Keys and enum names are not trimmed; saving is not affected. |
| `valuesSeparator` | `','` | Value separator for CSV. Supported characters: `','`, `';'`, `'\t'`, `' '`, `'|'`. |

### Variant and map options

| Option | Default | Description |
|---|---|---|
| `variantOptions.mode` | `Indexed` | Default `std::variant` representation: `Indexed`, `Named`, or `Discriminated`. |
| `variantOptions.typeKey` | `"type"` | Discriminator key for `Named` and `Discriminated` modes. |
| `variantOptions.valueKey` | `"value"` | Value key for `Indexed` and `Named` modes. |
| `variantOptions.indexKey` | `"index"` | Index key for `Indexed` mode. |
| `mapOptions.loadMode` | `Replace` | Default map loading behavior: `Replace`, `UpdateExisting`, or `InsertOrUpdate`. |

`MapAsObject`, `MapAsDictionary`, `MapAsPairs`, `VariantAsIndexed`, `VariantAsNamed`, and `VariantAsDiscriminated` can override the corresponding global options for a specific value.

## Advanced loading
Advanced deserialization scenarios: passing through unprocessed data and handling evolving schemas (supporting multiple model versions).

### Payload passthrough of unprocessed data structures
In distributed systems, services often need to process messages while forwarding parts they don't interpret.
This occurs in API gateways, event routers, and integration points where your service cares about specific fields but must forward the rest of the structure.
BitSerializer efficiently handles these scenarios with its payload passthrough feature.

> [!NOTE]
> Payload passthrough is available for the JSON and MsgPack archives.

```cpp
using namespace BitSerializer;
using JsonArchive = BitSerializer::Json::JsonArchive;

// Incoming message structure (from external system)
struct ExternalEvent
{
    std::string EventId;
    JsonArchive::raw_type Payload;  // Opaque payload

    template <typename TArchive>
    void Serialize(TArchive& archive)
    {
        archive << KeyValue("event_id", EventId, Required());
        archive << KeyValue("payload", Payload, Required("Must contain valid JSON payload"));
    }
};

// Internal routing structure (for our system)
struct RoutingEnvelope
{
    std::string RouteId;
    JsonArchive::raw_type Payload;  // Pass-through payload

    template <typename TArchive>
    void Serialize(TArchive& archive)
    {
        archive << KeyValue("route_id", RouteId);
        archive << KeyValue("payload", Payload);
    }
};

// Deserialize external event (payload remains raw)
ExternalEvent externalEvent;
BitSerializer::LoadObject<JsonArchive>(externalEvent, incomingMsg);

// Forward payload to internal routing system WITHOUT PROCESSING
RoutingEnvelope envelope{ "route_789", std::move(externalEvent.Payload) };
std::string routedMessage;
BitSerializer::SaveObject<JsonArchive>(envelope, routedMessage);
```
[See full sample](samples/payload_passthrough/payload_passthrough.cpp)

This approach minimizes processing overhead for pass-through fields while maintaining container-level validation (e.g., ensuring required fields exist).
The passthrough payload is re-emitted verbatim: the built-in JSON and MsgPack archives preserve the captured bytes exactly, without re-parsing or re-formatting.
The payload is stored as plain text (or raw bytes for MsgPack). Loading scans it only to determine its extent (malformed syntax can still be reported), while saving emits it as-is without validation; modifying it through `RawPayload::Get()` is the caller's responsibility.

### Conditional loading and versioning
The functional style of serialization used in BitSerializer has one advantage over the declarative one - you can write branches depending on the data.
To check the current serialization mode, use two static methods - `IsLoading()` and `IsSaving()`. As they are «constexpr», you will not have any overhead.
```cpp
class Foo
{
public:
    template <class TArchive>
    void Serialize(TArchive& archive)
    {
        if constexpr (TArchive::IsLoading()) {
            // Code which executes in loading mode
        }
        else {
            // Code which executes in saving mode
        }
    }
}
```
This can be most useful when you need to support multiple versions of a model. By default, library does not add any system fields (like as a version of object), but it's not difficult to add version when you will need:
```cpp
// Old version of test object (no needs to keep old models, just as example)
struct TestUserV1
{
    std::string name;           // Deprecated, need to split to first and last name
    uint8_t age{};
    uint32_t lastOrderId{};     // Deprecated, need to remove

    template <class TArchive>
    void Serialize(TArchive& archive)
    {
        archive << KeyValue("name", name, Required());
        archive << KeyValue("age", age);
        archive << KeyValue("lastOrderId", lastOrderId);
    }
};

// Actual model
struct TestUser
{
    // Introduce version field
    static constexpr int16_t CurrentVersion = 1;

    std::string firstName;
    std::string lastName;
    uint8_t age{};
    std::string country;

    template <class TArchive>
    void Serialize(TArchive& archive)
    {
        // Load 'version' field if exists
        int16_t version = TArchive::IsSaving() ? CurrentVersion : 0;
        archive << KeyValue("version", version);

        if constexpr (TArchive::IsLoading())
        {
            if (version == 0)
            {
                // Import name from old format
                std::string name;
                archive << KeyValue("name", name, Required());
                const auto spacePos = name.find(' ');
                firstName = name.substr(0, spacePos);
                lastName = spacePos != std::string::npos ? name.substr(spacePos + 1) : "";
            }
            else
            {
                archive << KeyValue("firstName", firstName, Required());
                archive << KeyValue("lastName", lastName, Required());
            }
        }
        archive << KeyValue("age", age);
        archive << KeyValue("country", country);
    }
};

int main()
{
    // Save old version
    std::vector<TestUserV1> oldUsers {
        { "John Smith", 35, 1254 },
        { "Emily Roberts", 27, 4546 },
        { "James Murphy", 32, 10653 }
    };
    const auto archive = BitSerializer::SaveObject<MsgPackArchive>(oldUsers);

    // Loading with import to new version
    std::vector<TestUser> newUsers;
    BitSerializer::LoadObject<MsgPackArchive>(newUsers, archive);

    return 0;
}
```
[See full sample](samples/versioning/versioning.cpp)

### Serialization status

Low-level `Serialize()` overloads return `BitSerializer::SerializationResult`, which describes the outcome of loading or saving a value. The type is available with the core header:

| Status | Loading | Saving |
| --- | --- | --- |
| `Absent` | the key/element/column/attribute doesn't exist | the value was intentionally omitted (e.g. an empty `OmitIfNull` field in a non-CSV archive) |
| `Null` | the key/element exists with an explicit `null` value | not returned: writing `null` succeeds as `Value` |
| `Value` | a value was loaded | a value (including `null` or an empty CSV cell) was written |
| `Mismatch` | a present value has an incompatible type or cannot be represented by the target type; `MismatchedTypesPolicy::Skip` leaves the target unchanged and returns this status | not returned |
| `Overflow` | a present number is outside the target range or too long; `OverflowNumberPolicy::Skip` leaves the target unchanged and returns this status | not returned |

Archive scopes apply `MismatchedTypesPolicy` and `OverflowNumberPolicy` to `Mismatch` and `Overflow`: `ThrowError` throws a `SerializationException`, while `Skip` consumes the value and returns the original `Mismatch` or `Overflow` status. Validators and refiners receive that status, so they can distinguish a type mismatch from a number overflow; a value skipped by policy is not converted to a separate status.

`SerializationResult::Value` is the only successful state; use `if (result == SerializationResult::Value)` or `BitSerializer::IsLoaded(result)`. `BitSerializer::IsError(result)` is `true` for `Mismatch` and `Overflow`.

- `std::nullptr_t` is special: loading a present `null` into `std::nullptr_t` is `Value`; a missing key is still `Absent`. `std::monostate` delegates to `std::nullptr_t`.
- Raw payloads (`RawPayload`) return `Value` for any present token, including `null`; missing keys return `Absent`.
- Some formats cannot distinguish all states: CSV is positional and cannot represent a real `null`, while XML represents an empty element as `null`. See [Serialization result](docs/development/architecture.md#serialization-result) for format-specific details and the archive implementation contract.

> [!IMPORTANT]
> In version 0.91 and earlier, the low-level `Serialize()` functions returned `bool`. Custom free `Serialize()` overloads (including custom nullable types) must return `BitSerializer::SerializationResult` now, and callers should check for `SerializationResult::Value` or use `IsLoaded()`:
> ```cpp
> // before
> template <class TArchive, typename TKey>
> bool Serialize(TArchive& archive, TKey&& key, MyType& value) { ... }
>
> // after
> template <class TArchive, typename TKey>
> BitSerializer::SerializationResult Serialize(TArchive& archive, TKey&& key, MyType& value) { ... }
>
> if (Serialize(...))    // -> if (result == BitSerializer::SerializationResult::Value)
> if (!Serialize(...))   // -> if (!BitSerializer::IsLoaded(result))
> ```

The `void Serialize(TArchive& archive)` method, `SerializeObject()`, `SerializeArray()` and `LoadObject()`/`SaveObject()` are unchanged. Validators and refiners receive the deserialization status (`SerializationResult`) as their second argument; see [Validation of deserialized values](#validation-of-deserialized-values).

## Error handling and validation
Keeping loaded data correct: exception handling, field validation, and post-load refinement.

### Error handling
First, let's list what are considered as errors and will throw exception:

 - Syntax errors in the input source (e.g. JSON)
 - When one or more user's validation rules were not passed
 - When a type from the archive (source format, like JSON) does not match to the target value (can be configured via `MismatchedTypesPolicy`)
 - When an enum type is not registered or its value is invalid
 - When size of target type is not enough for loading value (can be configured via `OverflowNumberPolicy`)
 - When target array with fixed size does not match the number of loading items
 - Invalid configuration in the `SerializationOptions`
 - Input/output file can't be opened for read/write
 - UTF encoding/decoding errors (can be configured via `UtfEncodingErrorPolicy`)
 - Unsupported UTF encoding

By default, any missed field in the input format (e.g. JSON) is not treated as an error, you can specify a default value using the `Fallback()` refiner (it applies to missing or skipped fields, not to an explicit `null`) or add the `Required()` validator if the field is mandatory.
> [!NOTE]
> In the previous version 0.80, loading a `null` (e.g. "myValue": null) value into an object or array (e.g. `std::optional<CMyClass>`) would throw an exception with error code `MismatchedTypes` (all archives except MsgPack and CSV).

You can handle `std::exception` just for log errors, but if you need to provide more detailed information to the user, you may need to handle the following exceptions:

 - `SerializationException` - base BitSerializer exception, contains `SerializationErrorCode`
 - `ParsingException` - contains information about line number or offset (depending on format type)
 - `ValidationException` - contains map of fields with validation errors

```cpp
try
{
    int testInt;
    BitSerializer::LoadObject<JsonArchive>(testInt, L"10 ?");
}
catch (const BitSerializer::ParsingException& ex)
{
    // Parsing error: Malformed token
    std::string message = ex.what();
    size_t line = ex.line;
    size_t offset = ex.offset;
}
catch (const BitSerializer::ValidationException& ex)
{
    // Handle validation errors
    const auto& validationErrors = ex.GetValidationErrors();
}
catch (const std::exception& ex)
{
    // Handle any other errors
    std::string message = ex.what();
}
```

### Validation of deserialized values
BitSerializer provides a comprehensive and extensible validation system that enables you to enforce data integrity constraints during deserialization. The library supports both built-in validators and custom validation logic, with all validation errors collected and reported in a single `ValidationException`.

#### Basic usage
Validators are applied directly within the serialization interface using a fluent syntax:
```cpp
archive << KeyValue("testFloat", testFloat, Required(), Validate::Range(-1.0f, 1.0f));
// Or with PropertyValue for multi-format attribute support:
archive << PropertyValue("testFloat", testFloat, Required(), Validate::Range(-1.0f, 1.0f));
```
All validation errors encountered during deserialization are aggregated and thrown as a `ValidationException` upon completion, enabling comprehensive error reporting rather than failing on the first constraint violation.

#### Error handling during validation
By default, there is no limit on the number of validation errors collected. This behavior can be configured via the `maxValidationErrors` parameter in `SerializationOptions`.
```cpp
try {
    BitSerializer::LoadObject<JsonArchive>(user, json);
}
catch (BitSerializer::ValidationException& ex) {
    const auto& validationErrors = ex.GetValidationErrors();
    // Process errors...
}
```

The validation error map contains paths as keys, mapping each path to a list of error messages for that field. The path format depends on the archive:

| Archive | Path format | Example | Notes |
|---|---|---|---|
| JSON, JSONC, RapidJSON | JSON Pointer (RFC 6901) | `/a~1b/0/c~0d` | RapidJSON is deprecated |
| MsgPack, YAML | JSON Pointer-style tokens, 0-based array indices | `/a~1b/0/c~0d` | MsgPack converts non-string map keys to text, so keys with the same textual form share a path |
| CSV | `/<rowIndex>/<columnKey>` | `/0/a~1b~0c` | 0-based data rows; the header row is not counted when headers are enabled |
| XML | Format-specific `pugixml` node path plus escaped leaf key | `/root/items/item/name` | Not a JSON Pointer; pugixml uses names only: attributes, elements and repeated same-name siblings are not distinguished |

#### Custom error messages
All validators support customizable error messages, which is particularly useful for localization scenarios:
```cpp
archive << KeyValue("Age", mAge, 
    Required("Age is required"), 
    Validate::Range(0, 150, "Age must be between 0 and 150 (inclusive)"));
```
Error messages can contain either descriptive text or localization string identifiers.

> [!WARNING]
> Custom error messages are stored by pointer and are not copied. The string must remain valid until the serialization call completes. Passing `someTemporaryString.c_str()` produces a dangling pointer.

#### Built-in validators
All validators are declared in the `BitSerializer::Validate` namespace (except `Required`, which is also available in the `BitSerializer` namespace).

> [!IMPORTANT]
> In version 0.92 `Required()` ensures that the field is present and was not skipped. For nullable-capable targets (`std::optional`, smart pointers, custom nullable types), an explicit `null` passes `Required()`; in version 0.91 it was reported as an error. For targets that cannot store `null` (for example, `int` or `std::string`), `Required()` rejects it. To require both presence and a non-null value, combine `Required()` with `Validate::NotNull()`:
> ```cpp
> archive << KeyValue("id", id, Required(), Validate::NotNull());
> ```

| Signature           | Description   |
| ------------------- | --------------------- |
| `Required(errorMessage = "Value is required")` | Ensures the field is present; an explicit `null` is accepted for nullable-capable targets |
| `NotNull(errorMessage = "Value must not be null")` | Ensures the field value is not an explicit `null`; absent fields pass |
| `GreaterThan(threshold, errorMessage = nullptr)` | Validates value > threshold |
| `GreaterThanOrEqual(threshold, errorMessage = nullptr)` | Validates value >= threshold |
| `LessThan(threshold, errorMessage = nullptr)` | Validates value < threshold |
| `LessThanOrEqual(threshold, errorMessage = nullptr)` | Validates value <= threshold |
| `Range(min, max, errorMessage = nullptr)`  | Validates min <= value <= max |
| `MultipleOf(divisor, errorMessage = nullptr)` | Validates that value is a multiple of divisor (supports integer and floating-point types with epsilon-based comparison) |
| `MinSize(minSize, errorMessage = nullptr)` | Ensures containers or strings meet minimum size requirements |
| `MaxSize(maxSize, errorMessage = nullptr)` | Ensures containers or strings do not exceed maximum size |
| `MinLength(minLength, errorMessage = nullptr)` | Ensures strings contain at least the specified number of Unicode code points |
| `MaxLength(maxLength, errorMessage = nullptr)` | Ensures strings contain at most the specified number of Unicode code points |
| `Regex(pattern, errorMessage = "Value does not match pattern")` | Validates that a string matches an ECMAScript regular expression (`std::regex`); the pattern is searched anywhere in the string |
| `Unique(errorMessage = "Items must be unique")` | Ensures all elements of a container are unique (compared with `operator==`) |
| `Email(errorMessage = nullptr)`            | Validates email format per RFC standards (excluding quoted parts, comments, SMTPUTF8, and IP domains) |
| `PhoneNumber(minDigits = 7, maxDigits = 15, plusRequired = true, errorMessage = nullptr)` | Validates international phone number format with configurable digit constraints |
| `Uuid(errorMessage = nullptr)` | Validates UUID format according to RFC 4122/RFC 9562 |

> [!NOTE]
> `MinLength` and `MaxLength` count Unicode code points for string-like types: UTF-8 sequences, UTF-16 surrogate pairs and UTF-32 code units are decoded according to the character type. An unpaired UTF-16 surrogate code unit counts as one code point. For invalid UTF-8 the count uses a heuristic: each non-continuation byte counts as one code point and a stray continuation byte counts as zero. `MinSize` and `MaxSize` keep their character-unit and container-element semantics (for example, for `minItems`/`maxItems`).

> [!NOTE]
> `Regex` uses `std::regex` with the ECMAScript grammar and searches for a match anywhere in the string; use `^` and `$` for full-string matching. Patterns are UTF-8 strings; wide, UTF-16 and UTF-32 values are transcoded to UTF-8 before matching, so Unicode-specific ECMA-262 semantics beyond the `std::regex` implementation are not guaranteed. Invalid UTF-16 sequences are handled by the transcoding skip policy: invalid surrogate code units are usually replaced with U+FFFD, and an unterminated surrogate pair can be dropped. UTF-32 input is encoded without validating its code units. The pattern is compiled when the validator is constructed; reuse the validator in hot loops. An invalid pattern throws `std::regex_error` when the validator is constructed. `Validate::Regex` is declared in `bitserializer/validate/std/regex.h`, which is not included by `bit_serializer.h`; include it explicitly when using this validator.

> [!NOTE]
> `Unique` compares elements with `operator==` and uses an O(n^2) check intended for typically small arrays and containers.

> [!NOTE]
> Comparison validators (`GreaterThan`, `LessThan`, etc.) support any type that implements the corresponding comparison operators, including `std::chrono` time points and durations. Mixed-type arithmetic operands are compared without truncation or signed/unsigned wraparound; non-arithmetic types use their normal comparison operators.

> [!NOTE]
> `MultipleOf` evaluates mixed integral and floating-point values in their common arithmetic type, and mixed-signedness integral values are checked without signed/unsigned conversion, so a floating-point value is not truncated to an integer divisor.

> [!NOTE]
> Built-in validators also accept nullable values (`std::optional<T>`, `std::unique_ptr<T>`, `std::shared_ptr<T>`). The value is validated only when it is loaded (`SerializationResult::Value`). `Absent`, `Null`, `Mismatch` and `Overflow` pass all validators except `Required()` and `NotNull()`: `Required()` rejects `Absent`, `Mismatch` and `Overflow`, and rejects `Null` for non-nullable targets; `NotNull()` rejects only `Null`.

#### Custom validation
For domain-specific validation logic, you can provide custom lambda validators:
```cpp
archive << KeyValue("NickName", mNickName, [](const std::string& value, SerializationResult result) -> std::optional<std::string> {
    if (result != SerializationResult::Value || value.find_first_of(' ') == std::string::npos) {
        return std::nullopt;
    }
    return "Nickname must not contain spaces";
});
```
Custom validators receive the deserialized value and a `SerializationResult` describing the load outcome, returning an error message when validation fails.

#### Migrating validators and refiners
> [!IMPORTANT]
> In version 0.92 validators and refiners receive `SerializationResult` instead of `bool isLoaded`:
> ```cpp
> // before
> std::optional<std::string> operator()(const MyType& value, bool isLoaded) const
> {
>     if (!isLoaded) return std::nullopt;
>     // ...
> }
>
> // after
> std::optional<std::string> operator()(const MyType& value, SerializationResult result) const
> {
>     if (result != SerializationResult::Value) return std::nullopt;
>     // ...
> }
> ```
> The same change applies to refiners: replace the `bool isLoaded` parameter with `SerializationResult result` and process the value only when `result == SerializationResult::Value`.
>
> Validators can distinguish `Absent`, `Null`, `Mismatch`, `Overflow` and `Value`. Built-in validators other than `Required`/`NotNull` and string refiners process only `Value`. `Required()` accepts `Null` for nullable-capable targets and rejects `Absent`/`Mismatch`/`Overflow`; `NotNull()` rejects `Null`. `Fallback()` applies to `Absent` and to `Mismatch`/`Overflow` returned when the corresponding policy is `Skip`, and preserves an explicit `Null`. In 0.91 validators were not nullable-aware: the generic `Required` rejected explicit `null` and `Fallback` overwrote it; these nullable-aware validation semantics are new in 0.92.

#### Complete example
```cpp
using namespace BitSerializer;
using JsonArchive = BitSerializer::Json::JsonArchive;

class UserModel
{
public:
    template <class TArchive>
    void Serialize(TArchive& archive)
    {
        archive << KeyValue("Id", mId, Required());
        archive << KeyValue("Age", mAge, Required("Age is required"), Validate::Range(0, 150, "Age must be between 0 and 150 (inclusive)"));
        archive << KeyValue("FirstName", mFirstName, Required(), Validate::MaxSize(16));
        archive << KeyValue("LastName", mLastName, Required(), Validate::MaxSize(16));
        archive << KeyValue("Email", mEmail, Required(), Validate::Email());
        // Custom validation with lambda
        archive << KeyValue("NickName", mNickName, [](const std::string& value, SerializationResult result) -> std::optional<std::string>
        {
            // Loaded string should contain text without spaces
            if (result != SerializationResult::Value || value.find_first_of(' ') == std::string::npos) {
                return std::nullopt;
            }
            return "Nickname must not contain spaces";
        });
    }

private:
    uint64_t mId = 0;
    uint16_t mAge = 0;
    std::string mFirstName;
    std::string mLastName;
    std::string mEmail;
    std::string mNickName;
};

int main()
{
    UserModel user;
    const char* json = R"({ "Id": 12420, "Age": 500, "FirstName": "John Smith-Cotatonovich", "NickName": "Smith 2000", "Email": "smith 2000@mail.com" })";
    try
    {
        BitSerializer::LoadObject<JsonArchive>(user, json);
    }
    catch (BitSerializer::ValidationException& ex)
    {
        const auto& validationErrors = ex.GetValidationErrors();
        std::cout << "Validation errors: " << std::endl;
        for (const auto& keyErrors : validationErrors)
        {
            std::cout << "Path: " << keyErrors.first << std::endl;
            for (const auto& err : keyErrors.second)
            {
                std::cout << "\t" << err << std::endl;
            }
        }
    }
    catch (std::exception& ex)
    {
        std::cout << ex.what();
    }

    return EXIT_SUCCESS;
}
```
[See full sample](samples/validation/validation.cpp)

Execution output:
```text
Validation errors:
Path: /Age
        Age must be between 0 and 150 (inclusive)
Path: /Email
        Invalid email format
Path: /FirstName
        Size must not exceed 16
Path: /LastName
        Value is required
Path: /NickName
        Nickname must not contain spaces
```
The validation system provides flexible constraint checking with efficient error aggregation, suitable for applications requiring robust data integrity without significant performance overhead.

### Post-load data refinement
> [!NOTE]
> New feature, available since v0.85.

In addition to validators, BitSerializer also has the ability to transform deserialized values using specialized processors called "Refiners".
This feature is designed to ensure data quality and consistency by cleaning, normalizing, and providing default values for missing data.
Refiners are applied to fields alongside validators using the familiar `KeyValue` syntax:
```cpp
archive << KeyValue("Username", mUsername,
    Required(),
    Refine::TrimWhitespace(),
    Refine::ToLowerCase(),
    Validate::MaxSize(32));
```

The order of validators and refiners is crucial - they are processed from left to right.
Refiners should typically be placed before validators that depend on the refined data:
```cpp
// ✅ Correct: Trim first, then validate
archive << KeyValue("Email", mEmail,
    Required(),
    Refine::TrimWhitespace(),
    Validate::Email());

// ❌ Incorrect: Validate before trimming
archive << KeyValue("ApiEndpoint", mApiEndpoint,
    Required(),
    Validate::Email(),
    Refine::TrimWhitespace());  // Validation may fail due to trailing whitespace
```

Available refiners:

| Refiner                  | Description   |
| ------------------------ | ------------------------ |
| `Fallback(defaultValue)` | Provides a default value when the field is absent or skipped by `MismatchedTypesPolicy::Skip`/`OverflowNumberPolicy::Skip`; an explicit `null` is preserved |
| `TrimWhitespace()`       | Removes leading and trailing whitespace from strings |
| `ToLowerCase()`          | Converts ASCII letters to lowercase |
| `ToUpperCase()`          | Converts ASCII letters to uppercase |

All refiners are declared in the `BitSerializer::Refine` namespace, except `Fallback` which also has alias in the `BitSerializer`.
It's quite easy to write your own refiner or use a lambda function (similar to validators).
String refiners also accept nullable values (`std::optional<std::string>`, `std::unique_ptr<std::string>`, `std::shared_ptr<std::string>`); the value is modified only when it was loaded (`SerializationResult::Value`).

### Compile-time format validation
BitSerializer performs format-specific validation during compilation, catching serialization errors before runtime by verifying your code against the actual constraints of the target output format. This will help you get immediate feedback, ensuring that your serialized data always conforms to the target format specification.
```cpp
int testNumber = 12345;
std::string outputData;

// ✅ Correct: Json supports serialization number as root element
BitSerializer::SaveObject<JsonArchive>(testNumber, outputData);

// ❌ Invalid: CSV only supports array of objects, attempting to serialize a number will not compile:
//   static_assert failed:
//      'BitSerializer. The archive doesn't support serialize fundamental type without key on this level.'
BitSerializer::SaveObject<CsvArchive>(testNumber, outputData);
```

## Additional information
Further resources and acknowledgements.

### What else to read
Each of the supported archives has its own page with details (features, samples, etc.):
- [JSON archive "bitserializer-json"](docs/bitserializer_json.md) (built-in)
- [JSON archive "bitserializer-rapidjson" (deprecated)](docs/bitserializer_rapidjson.md)
- [XML archive "bitserializer-pugixml"](docs/bitserializer_pugixml.md)
- [YAML archive "bitserializer-rapidyaml"](docs/bitserializer_rapidyaml.md)
- [CSV archive "bitserializer-csv"](docs/bitserializer_csv.md)
- [MsgPack archive "bitserializer-msgpack"](docs/bitserializer_msgpack.md)

Additionally, you may want to use the [string conversion submodule](docs/bitserializer_convert.md).

For the full change log, see [History.md](History.md); for contribution guidelines, see [CONTRIBUTING.md](CONTRIBUTING.md); for the developer documentation (architecture, testing, code style, benchmarks, workflow), see [docs/development/](docs/development/README.md).

### Thanks
- [@Cyberex](https://github.com/Cyberex) for testing on different native Linux distributions and BSD variants, and on real ARM hardware.
- [@hoshinohikari](https://github.com/hoshinohikari) for the payload passthrough and the `std::variant` serialization initiatives.
- Artsiom Marozau for developing an archive with support YAML.
- Andrey Mazhyrau for help with cmake scripts, fix GCC and Linux related issues.
- Alexander Stepaniuk for support and participation in technical discussions.
- Evgeniy Gorbachov for help with implementation STD types serialization.
- Mateusz Pusz for code review and useful advices.

----
MIT, Copyright (C) 2018-2026 by Pavel Kisliak, made in Belarus 🇧🇾
