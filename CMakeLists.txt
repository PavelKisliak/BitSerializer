#################################################################################
# Copyright (C) 2020-2025 by Pavel Kisliak
# This file is part of BitSerializer library, licensed under the MIT license.
#################################################################################
cmake_minimum_required(VERSION 3.10)

# Set VCPKG toolchain if it does not provided (must be set before the project())
if(DEFINED ENV{VCPKG_ROOT} AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
endif()
set(VCPKG_FEATURE_FLAGS "versions")

project(bitserializer
    VERSION 0.91.0
    DESCRIPTION "C++ 17 library for serialization to multiple output formats (JSON, XML, YAML, CSV, MsgPack)"
    LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

#################################################################################
# Options
#################################################################################
option(BUILD_SHARED_LIBS "Build shared libraries" OFF)
message(STATUS "[Option] BUILD_SHARED_LIBS: ${BUILD_SHARED_LIBS}")

option(BUILD_RAPIDJSON_ARCHIVE "Build deprecated RapidJSON archive (use BUILD_JSON_ARCHIVE instead)" OFF)
message(STATUS "[Option] BUILD_RAPIDJSON_ARCHIVE: ${BUILD_RAPIDJSON_ARCHIVE}")
if(BUILD_RAPIDJSON_ARCHIVE)
    message(STATUS "[deprecated] BUILD_RAPIDJSON_ARCHIVE is deprecated; use BUILD_JSON_ARCHIVE and bitserializer/json_archive.h instead")
endif()

option(BUILD_PUGIXML_ARCHIVE "Build PugiXml archive" OFF)
message(STATUS "[Option] BUILD_PUGIXML_ARCHIVE: ${BUILD_PUGIXML_ARCHIVE}")

option(BUILD_RAPIDYAML_ARCHIVE "Build RapidYAML archive" OFF)
message(STATUS "[Option] BUILD_RAPIDYAML_ARCHIVE: ${BUILD_RAPIDYAML_ARCHIVE}")

option(BUILD_CSV_ARCHIVE "Build CSV archive" OFF)
message(STATUS "[Option] BUILD_CSV_ARCHIVE: ${BUILD_CSV_ARCHIVE}")

option(BUILD_MSGPACK_ARCHIVE "Build MsgPack archive" OFF)
message(STATUS "[Option] BUILD_MSGPACK_ARCHIVE: ${BUILD_MSGPACK_ARCHIVE}")

option(BUILD_JSON_ARCHIVE "Build JSON archive" OFF)
message(STATUS "[Option] BUILD_JSON_ARCHIVE: ${BUILD_JSON_ARCHIVE}")

option(BUILD_TESTS "Build tests" OFF)
message(STATUS "[Option] BUILD_TESTS: ${BUILD_TESTS}")

option(BUILD_BENCHMARKS "Build benchmarks" OFF)
message(STATUS "[Option] BUILD_BENCHMARKS: ${BUILD_BENCHMARKS}")

option(BUILD_MICROBENCHMARKS "Build intra-binary A/B microbenchmarks" OFF)
message(STATUS "[Option] BUILD_MICROBENCHMARKS: ${BUILD_MICROBENCHMARKS}")

option(BUILD_SAMPLES "Build samples" OFF)
message(STATUS "[Option] BUILD_SAMPLES: ${BUILD_SAMPLES}")

option(STATIC_ANALYSIS_CLANG_TIDY "Static analysis (Clang-tidy)" OFF)
message(STATUS "[Option] STATIC_ANALYSIS_CLANG_TIDY: ${STATIC_ANALYSIS_CLANG_TIDY}")

option(ENABLE_COVERAGE "Enable code coverage instrumentation (GCC/Clang only)" OFF)
message(STATUS "[Option] ENABLE_COVERAGE: ${ENABLE_COVERAGE}")

# Optional dependency: use fast_float when the FastFloat CMake package is available.
# Users can opt out with -DCMAKE_DISABLE_FIND_PACKAGE_FastFloat=ON.
find_package(FastFloat CONFIG QUIET)
if(FastFloat_FOUND AND TARGET FastFloat::fast_float)
    set(BITSERIALIZER_HAS_FAST_FLOAT 1)
    message(STATUS "[Dependency] FastFloat: found (fast_float parsing enabled)")
else()
    set(BITSERIALIZER_HAS_FAST_FLOAT 0)
    message(STATUS "[Dependency] FastFloat: not found (using std::from_chars); install the fast-float package or provide the FastFloat CMake package")
endif()

option(BITSERIALIZER_BUNDLE_FAST_FLOAT "Install the fast_float headers into the package" OFF)
message(STATUS "[Option] BITSERIALIZER_BUNDLE_FAST_FLOAT: ${BITSERIALIZER_BUNDLE_FAST_FLOAT}")
if(BITSERIALIZER_BUNDLE_FAST_FLOAT)
    if(NOT BITSERIALIZER_HAS_FAST_FLOAT)
        message(FATAL_ERROR "BITSERIALIZER_BUNDLE_FAST_FLOAT requires FastFloat")
    endif()
    set(BITSERIALIZER_USE_BUNDLED_FAST_FLOAT 1)
else()
    set(BITSERIALIZER_USE_BUNDLED_FAST_FLOAT 0)
endif()

#################################################################################
# Global compiler configuration
#################################################################################
if (NOT DEFINED CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 17)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (${CMAKE_CXX_COMPILER_ID} STREQUAL "Clang" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS "8.0")
    message(WARNING "BitSerializer requires at least clang-8.0")
endif()
if (CMAKE_COMPILER_IS_GNUCXX AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS "8.3")
    message(WARNING "BitSerializer requires at least gcc-8.3")
endif()

if(MSVC)
      if(CMAKE_CXX_FLAGS MATCHES "/W[0-4]")
        string(REGEX REPLACE "/W[0-4]" "/W4" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
      else()
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W4")
      endif()
    add_compile_options(/permissive- /bigobj)
elseif(CMAKE_COMPILER_IS_GNUCXX)
    add_compile_options(-Wall -Wextra -pedantic -Wno-psabi
        -Wno-unknown-pragmas -Wno-unused-but-set-parameter -Wno-unused-but-set-variable -Wno-maybe-uninitialized)
elseif(${CMAKE_CXX_COMPILER_ID} STREQUAL "Clang")
    add_compile_options(-Wall -Wextra -pedantic -Wno-unknown-pragmas -Wno-gnu-zero-variadic-macro-arguments)
endif()

# For debug libs, add "d" postfix
if(NOT DEFINED CMAKE_DEBUG_POSTFIX)
    set(CMAKE_DEBUG_POSTFIX "d")
endif()

# Code coverage instrumentation (gcov). Not supported on Windows (MSVC/clang-cl),
# where the "coverage" target and a report cannot be produced.
if(ENABLE_COVERAGE)
    if(MSVC)
        message(FATAL_ERROR "ENABLE_COVERAGE is not supported on Windows (MSVC/clang-cl), use GCC or Clang on Linux")
    endif()
    add_compile_options(--coverage)
    # add_link_options() requires CMake 3.13, keep compatibility with the declared minimum (3.10)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --coverage")
    set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} --coverage")
endif()

include_directories(
    "${CMAKE_CURRENT_LIST_DIR}/include"
)

# The optional fast_float headers are needed by every translation unit that includes
# the public Convert/archive headers.
if(BITSERIALIZER_HAS_FAST_FLOAT)
    get_target_property(BITSERIALIZER_FASTFLOAT_INCLUDE_DIRS FastFloat::fast_float INTERFACE_INCLUDE_DIRECTORIES)
    include_directories(SYSTEM ${BITSERIALIZER_FASTFLOAT_INCLUDE_DIRS})
    add_definitions(-DBITSERIALIZER_HAS_FAST_FLOAT=1)
endif()

# Build position-independent code even for static libraries: Linux executables
# are PIE by default and cannot link non-PIC static archives.
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Configuration the linkage type of the library (shared or static)
if(BUILD_SHARED_LIBS)
    set(BITSERIALIZER_LINK_TYPE "BITSERIALIZER_SHARED_LINK")
else()
    set(BITSERIALIZER_LINK_TYPE "BITSERIALIZER_STATIC_LINK")
endif()

# Configuration the output directory for all binaries
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bin)

# Automatic detection of std::filesystem availability
if(NOT DEFINED BITSERIALIZER_HAS_FILESYSTEM)
    include(CheckCXXSymbolExists)
    check_cxx_symbol_exists(std::filesystem::path::preferred_separator filesystem BITSERIALIZER_HAS_FILESYSTEM)
endif()

#################################################################################
# Static analysis
#################################################################################
if(STATIC_ANALYSIS_CLANG_TIDY)
    if(MSVC)
        find_program(CLANG_TIDY_PROGRAM NAMES "clang-tidy" PATHS "$ENV{ProgramFiles}/Microsoft Visual Studio/*/*/VC/Tools/Llvm/x64/bin/")
    else()
        find_program(CLANG_TIDY_PROGRAM NAMES "clang-tidy")
    endif()

    if (CLANG_TIDY_PROGRAM)
        set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
        set(CLANG_TIDY_COMMAND "${CLANG_TIDY_PROGRAM}" "--config-file=${PROJECT_SOURCE_DIR}/.clang-tidy")

        # Note: analysis of RapidYaml archive doesn't work due to incorrecly detected C4_MSVC (c4\compiler.hpp)
        if(MSVC)
            set(CLANG_TIDY_COMMAND "${CLANG_TIDY_PROGRAM};--extra-arg=/EHsc")
        endif()

        # Apply clang-tidy globally to all C++ targets
        set(CMAKE_CXX_CLANG_TIDY "${CLANG_TIDY_COMMAND}")
    else()
        message(WARNING "Could not find clang-tidy program, static analysis disabled")
    endif()
endif()

#################################################################################
# Targets configuration
#################################################################################
set(BITSERIALIZER_NAMESPACE "BitSerializer")

# Render a config.h copy from the template with LF line endings so the file doesn't appear
# as modified in Git on Windows (CMake writes native CRLF line endings otherwise).
function(bitserializer_configure_config_header out_file has_fast_float use_bundled_fast_float)
    # Values are passed explicitly instead of being saved and restored around the call:
    # function scope keeps the caller's variables untouched.
    set(BITSERIALIZER_HAS_FAST_FLOAT ${has_fast_float})
    set(BITSERIALIZER_USE_BUNDLED_FAST_FLOAT ${use_bundled_fast_float})
    if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.20)
        configure_file("${PROJECT_SOURCE_DIR}/cmake/${PROJECT_NAME}Config.h.in" "${out_file}" NEWLINE_STYLE LF)
    else()
        configure_file("${PROJECT_SOURCE_DIR}/cmake/${PROJECT_NAME}Config.h.in" "${out_file}")
    endif()
endfunction()

# Installed copy: records the optional dependencies found by this build, so that consumers
# without the exported targets compile the same code as the prebuilt archives.
bitserializer_configure_config_header(
    "${CMAKE_BINARY_DIR}/generated/include/${PROJECT_NAME}/config.h"
    ${BITSERIALIZER_HAS_FAST_FLOAT}
    ${BITSERIALIZER_USE_BUNDLED_FAST_FLOAT})

# Source-tree copy: committed to the repository and consumed by non-CMake builds (Bazel,
# FetchContent), where optional dependencies may be absent, so it keeps neutral defaults.
bitserializer_configure_config_header(
    "${CMAKE_CURRENT_LIST_DIR}/include/${PROJECT_NAME}/config.h"
    0
    0)

# Generate the Bazel module definition from a template so the version has a single
# source of truth (the project() version above). The generated file is committed
# because Bazel and the BCR source archive must work without running CMake.
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.20)
    configure_file("${PROJECT_SOURCE_DIR}/cmake/MODULE.bazel.in" "${PROJECT_SOURCE_DIR}/MODULE.bazel" @ONLY NEWLINE_STYLE LF)
else()
    configure_file("${PROJECT_SOURCE_DIR}/cmake/MODULE.bazel.in" "${PROJECT_SOURCE_DIR}/MODULE.bazel" @ONLY)
endif()

# Keep compiler-generated debug symbols for the prebuilt Debug packages.
if(MSVC)
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/pdb")

    function(bitserializer_set_compile_pdb inTarget inPdbName)
        set_target_properties(${inTarget} PROPERTIES
            COMPILE_PDB_NAME "${inPdbName}"
            COMPILE_PDB_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/pdb")
    endfunction()
endif()

# Private implementation of common code (object files)
add_library(common_impl OBJECT
    "src/common/binary_stream_reader.h"
    "src/common/binary_stream_reader.cpp"
    "src/common/simd/scan.h"
    "src/common/encoded_stream_reader.h"
    "src/common/encoded_stream_reader.cpp"
    "src/common/encoded_stream_writer.h"
    "src/common/encoded_stream_writer.cpp"
    "src/common/key_buffer_stack.h"
)
if(MSVC)
    bitserializer_set_compile_pdb(common_impl "bitserializer-common")
endif()

# BitSerializer core
set(BITSERIALIZER_CORE_NAME "core")
set(BITSERIALIZER_TARGETS ${BITSERIALIZER_CORE_NAME})
add_library(${BITSERIALIZER_CORE_NAME} INTERFACE)
add_library(${BITSERIALIZER_NAMESPACE}::${BITSERIALIZER_CORE_NAME} ALIAS ${BITSERIALIZER_CORE_NAME})

target_include_directories(${BITSERIALIZER_CORE_NAME} INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

target_compile_features(${BITSERIALIZER_CORE_NAME} INTERFACE cxx_std_17)

if(BITSERIALIZER_HAS_FAST_FLOAT)
    # Keep the dependency out of the installed target: the package config re-detects
    # FastFloat in the consumer environment and adds these usage requirements only
    # when the dependency is actually available there.
    foreach(_fastfloat_include_dir IN LISTS BITSERIALIZER_FASTFLOAT_INCLUDE_DIRS)
        target_include_directories(${BITSERIALIZER_CORE_NAME} INTERFACE $<BUILD_INTERFACE:${_fastfloat_include_dir}>)
    endforeach()
    target_compile_definitions(${BITSERIALIZER_CORE_NAME} INTERFACE $<BUILD_INTERFACE:BITSERIALIZER_HAS_FAST_FLOAT=1>)
endif()

if(BITSERIALIZER_HAS_FILESYSTEM)
    if(CMAKE_COMPILER_IS_GNUCXX OR (${CMAKE_SYSTEM_NAME} STREQUAL "Linux" AND ${CMAKE_CXX_COMPILER_ID} STREQUAL "Clang"))
        if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS "9.0")
            target_link_libraries(${BITSERIALIZER_CORE_NAME} INTERFACE stdc++fs)
        endif()
    endif()
endif()

# BitSerializer rapidjson archive
if(BUILD_RAPIDJSON_ARCHIVE)
    set(RAPIDJSON_ARCHIVE_NAME "rapidjson-archive")
    add_library(${RAPIDJSON_ARCHIVE_NAME} INTERFACE)
    add_library(${BITSERIALIZER_NAMESPACE}::${RAPIDJSON_ARCHIVE_NAME} ALIAS ${RAPIDJSON_ARCHIVE_NAME})
    list(APPEND BITSERIALIZER_TARGETS ${RAPIDJSON_ARCHIVE_NAME})

    set_target_properties(${RAPIDJSON_ARCHIVE_NAME}
        PROPERTIES
            OUTPUT_NAME "bitserializer-rapidjson"
    )

    find_package(RapidJSON CONFIG REQUIRED)
    target_link_libraries(${RAPIDJSON_ARCHIVE_NAME} INTERFACE
        ${BITSERIALIZER_NAMESPACE}::${BITSERIALIZER_CORE_NAME}
        rapidjson
    )
endif()

# BitSerializer pugixml archive
if(BUILD_PUGIXML_ARCHIVE)
    set(PUGIXML_ARCHIVE_NAME "pugixml-archive")
    add_library(${PUGIXML_ARCHIVE_NAME} INTERFACE)
    add_library(${BITSERIALIZER_NAMESPACE}::${PUGIXML_ARCHIVE_NAME} ALIAS ${PUGIXML_ARCHIVE_NAME})
    list(APPEND BITSERIALIZER_TARGETS ${PUGIXML_ARCHIVE_NAME})

    set_target_properties(${PUGIXML_ARCHIVE_NAME}
        PROPERTIES
            OUTPUT_NAME "bitserializer-pugixml"
    )

    find_package(pugixml CONFIG REQUIRED)
    target_link_libraries(${PUGIXML_ARCHIVE_NAME} INTERFACE
        ${BITSERIALIZER_NAMESPACE}::${BITSERIALIZER_CORE_NAME}
        pugixml::pugixml
    )
endif()

# BitSerializer rapidyaml archive
if(BUILD_RAPIDYAML_ARCHIVE)
    set(RAPIDYAML_ARCHIVE_NAME "rapidyaml-archive")
    add_library(${RAPIDYAML_ARCHIVE_NAME} INTERFACE)
    add_library(${BITSERIALIZER_NAMESPACE}::${RAPIDYAML_ARCHIVE_NAME} ALIAS ${RAPIDYAML_ARCHIVE_NAME})
    list(APPEND BITSERIALIZER_TARGETS ${RAPIDYAML_ARCHIVE_NAME})

    set_target_properties(${RAPIDYAML_ARCHIVE_NAME}
        PROPERTIES
            OUTPUT_NAME "bitserializer-ryaml"
    )

    find_package(ryml CONFIG REQUIRED)
    target_link_libraries(${RAPIDYAML_ARCHIVE_NAME} INTERFACE
        ${BITSERIALIZER_NAMESPACE}::${BITSERIALIZER_CORE_NAME}
        ryml::ryml
    )
endif()

# BitSerializer CSV archive
if(BUILD_CSV_ARCHIVE)
    # CSV archive object files
    add_library(csv_impl OBJECT
        "src/csv/csv_archive.cpp"
        "src/csv/csv_readers.h" "src/csv/csv_readers.cpp"
        "src/csv/csv_writers.h" "src/csv/csv_writers.cpp"
    )
    if(MSVC)
        bitserializer_set_compile_pdb(csv_impl "bitserializer-csv")
    endif()
    target_include_directories(csv_impl PRIVATE "src/")
    if(BUILD_SHARED_LIBS)
        target_compile_definitions(csv_impl PRIVATE BITSERIALIZER_BUILDING_DLL)
    endif()

    # CSV archive public library
    set(CSV_ARCHIVE_NAME "csv-archive")
    if(BUILD_SHARED_LIBS)
        add_library(${CSV_ARCHIVE_NAME} SHARED $<TARGET_OBJECTS:csv_impl> $<TARGET_OBJECTS:common_impl>)
        if(MSVC)
            set_target_properties(${CSV_ARCHIVE_NAME} PROPERTIES PDB_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/pdb")
        endif()
    else()
        add_library(${CSV_ARCHIVE_NAME} STATIC $<TARGET_OBJECTS:csv_impl> $<TARGET_OBJECTS:common_impl>)
    endif()
    add_library(${BITSERIALIZER_NAMESPACE}::${CSV_ARCHIVE_NAME} ALIAS ${CSV_ARCHIVE_NAME})
    list(APPEND BITSERIALIZER_TARGETS ${CSV_ARCHIVE_NAME})

    set_target_properties(${CSV_ARCHIVE_NAME}
        PROPERTIES
            OUTPUT_NAME "bitserializer-csv"
    )

    target_link_libraries(${CSV_ARCHIVE_NAME} INTERFACE
        ${BITSERIALIZER_NAMESPACE}::${BITSERIALIZER_CORE_NAME}
    )
endif()

# BitSerializer MsgPack archive
if(BUILD_MSGPACK_ARCHIVE)
    # MsgPack archive object files
    add_library(msgpack_impl OBJECT
        "src/msgpack/msgpack_archive.cpp"
        "src/msgpack/msgpack_readers.h" "src/msgpack/msgpack_readers.cpp"
        "src/msgpack/msgpack_writers.h" "src/msgpack/msgpack_writers.cpp"
    )
    if(MSVC)
        bitserializer_set_compile_pdb(msgpack_impl "bitserializer-msgpack")
    endif()
    target_include_directories(msgpack_impl PRIVATE "src/")
    if(BUILD_SHARED_LIBS)
        target_compile_definitions(msgpack_impl PRIVATE BITSERIALIZER_BUILDING_DLL)
    endif()

    # MsgPack archive public library
    set(MSGPACK_ARCHIVE_NAME "msgpack-archive")
    if(BUILD_SHARED_LIBS)
        add_library(${MSGPACK_ARCHIVE_NAME} SHARED $<TARGET_OBJECTS:msgpack_impl> $<TARGET_OBJECTS:common_impl>)
        if(MSVC)
            set_target_properties(${MSGPACK_ARCHIVE_NAME} PROPERTIES PDB_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/pdb")
        endif()
    else()
        add_library(${MSGPACK_ARCHIVE_NAME} STATIC $<TARGET_OBJECTS:msgpack_impl> $<TARGET_OBJECTS:common_impl>)
    endif()
    add_library(${BITSERIALIZER_NAMESPACE}::${MSGPACK_ARCHIVE_NAME} ALIAS ${MSGPACK_ARCHIVE_NAME})
    list(APPEND BITSERIALIZER_TARGETS ${MSGPACK_ARCHIVE_NAME})

    set_target_properties(${MSGPACK_ARCHIVE_NAME}
        PROPERTIES
            OUTPUT_NAME "bitserializer-msgpack"
    )

    target_link_libraries(${MSGPACK_ARCHIVE_NAME} INTERFACE
        ${BITSERIALIZER_NAMESPACE}::${BITSERIALIZER_CORE_NAME}
    )
endif()

# BitSerializer JSON archive
if(BUILD_JSON_ARCHIVE)
    # JSON archive object files
    add_library(json_impl OBJECT
        "src/json/json_write_root_scope.cpp"
        "src/json/json_read_root_scope.cpp" "src/json/json_read_root_scope_jsonc.cpp"
        "src/json/json_read_root_scope.h"
        "src/json/readers/json_reader_common.h"
        "src/json/readers/json_string_readers.h" "src/json/readers/json_string_readers_impl.h"
        "src/json/readers/json_string_readers.cpp" "src/json/readers/json_string_readers_jsonc.cpp"
        "src/json/readers/json_stream_readers.h" "src/json/readers/json_stream_readers_impl.h"
        "src/json/readers/json_stream_readers.cpp" "src/json/readers/json_stream_readers_jsonc.cpp"
        "src/json/writers/json_writer_common.h"
        "src/json/writers/json_string_writers.h" "src/json/writers/json_string_writers.cpp"
        "src/json/writers/json_stream_writers.h" "src/json/writers/json_stream_writers.cpp"
    )
    if(MSVC)
        bitserializer_set_compile_pdb(json_impl "bitserializer-json")
    endif()
    target_include_directories(json_impl PRIVATE "src/")
    if(BUILD_SHARED_LIBS)
        target_compile_definitions(json_impl PRIVATE BITSERIALIZER_BUILDING_DLL)
    endif()

    # JSON archive public library
    set(JSON_ARCHIVE_NAME "json-archive")
    if(BUILD_SHARED_LIBS)
        add_library(${JSON_ARCHIVE_NAME} SHARED $<TARGET_OBJECTS:json_impl> $<TARGET_OBJECTS:common_impl>)
        if(MSVC)
            set_target_properties(${JSON_ARCHIVE_NAME} PROPERTIES PDB_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/pdb")
        endif()
    else()
        add_library(${JSON_ARCHIVE_NAME} STATIC $<TARGET_OBJECTS:json_impl> $<TARGET_OBJECTS:common_impl>)
    endif()
    add_library(${BITSERIALIZER_NAMESPACE}::${JSON_ARCHIVE_NAME} ALIAS ${JSON_ARCHIVE_NAME})
    list(APPEND BITSERIALIZER_TARGETS ${JSON_ARCHIVE_NAME})

    set_target_properties(${JSON_ARCHIVE_NAME}
        PROPERTIES
            OUTPUT_NAME "bitserializer-json"
    )

    target_link_libraries(${JSON_ARCHIVE_NAME} INTERFACE
        ${BITSERIALIZER_NAMESPACE}::${BITSERIALIZER_CORE_NAME}
    )
endif()

#################################################################################
# Tests (optional)
#################################################################################
if(BUILD_TESTS OR BUILD_BENCHMARKS)
    add_subdirectory(src/testing_tools)
endif()

if(BUILD_TESTS)
    include(GoogleTest)
    include(CTest)

    # Configure memory check
    if(CMAKE_MEMORYCHECK_COMMAND)
        set(MEMORYCHECK_COMMAND "${CMAKE_MEMORYCHECK_COMMAND}")
        set(MEMORYCHECK_COMMAND_OPTIONS "--leak-check=full --error-exitcode=1")
    endif()

    # Configure tests
    enable_testing()
    set_tests_properties(${myTests_targets} PROPERTIES TIMEOUT 10)
    add_subdirectory(tests/unit_tests)
    add_subdirectory(tests/integration_tests)
endif()

#################################################################################
# Code coverage report (optional)
#################################################################################
if(ENABLE_COVERAGE)
    find_program(GCOVR_EXECUTABLE gcovr)
    if(NOT GCOVR_EXECUTABLE)
        message(WARNING "gcovr not found, the 'coverage' target is unavailable")
    else()
        if(NOT BUILD_TESTS)
            message(WARNING "ENABLE_COVERAGE is set but BUILD_TESTS is OFF, the coverage report will be empty")
        endif()

        # Gcovr >= 8.3 no longer merges line counters from different template instances by default,
        # which duplicates lines in the report. Use --merge-lines when the installed version supports it.
        set(_gcovr_extra_args)
        execute_process(COMMAND "${GCOVR_EXECUTABLE}" --help
            OUTPUT_VARIABLE _gcovr_help
            ERROR_QUIET)
        if(_gcovr_help MATCHES "--merge-lines")
            list(APPEND _gcovr_extra_args --merge-lines)
        endif()

        set(_coverage_dir "${CMAKE_BINARY_DIR}/coverage")
        add_custom_target(coverage
            COMMAND ${CMAKE_COMMAND} -E make_directory "${_coverage_dir}" "${_coverage_dir}/html"
            COMMAND "${GCOVR_EXECUTABLE}"
                ${_gcovr_extra_args}
                --root "${PROJECT_SOURCE_DIR}"
                -x "${_coverage_dir}/coverage.xml"
                --xml-pretty
                --html-details
                -o "${_coverage_dir}/html/index.html"
                --filter "${PROJECT_SOURCE_DIR}/include/bitserializer/"
                --filter "${PROJECT_SOURCE_DIR}/src/"
                --exclude "${PROJECT_SOURCE_DIR}/src/testing_tools/"
                --exclude ".*/include/bitserializer/config\\.h"
                --exclude ".*vcpkg_installed.*"
                --print-summary
                "${CMAKE_BINARY_DIR}"
            COMMAND ${CMAKE_COMMAND}
                -DCOVERAGE_FILE=${_coverage_dir}/coverage.xml
                -DSOURCE_ROOT=${PROJECT_SOURCE_DIR}
                -P "${PROJECT_SOURCE_DIR}/cmake/fix_cobertura_paths.cmake"
            WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
            COMMENT "Generating code coverage report (gcovr)"
            VERBATIM)
    endif()
endif()

#################################################################################
# Benchmarks (optional)
#################################################################################
if(BUILD_BENCHMARKS OR BUILD_MICROBENCHMARKS)
    add_subdirectory(benchmarks/harness)
endif()

if(BUILD_BENCHMARKS)
    add_subdirectory(benchmarks/archives)
endif()

if(BUILD_MICROBENCHMARKS)
    add_subdirectory(benchmarks/microbenchmarks)
endif()

#################################################################################
# Samples (optional)
#################################################################################
if(BUILD_SAMPLES)
    add_subdirectory(samples)
endif()

#################################################################################
# Installation
#################################################################################
set(INSTALL_CONFIGDIR ${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME})

install(TARGETS ${BITSERIALIZER_TARGETS}
    EXPORT ${PROJECT_NAME}_Targets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

install(FILES "${PROJECT_SOURCE_DIR}/license.txt"
    DESTINATION ${CMAKE_INSTALL_DOCDIR})

if(BITSERIALIZER_HAS_FAST_FLOAT)
    install(FILES "${PROJECT_SOURCE_DIR}/licenses/fast_float.txt"
        DESTINATION ${CMAKE_INSTALL_DOCDIR})
endif()

if(BITSERIALIZER_USE_BUNDLED_FAST_FLOAT)
    set(_fastfloat_headers_installed FALSE)
    foreach(_fastfloat_include_dir IN LISTS BITSERIALIZER_FASTFLOAT_INCLUDE_DIRS)
        if(EXISTS "${_fastfloat_include_dir}/fast_float/fast_float.h")
            install(DIRECTORY "${_fastfloat_include_dir}/fast_float"
                DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/bitserializer/third_party")
            set(_fastfloat_headers_installed TRUE)
        endif()
    endforeach()
    if(NOT _fastfloat_headers_installed)
        message(FATAL_ERROR "Unable to locate fast_float headers for BITSERIALIZER_BUNDLE_FAST_FLOAT")
    endif()
endif()

if(MSVC)
    if(BUILD_SHARED_LIBS)
        set(_bitserializer_pdb_install_dir ${CMAKE_INSTALL_BINDIR})
    else()
        set(_bitserializer_pdb_install_dir ${CMAKE_INSTALL_LIBDIR})
    endif()
    install(DIRECTORY "${CMAKE_BINARY_DIR}/pdb/"
        DESTINATION ${_bitserializer_pdb_install_dir}
        CONFIGURATIONS Debug
        FILES_MATCHING PATTERN "*.pdb")
endif()

write_basic_package_version_file("${PROJECT_NAME}ConfigVersion.cmake"
                                 VERSION ${PROJECT_VERSION}
                                 COMPATIBILITY ExactVersion)

configure_package_config_file(
    "${PROJECT_SOURCE_DIR}/cmake/${PROJECT_NAME}Config.cmake.in"
    "${PROJECT_BINARY_DIR}/${PROJECT_NAME}Config.cmake"
    INSTALL_DESTINATION ${INSTALL_CONFIGDIR})

install(EXPORT ${PROJECT_NAME}_Targets
    FILE ${PROJECT_NAME}Targets.cmake
    NAMESPACE ${BITSERIALIZER_NAMESPACE}::
    DESTINATION ${INSTALL_CONFIGDIR})

install(FILES "${PROJECT_BINARY_DIR}/${PROJECT_NAME}Config.cmake"
              "${PROJECT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake"
        DESTINATION ${INSTALL_CONFIGDIR})

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/bitserializer
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
        FILES_MATCHING PATTERN "*.h" PATTERN "*_archive.h" EXCLUDE
        PATTERN "config.h" EXCLUDE)

# Install the generated header with the detected optional features instead of the neutral
# copy from the source tree.
install(FILES "${CMAKE_BINARY_DIR}/generated/include/${PROJECT_NAME}/config.h"
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/${PROJECT_NAME})

if(BUILD_JSON_ARCHIVE)
    install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/include/bitserializer/json_archive.h
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/bitserializer)
endif()

if(BUILD_RAPIDJSON_ARCHIVE)
    install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/include/bitserializer/rapidjson_archive.h
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/bitserializer)
endif()

if(BUILD_PUGIXML_ARCHIVE)
    install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/include/bitserializer/pugixml_archive.h
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/bitserializer)
endif()

if(BUILD_RAPIDYAML_ARCHIVE)
    install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/include/bitserializer/rapidyaml_archive.h
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/bitserializer)
endif()

if(BUILD_CSV_ARCHIVE)
    install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/include/bitserializer/csv_archive.h
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/bitserializer)
endif()

if(BUILD_MSGPACK_ARCHIVE)
    install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/include/bitserializer/msgpack_archive.h
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/bitserializer)
endif()
