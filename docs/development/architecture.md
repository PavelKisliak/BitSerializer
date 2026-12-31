### [BitSerializer](../../README.md) / Architecture

### Overview

The library uses an **archive pattern**: each format provides `input_archive_type` (deserialization) and `output_archive_type` (serialization). `BitSerializer::LoadObject<TArchive>()` / `SaveObject<TArchive>()` dispatch values through `Detail::Dispatch()`, which routes fundamentals, STD containers, KeyValue pairs, and custom classes to the correct `Serialize()` overload.

The code example below serializes a `User` object — the diagram that follows visualizes the same flow step by step:

```cpp
struct User
{
    int Id = 0;
    std::string Name;
    std::vector<std::string> Tags;

    template <class TArchive>
    void Serialize(TArchive& archive)
    {
        archive << KeyValue("Id", Id);
        archive << KeyValue("Name", Name);
        archive << KeyValue("Tags", Tags);
    }
};

// Usage:
std::string output;
BitSerializer::SaveObject<JsonArchive>(user, output);
```

```mermaid
sequenceDiagram
    participant User
    participant UserObj as UserObject.Serialize()
    participant API as BitSerializer API
    participant Dispatch
    participant Serialize as Serialize()
    participant Root as Root Scope
    participant ObjScope as Object Scope
    participant ArrScope as Array Scope

    User->>API: SaveObject<TArchive>(userObj, output)
    API->>Root: output_archive_type(output, context)
    API->>Dispatch: Dispatch(rootScope, userObj)
    Dispatch->>Serialize: Serialize(rootScope, userObj)

    Note over Serialize: For classes with Serialize() method:<br/>1. CountMapObjectFields(archive, userObj)<br/>2. archive.OpenObjectScope(mapSize)

    Serialize->>Root: rootScope.OpenObjectScope(mapSize)
    Root-->>Serialize: ObjectScope (opened)
    Serialize->>UserObj: userObj.Serialize(objectScope)

    Note over Root: Root scope has the same contract<br/>as child scopes (SerializeValue,<br/>OpenArrayScope, OpenObjectScope...).<br/>Compile-time validation works for all scopes.

    UserObj->>Dispatch: objectScope << KeyValue("Id", id)<br/>(operator<< calls Dispatch)
    Dispatch->>Serialize: Serialize(objectScope, "Id", id)
    Serialize->>ObjScope: objectScope.SerializeValue("Id", id)

    UserObj->>Dispatch: objectScope << KeyValue("Items", vec)<br/>(operator<< calls Dispatch)
    Dispatch->>Serialize: Serialize(objectScope, "Items", vec)
    Serialize->>ObjScope: objectScope.OpenArrayScope("Items", size)
    ObjScope-->>Serialize: ArrayScope (opened)

    loop for each element
        Serialize->>ArrScope: arrScope.SerializeValue(elem)
    end
    Note over Root: Child scopes destroyed via RAII.<br/>Finalize() is called on root only.

    Root->>API: rootScope.Finalize()
    API-->>User: output string/stream
```

### Archive Traits

Each archive declares capabilities via a traits struct (e.g. `JsonArchiveTraits`). Archives are assembled via `ArchiveBase<Traits, ReadRootScope, WriteRootScope>` which sets `input_archive_type` / `output_archive_type`.

| Trait | Role |
|-------|------|
| `preferred_output_type` | Default buffer type for serialized output (`std::string`) |
| `string_view_type` | Canonical string view for I/O (`std::string_view`) |
| `is_binary` | Whether format is binary (`true` for MsgPack) |
| `require_array_size` / `require_map_size` | Whether size must be known before writing |

Stream support is determined at compile-time via `is_archive_support_{input,output}_data_type_v` (checks `is_constructible_v` of root scope with `(stream, SerializationContext&)`). If an archive lacks stream constructors, `bit_serializer.h` applies a fallback: **Load** → read stream into `preferred_output_type`, verify UTF-8, skip BOM, delegate to string `LoadObject`; **Save** → serialize to `preferred_output_type`, write optional BOM + data to stream. Only `char` streams and UTF-8 are supported in the fallback.

### Archive scope contract

A **scope** is a short-lived RAII object responsible for serializing the current node (object, array, or binary blob) in the archive. It does not own child scopes — each nested node creates its own scope, and when all nested elements are serialized, the parent scope's destructor finalizes the node. Root, object, and array scopes each implement the same core interface. Scopes inherit from both the archive traits and `ArchiveScope<SerializeMode>`, which provides `GetMode()`, `IsSaving()`, `IsLoading()`, `GetContext()`, `GetOptions()`, the serialization status (`GetResult()`) and the opened/not-opened state (`IsOpened()`, `operator bool`).

`Open*Scope()` returns the concrete scope **by value**. A scope is either *opened* (status `SerializationResult::Value`) or *not opened*: when the node cannot be opened (on load or save), the returned scope carries the reason (`Absent`, `Null`, `Mismatch` or `Overflow`), so `IsOpened()`/`operator bool` yield `false`, `GetResult()` returns the status, and the scope performs no operation on destruction. The `ScopeUnopened<Status>` tag carries that status into the scope constructor at compile time.

| Method | Scope types | Mode | Description |
|--------|------------|------|-------------|
| `IsOpened()` / `operator bool` | All | Both | Whether the scope was successfully opened (`GetResult() == SerializationResult::Value`) |
| `GetResult()` | All | Both | Serialization status: `Value` when opened; `Absent`, `Null`, `Mismatch` or `Overflow` otherwise |
| `GetPath()` | Path-aware scopes | Both (validation uses Load only) | Current path in archive for error messages; JSON/MsgPack nested write scopes do not expose it |
| `SerializeValue(T& value)` | Root, Array, Binary | Both | Serialize next value; returns `SerializationResult` |
| `SerializeValue(TKey&& key, T& value)` | Object | Both | Serialize value by key; returns `SerializationResult` |
| `OpenArrayScope(...)` | Root, Array, Object | Both | Open nested array |
| `OpenObjectScope(...)` | Root, Array, Object | Both | Open nested object |
| `OpenBinaryScope(...)` | Root, Array, Object | Both | Open nested binary (if supported) |
| `Finalize()` | Root only | Both | Called after serialization completes |
| `GetEstimatedSize()` | Array, Object, Binary | Load | Element count for container reserve |
| `IsEnd()` | Array, Binary | Load | `true` when all elements read |
| `VisitKeys(TCallback&&)` | Object | Load | Enumerates all keys (re-seeks to start) |

`SerializeValue()`/`Serialize()` return `SerializationResult`: `Value` when the value was loaded or saved, `Null` when a present value is `null`, `Absent` when the key/element/column/attribute is missing (or an `OmitIfNull` value was omitted on save), `Mismatch` when a present value cannot be loaded into the target type, and `Overflow` when a present number is out of range. The archive scopes apply `MismatchedTypesPolicy` and `OverflowNumberPolicy`: `ThrowError` throws and `Skip` consumes the value while returning the original `Mismatch`/`Overflow` status.

All scopes, including root, implement the same contract — the combination of methods (`SerializeValue`, `OpenArrayScope`, `OpenObjectScope`) which enables **compile-time format validation**. For example, CSV root only has `OpenArrayScope()` (no `SerializeValue()`), so serializing a primitive at root level is a compile error. See `serialization_detail/serialization_dispatch.h` and the respective archive headers for details.

### Archive path contract

`GetPath()` returns an `ArchivePath` assembled lazily from the scope chain; validation uses it during loading to report error locations. The root path is empty. Key segments are escaped with RFC 6901 rules (`~` becomes `~0`, `/` becomes `~1`) and path text is UTF-8. For indexed scopes (JSON/JSONC, MsgPack, RapidJSON, RapidYaml, ArchiveStub), array/sequence/binary element segments are appended as 0-based decimal indices; CSV and XML use the format-specific mappings below.

Path semantics on indexed scopes (JSON/JSONC, MsgPack, RapidJSON, RapidYaml, ArchiveStub):

- A child scope uses the active element index (or active object key) of its parent: array read scopes and shared save/load array scopes resolve the parent path through `GetPathForChild()`.
- A direct `GetPath()` call on an array scope follows slot-cursor semantics in both modes: it returns the current slot index before reading/writing the next element and the next slot index after consuming it. Shared save/load scopes apply the same cursor and active-element rules in both modes.
- Validation runs only during loading; save paths are not used for validation errors. Nested write scopes of the built-in JSON and MsgPack archives do not expose `GetPath()`; shared indexed scopes (RapidJSON, RapidYaml, ArchiveStub), CSV scopes and XML scopes expose paths for parity with loading, using their own mappings below.

Format mappings:

- **JSON/JSONC**: paths are RFC 6901 JSON Pointers. RapidJSON (deprecated) follows the same mapping for the paths exposed by its scopes.
- **MsgPack**: the map/array/binary data model uses the same JSON Pointer-style `/`-separated tokens and escaping with 0-based array and binary indices. Non-string map keys (integer, floating-point and timestamp keys are supported) are converted to text with `Convert::ToString`; a numeric key and a string key with the same textual form therefore produce the same path token.
- **YAML**: the RapidYaml mapping/sequence data model uses the same JSON Pointer-style tokens and escaping with 0-based sequence indices; supported YAML keys are string-like.
- **CSV**: the table is mapped as a JSON array of row objects, so paths have the form `/<rowIndex>/<columnKey>` with 0-based data-row indices (the header row is not counted when headers are enabled) and escaped column keys.
- **XML**: paths use pugixml's `xml_node::path()` syntax for the element, followed by the escaped leaf key. XML is format-specific and does not claim RFC 6901 compliance; pugixml paths use element names only, so an attribute and a child element with the same name, as well as repeated same-name siblings, can produce the same path.

### Serialization result

The low-level `Serialize()`/`SerializeValue()` overloads and archive scopes return `BitSerializer::SerializationResult` (defined in `serialization_detail/archive_base.h`): `Value` when the value was loaded or saved, `Null` when a present value is `null`, `Absent` when the key/element/column/attribute is missing (or an `OmitIfNull` value was omitted on save), `Mismatch` when a present value cannot be represented by the target type, and `Overflow` when a number is out of range. `IsLoaded(result)` is equivalent to `result == SerializationResult::Value`; `IsError(result)` is `true` for `Mismatch` and `Overflow`.

`std::nullptr_t` loads a present `null` as `Value` (a missing key is still `Absent`); `std::monostate` delegates to `std::nullptr_t`. Raw payloads (`RawPayload`) return `Value` for any present token, including `null`; missing keys return `Absent`.

Archive scopes store their status and expose it via `GetResult()`; `IsOpened()` and `operator bool` are true only for `Value`. `Open*Scope()` methods return `ScopeUnopened<TResult>` (for example `ScopeUnopened<SerializationResult::Absent>{}`) when they cannot open a node; `ScopeUnopened` has no runtime payload, rejects `SerializationResult::Value` at compile time, and can carry `Absent`, `Null`, `Mismatch` or `Overflow`. Every scope constructor must propagate the `ScopeUnopened<TResult>` status it receives. `Detail::Dispatch()` passes the `SerializationResult` to validators and refiners directly; built-in validators and refiners receive and check that status.

Format-specific behavior:

- **XML**: an empty element (`<x/>`, `<x></x>`) loads as `Null` for scalars/strings and opens nested object/array scopes with `ScopeUnopened<Null>`; for `std::nullptr_t` it is `Value`. A no-key root container (`<root/>`) or a present keyed root element is an opened empty container (`Value`); because an empty element cannot represent both `null` and an empty nested container, an empty nested container is not preserved on a round-trip. An absent attribute is `Absent` (including for `std::nullptr_t`); a present attribute, even empty, is `Value`, and type policies are not applied to attribute text.
- **YAML**: scalar `null`/`~` loads as `Null`; mapping elements (`key: value`) are key-value nodes and are not confused with `null`. Value positions beyond the end of an array are `Absent`; structural parse errors throw `ParsingException`, not `Mismatch`.
- **CSV**: empty cells cannot represent `Null`: a non-string empty cell is `Absent`, a string-like cell is `Value("")`, and `std::nullptr_t` is `Value`. Through string conversion, enums/chrono/ctime fail with `Mismatch` or an exception according to policy, `std::filesystem::path` becomes an empty path (`Value`), and `std::optional<std::string>` becomes an engaged empty string. `OpenObjectScope` returns `Absent` when there is no next row; malformed CSV throws `ParsingException`.
- **MsgPack**: `OpenBinaryScope` is a probe. A binary array opens (`Value`), `nil` is consumed and reported as `Null`, and a non-binary value is not consumed and reported as `Mismatch` without applying the policy, so the generic binary fallback can try the regular array scope. The fallback is used only for `Mismatch`; `Absent` and `Null` are returned as is. Low-level readers return raw `Value`/`Null`/`Mismatch`/`Overflow` statuses and consume mismatched or overflowing tokens; `Detail::ResolveMsgPackReadResult()` applies `MismatchedTypesPolicy`/`OverflowNumberPolicy` in the scopes.
- **JSON**: the low-level `IJsonReader` reports `Value`, `Null`, `Mismatch`, or `Overflow`. A valid token that does not match the target or overflows is left unconsumed; `null` is consumed and reported as `Null`. `Detail::ResolveJsonReadResult()` applies `MismatchedTypesPolicy`/`OverflowNumberPolicy` in the scopes: `ThrowError` throws, while `Skip` consumes the token with `SkipValue()` and returns the original `Mismatch` or `Overflow` status. Structural parse errors throw `ParsingException`.
- **RapidJSON** (deprecated) follows the JSON status behavior.

Custom archives implement `SerializeValue()` methods returning `SerializationResult` and `Open*Scope()` methods returning scopes that carry the status and propagate `ScopeUnopened<TResult>`.

### Loading semantics: arrays and objects

These rules are part of the archive contract and are locked by the shared test helpers (`TestSkippedArrayValues`, `TestMismatchedArrayValue`, `TestMismatchedFieldPolicy` in `src/testing_tools/common_test_methods.h`).

**Array scopes** (sequences) map **one archive slot to one target slot**, regardless of whether the value was successfully converted:

- `SerializeValue()` / `Open*Scope()` consume the current slot even when the value is *skipped* — a `null` value or a value rejected by `MismatchedTypesPolicy::Skip` / `OverflowNumberPolicy::Skip`.
- The slot counter used by `IsEnd()` (and, for text formats, the read of the next value separator) is advanced for every consumed slot, so a skipped value never shifts the following values.
- The target slot is left untouched: an element of a fixed C-array or of a pre-filled container keeps its previous value; a newly created element of a dynamic container stays default-constructed. `Skip` means "ignore the value", not "remove/compact the container element" (arity is preserved).
- A fixed-size array must consume exactly `N` slots; a mismatch between the number of slots in the archive and the target size is reported as `SerializationException(OutOfRange)`.
- Nested scopes follow the same rule: a skipped nested array/object consumes one parent slot.

Example: loading `[null, 5]` into `int[2]` (or `std::vector<int>`) leaves the first element unchanged (or default-initialized) and loads `5` into the second one.

**Object scopes** (key-value maps) are key-driven:

- `SerializeValue(key, value)` / `Open*Scope(key, ...)` look up the key by name; the order of keys in the archive is irrelevant. Unknown keys are skipped.
- If the key is missing, the target is left unchanged and the call returns `SerializationResult::Absent`; use `KeyValue(..., Required())` to report a validation error instead.
- Validators and refiners receive `(value, SerializationResult result)`. `Required()` accepts `Value` and (for nullable-capable targets) `Null`, and rejects `Absent`/`Mismatch`/`Overflow`; `Validate::NotNull()` rejects `Null`; other built-in validators and string refiners process only `Value`; `Refine::Fallback()` applies to `Absent` and to `Mismatch`/`Overflow` returned by `Skip` policies, and preserves `Null`.
- A value with a mismatched type follows `MismatchedTypesPolicy`: `ThrowError` (the default) throws, `Skip` leaves the target unchanged, consumes the key-value pair and returns `SerializationResult::Mismatch`. An out-of-range number follows `OverflowNumberPolicy` the same way and returns `SerializationResult::Overflow`.
- Null values are excluded from `MismatchedTypesPolicy` and are simply skipped (same as in arrays); the call returns `SerializationResult::Null`.
- Remaining key-value pairs are skipped when the object scope is destroyed, so a partially loaded object does not desynchronize the archive.

### Archive type alias

The top-level archive (e.g., `MsgPackArchive`) is a type alias that specializes `ArchiveBase` with the archive's traits and root scope classes:

```cpp
using MsgPackArchive = ArchiveBase<
    Detail::MsgPackArchiveTraits,
    Detail::MsgPackReadRootScope,
    Detail::MsgPackWriteRootScope
>;
```

`ArchiveBase` inherits the traits struct and provides:
- Traits constants (`archive_type`, `key_type`, `is_binary`, `require_array_size`, etc.)
- `input_archive_type` — root scope class for deserialization
- `output_archive_type` — root scope class for serialization
