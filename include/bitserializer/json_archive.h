/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <cstdint>
#include <iosfwd>
#include <string>
#include <string_view>
#include <type_traits>
#include "bitserializer/export.h"
#include "bitserializer/common/text.h"
#include "bitserializer/convert.h"
#include "bitserializer/serialization_detail/archive_base.h"
#include "bitserializer/serialization_detail/archive_key.h"
#include "bitserializer/serialization_detail/errors_handling.h"
#include "bitserializer/serialization_detail/object_traits.h"


namespace BitSerializer::Json {

/**
 * @brief Bit flags describing individual optional JSON extensions.
 *
 * Used to describe the feature set of a JSON dialect (see `ArchiveType` and
 * `Detail::GetFormatFeatures`). Values can be combined with the bitwise OR
 * operator, for example: `JsonFeatures::Comments | JsonFeatures::TrailingCommas`.
 */
enum class JsonFeatures : uint32_t
{
	/// Strict JSON without extensions.
	None = 0,

	/// Allows C-style `//` line and `/* */` block comments.
	Comments = 1u << 0,

	/// Allows a single trailing comma before a closing `]` or `}`.
	TrailingCommas = 1u << 1,

	/// Enables all supported extensions.
	All = (1u << 0) | (1u << 1)
};

constexpr JsonFeatures operator|(JsonFeatures lhs, JsonFeatures rhs) noexcept
{
	return static_cast<JsonFeatures>(static_cast<uint32_t>(lhs) | static_cast<uint32_t>(rhs));
}

constexpr JsonFeatures operator&(JsonFeatures lhs, JsonFeatures rhs) noexcept
{
	return static_cast<JsonFeatures>(static_cast<uint32_t>(lhs) & static_cast<uint32_t>(rhs));
}

constexpr JsonFeatures& operator|=(JsonFeatures& lhs, JsonFeatures rhs) noexcept
{
	lhs = lhs | rhs;
	return lhs;
}

constexpr JsonFeatures& operator&=(JsonFeatures& lhs, JsonFeatures rhs) noexcept
{
	lhs = lhs & rhs;
	return lhs;
}

/**
 * @brief Returns `true` when all bits of `feature` are present in `features`.
 */
constexpr bool HasFeature(JsonFeatures features, JsonFeatures feature) noexcept
{
	return (features & feature) == feature;
}

/**
 * @brief Determines whether a raw payload of format `source` can be embedded into an archive of format `target`.
 *
 * Strict JSON is a subset of JSONC, therefore a raw block of pure JSON can be inserted into a JSONC document,
 * but not the other way around (a JSONC block may contain comments which are not valid in strict JSON).
 */
constexpr bool IsRawPayloadCompatible(ArchiveType source, ArchiveType target) noexcept
{
	return source == target || (source == ArchiveType::Json && target == ArchiveType::Jsonc);
}

namespace Detail {

/**
 * @brief Returns the feature set enabled for the given archive type.
 *
 * Only JSON archive types (`ArchiveType::Json` and `ArchiveType::Jsonc`) are valid here;
 * other types are rejected by a `static_assert` in the JSON readers.
 */
constexpr JsonFeatures GetFormatFeatures(ArchiveType archiveType) noexcept
{
	switch (archiveType)
	{
	case ArchiveType::Json:
		return JsonFeatures::None;
	case ArchiveType::Jsonc:
		return JsonFeatures::All;
	default:
		return JsonFeatures::None;
	}
}

/**
 * @brief Json archive traits.
 *
 * @tparam TArchiveType Archive type advertised by the archive (e.g. `ArchiveType::Jsonc`).
 */
template <ArchiveType TArchiveType = ArchiveType::Json>
struct JsonArchiveTraits  // NOLINT(cppcoreguidelines-special-member-functions)
{
	static_assert(TArchiveType == ArchiveType::Json || TArchiveType == ArchiveType::Jsonc,
		"BitSerializer. The specified archive type is not supported by the JSON archive");

	static constexpr ArchiveType archive_type = TArchiveType;
	using key_type = std::string;
	using supported_key_types = SupportedKeyTypes<key_type, std::string_view>;
	using string_view_type = std::string_view;
	using preferred_output_type = std::string;
	using raw_type = RawPayload<std::string, TArchiveType>;
	static constexpr char path_separator = '/';
	static constexpr bool is_binary = false;
	static constexpr bool require_array_size = false;
	static constexpr bool require_map_size = false;

protected:
	~JsonArchiveTraits() = default;
};

enum class ValueType
{
	Null,
	Boolean,
	UnsignedInteger,
	SignedInteger,
	Float,
	String,
	Array,
	Object
};

class BITSERIALIZER_API IJsonWriter
{
public:
	virtual ~IJsonWriter() = default;

	template <typename T>
	void WriteValue(T value)
	{
		// Some integer types don't have fixed-size convertible types
		static_assert(!std::is_same_v<compatible_fixed_t<T>, void>);
		WriteValue(static_cast<compatible_fixed_t<T>>(value));
	}

	virtual void WriteValue(std::nullptr_t) = 0;

	virtual void WriteValue(bool value) = 0;

	virtual void WriteValue(uint8_t value) = 0;
	virtual void WriteValue(uint16_t value) = 0;
	virtual void WriteValue(uint32_t value) = 0;
	virtual void WriteValue(uint64_t value) = 0;

	virtual void WriteValue(int8_t value) = 0;
	virtual void WriteValue(int16_t value) = 0;
	virtual void WriteValue(int32_t value) = 0;
	virtual void WriteValue(int64_t value) = 0;

	virtual void WriteValue(float value) = 0;
	virtual void WriteValue(double value) = 0;
	virtual void WriteValue(long double value) = 0;

	virtual void WriteValue(const char* value) = 0;	// To avoid conflict with the boolean overload
	virtual void WriteValue(std::string_view value) = 0;

	virtual void WriteRawValue(std::string_view value) = 0;

	virtual void WriteValueSeparator() = 0;

	virtual void BeginArray() = 0;
	virtual void EndArray(bool hasElements) = 0;

	virtual void BeginObject() = 0;
	virtual void WriteKey(std::string_view key) = 0;
	/**
	 * @brief Writes a key that is known to require no escaping (e.g. a validated string literal),
	 * skipping the runtime escape scan performed by `WriteKey()`.
	 */
	virtual void WriteRawKey(std::string_view key) = 0;
	virtual void EndObject(bool hasElements) = 0;

	/**
	 * @brief Flushes any buffered output to the underlying stream (no-op for in-memory writers).
	 */
	virtual void Flush() {}
};

class BITSERIALIZER_API IJsonReader
{
public:
	virtual ~IJsonReader() = default;

	[[nodiscard]] virtual size_t GetPosition() const noexcept = 0;
	virtual void SetPosition(size_t pos) = 0;
	[[nodiscard]] virtual size_t GetLineNumber() const noexcept = 0;
	[[nodiscard]] virtual bool IsEnd() const = 0;

	/// @brief Throws a `ParsingException` when anything other than whitespace (or, for JSONC, comments)
	/// remains after the root value.
	virtual void VerifyEnd() = 0;

	virtual void ReadKey(std::string_view& key) = 0;

	template <typename T>
	SerializationResult ReadValue(T& value)
	{
		static_assert(!std::is_same_v<compatible_fixed_t<T>, void>);
		compatible_fixed_t<T> temp;
		const auto result = ReadValue(temp);
		if (result == SerializationResult::Value) {
			value = static_cast<T>(temp);
		}
		return result;
	}

	virtual SerializationResult ReadValue(std::nullptr_t&) = 0;
	virtual SerializationResult ReadValue(bool& value) = 0;

	virtual SerializationResult ReadValue(uint8_t& value) = 0;
	virtual SerializationResult ReadValue(uint16_t& value) = 0;
	virtual SerializationResult ReadValue(uint32_t& value) = 0;
	virtual SerializationResult ReadValue(uint64_t& value) = 0;

	virtual SerializationResult ReadValue(char& value) = 0;
	virtual SerializationResult ReadValue(int8_t& value) = 0;
	virtual SerializationResult ReadValue(int16_t& value) = 0;
	virtual SerializationResult ReadValue(int32_t& value) = 0;
	virtual SerializationResult ReadValue(int64_t& value) = 0;

	virtual SerializationResult ReadValue(float& value) = 0;
	virtual SerializationResult ReadValue(double& value) = 0;
	virtual SerializationResult ReadValue(long double& value) = 0;

	virtual SerializationResult ReadValue(std::string_view& value) = 0;
	virtual SerializationResult ReadValue(std::string& value) = 0;

	virtual SerializationResult ReadRawValue(std::string& value) = 0;

	[[nodiscard]] virtual ValueType ReadValueType() = 0;

	virtual void ReadValueSeparator() = 0;

	virtual void SkipValue() = 0;

	virtual SerializationResult OpenArray() = 0;
	virtual bool IsArrayEnd() = 0;
	virtual void CloseArray(bool expectedComma) = 0;

	virtual SerializationResult OpenObject() = 0;
	virtual bool IsObjectEnd() = 0;
	virtual void CloseObject(bool expectedComma) = 0;
};

/**
 * @brief Cold path of `ResolveJsonReadResult()` for a mismatched or overflowing value.
 *
 * Applies `MismatchedTypesPolicy` or `OverflowNumberPolicy` and consumes the token
 * with `SkipValue()` when the configured policy skips it.
 */
inline BITSERIALIZER_NOINLINE SerializationResult ApplyJsonReadPolicy(IJsonReader& reader,
	const SerializationOptions& options,
	SerializationResult result)
{
	if (result == SerializationResult::Mismatch)
	{
		if (options.mismatchedTypesPolicy == MismatchedTypesPolicy::ThrowError) {
			throw SerializationException(SerializationErrorCode::MismatchedTypes,
				"The type of target field does not match the value being loaded");
		}
	}
	else if (result == SerializationResult::Overflow)
	{
		if (options.overflowNumberPolicy == OverflowNumberPolicy::ThrowError) {
			throw SerializationException(SerializationErrorCode::Overflow,
				"The target field range is insufficient for the value being loaded");
		}
	}

	reader.SkipValue();
	return result;
}

/**
 * @brief Applies the configured policies to a JSON reader result.
 *
 * `Absent`, `Value` and `Null` are returned as-is. `Mismatch` and `Overflow` select
 * `MismatchedTypesPolicy` or `OverflowNumberPolicy`. The `ThrowError` policy throws
 * a `SerializationException`; `Skip` consumes the token with `SkipValue()` and returns
 * the original status.
 */
BITSERIALIZER_FORCEINLINE SerializationResult ResolveJsonReadResult(IJsonReader& reader,
	const SerializationOptions& options,
	SerializationResult result)
{
	if (!IsError(result)) {
		return result;
	}
	return ApplyJsonReadPolicy(reader, options, result);
}

//-----------------------------------------------------------------------------
// Json writers
//-----------------------------------------------------------------------------

// Forward declarations
template <ArchiveType TFormat>
class JsonWriteObjectScope;

/**
 * @brief Json scope for writing arrays (sequential values).
 */
template <ArchiveType TFormat>
class JsonWriteArrayScope final : public JsonArchiveTraits<TFormat>, public ArchiveScope<SerializeMode::Save>
{
public:
	JsonWriteArrayScope(IJsonWriter* jsonWriter, SerializationContext& serializationContext) noexcept
		: ArchiveScope<SerializeMode::Save>(serializationContext)
		, mJsonWriter(jsonWriter)
	{ }

	~JsonWriteArrayScope()
	{
		mJsonWriter->EndArray(mIndex);
	}

	template <typename T, std::enable_if_t<std::is_arithmetic_v<T> || std::is_null_pointer_v<T> || std::is_same_v<T, typename JsonArchiveTraits<TFormat>::string_view_type>, int> = 0>
	SerializationResult SerializeValue(T& value)
	{
		if (mIndex)
		{
			mJsonWriter->WriteValueSeparator();
		}
		mJsonWriter->WriteValue(value);
		++mIndex;
		return SerializationResult::Value;
	}

	template <ArchiveType FRaw>
	SerializationResult SerializeValue(RawPayload<std::string, FRaw>& value)
	{
		static_assert(IsRawPayloadCompatible(FRaw, TFormat),
			"BitSerializer. A raw JSONC payload cannot be embedded into a strict JSON document (it may contain comments).");

		if (mIndex)
		{
			mJsonWriter->WriteValueSeparator();
		}
		mJsonWriter->WriteRawValue(value.Get());
		++mIndex;
		return SerializationResult::Value;
	}

	[[nodiscard]] JsonWriteArrayScope<TFormat> OpenArrayScope(size_t)
	{
		if (mIndex)
		{
			mJsonWriter->WriteValueSeparator();
		}
		mJsonWriter->BeginArray();
		++mIndex;
		return {mJsonWriter, GetContext()};
	}

	[[nodiscard]] JsonWriteObjectScope<TFormat> OpenObjectScope(size_t)
	{
		if (mIndex)
		{
			mJsonWriter->WriteValueSeparator();
		}
		mJsonWriter->BeginObject();
		++mIndex;
		return {mJsonWriter, GetContext()};
	}

private:
	IJsonWriter* mJsonWriter;
	size_t mIndex = 0;
};


/**
 * @brief Json scope for writing objects (key-value pairs).
 */
template <ArchiveType TFormat>
class JsonWriteObjectScope final : public JsonArchiveTraits<TFormat>, public ArchiveScope<SerializeMode::Save>
{
public:
	JsonWriteObjectScope(IJsonWriter* jsonWriter, SerializationContext& serializationContext) noexcept
		: ArchiveScope<SerializeMode::Save>(serializationContext)
		, mJsonWriter(jsonWriter)
	{ }

	~JsonWriteObjectScope()
	{
		mJsonWriter->EndObject(mIndex);
	}

	template <typename TKey, typename T, std::enable_if_t<std::is_arithmetic_v<T> || std::is_null_pointer_v<T> || std::is_same_v<T, typename JsonArchiveTraits<TFormat>::string_view_type>, int> = 0>
	SerializationResult SerializeValue(TKey&& key, T& value)
	{
		if (mIndex)
		{
			mJsonWriter->WriteValueSeparator();
		}
		WriteFieldKey(std::forward<TKey>(key));
		mJsonWriter->WriteValue(value);
		++mIndex;
		return SerializationResult::Value;
	}

	template <typename TKey, ArchiveType FRaw>
	SerializationResult SerializeValue(TKey&& key, RawPayload<std::string, FRaw>& value)
	{
		static_assert(IsRawPayloadCompatible(FRaw, TFormat),
			"BitSerializer. A raw JSONC payload cannot be embedded into a strict JSON document (it may contain comments).");

		if (mIndex)
		{
			mJsonWriter->WriteValueSeparator();
		}
		WriteFieldKey(std::forward<TKey>(key));
		mJsonWriter->WriteRawValue(value.Get());
		++mIndex;
		return SerializationResult::Value;
	}

	template <typename TKey>
	[[nodiscard]] JsonWriteArrayScope<TFormat> OpenArrayScope(TKey&& key, size_t)
	{
		if (mIndex)
		{
			mJsonWriter->WriteValueSeparator();
		}
		WriteFieldKey(std::forward<TKey>(key));
		mJsonWriter->BeginArray();
		++mIndex;
		return {mJsonWriter, GetContext()};
	}

	template <typename TKey>
	[[nodiscard]] JsonWriteObjectScope<TFormat> OpenObjectScope(TKey&& key, size_t)
	{
		if (mIndex)
		{
			mJsonWriter->WriteValueSeparator();
		}
		WriteFieldKey(std::forward<TKey>(key));
		mJsonWriter->BeginObject();
		++mIndex;
		return {mJsonWriter, GetContext()};
	}

private:
	/**
	 * @brief Returns `true` when the string literal key contains no characters that require escaping in JSON
	 * (`"`, `\` or a control character). Only JSON rules are checked here, since the key reaches the archive
	 * already bound to this format.
	 */
	template <typename CharT, std::size_t N>
	static BITSERIALIZER_FORCEINLINE constexpr bool IsRawKey(const CharT(&key)[N]) noexcept
	{
		using UCharT = std::make_unsigned_t<std::remove_cv_t<CharT>>;
		for (std::size_t i = 0; i < N - 1; ++i)
		{
			const auto c = key[i];
			if (c == static_cast<CharT>('"') || c == static_cast<CharT>('\\') || static_cast<UCharT>(c) <= static_cast<UCharT>(0x1F)) {
				return false;
			}
		}
		return true;
	}

	/**
	 * @brief Writes an object key.
	 *
	 * When the key is a string literal known at compile time to need no escaping, the runtime escape
	 * scan is skipped by routing through `WriteRawKey()`.
	 */
	template <typename TKey>
	BITSERIALIZER_FORCEINLINE void WriteFieldKey(TKey&& key)
	{
		if constexpr (BitSerializer::Detail::is_char_array_key_v<TKey>)
		{
			if (IsRawKey(key))
			{
				mJsonWriter->WriteRawKey(Convert::ToStringView(key));
				return;
			}
		}
		mJsonWriter->WriteKey(Convert::ToStringView(key));
	}

	IJsonWriter* mJsonWriter;
	size_t mIndex = 0;
};


/**
 * @brief Non-templated base of the Json root scope for writing data.
 *
 * Holds the writer construction so that the format-aware
 * `JsonWriteRootScope<TFormat>` remains a thin wrapper (see `JsonArchiveWith`).
 */
class BITSERIALIZER_API JsonWriteRootScopeBase : public ArchiveScope<SerializeMode::Save>
{
public:
	JsonWriteRootScopeBase(std::string& outputData, SerializationContext& serializationContext);
	JsonWriteRootScopeBase(std::ostream& outputStream, SerializationContext& serializationContext);
	~JsonWriteRootScopeBase();

	JsonWriteRootScopeBase(JsonWriteRootScopeBase&&) = delete;
	JsonWriteRootScopeBase& operator=(JsonWriteRootScopeBase&&) = delete;
	JsonWriteRootScopeBase(const JsonWriteRootScopeBase&) = delete;
	JsonWriteRootScopeBase& operator=(const JsonWriteRootScopeBase&) = delete;

protected:
	IJsonWriter* mJsonWriter = nullptr;
};

/**
 * @brief Json root scope for writing data (can write array or object).
 *
 * @tparam TFormat JSON archive type enabled for writing (see `ArchiveType`).
 */
template <ArchiveType TFormat>
class JsonWriteRootScope final : public JsonArchiveTraits<TFormat>, public JsonWriteRootScopeBase
{
public:
	using JsonWriteRootScopeBase::JsonWriteRootScopeBase;

	/**
	 * @brief Gets the current path in Json.
	 */
	[[nodiscard]] static ArchivePath GetPath() noexcept
	{
		return {};
	}

	template <typename T, std::enable_if_t<std::is_arithmetic_v<T> || std::is_null_pointer_v<T> || std::is_same_v<T, typename JsonArchiveTraits<TFormat>::string_view_type>, int> = 0>
	SerializationResult SerializeValue(T& value)
	{
		mJsonWriter->WriteValue(value);
		return SerializationResult::Value;
	}

	template <ArchiveType FRaw>
	SerializationResult SerializeValue(RawPayload<std::string, FRaw>& value)
	{
		static_assert(IsRawPayloadCompatible(FRaw, TFormat),
			"BitSerializer. A raw JSONC payload cannot be embedded into a strict JSON document (it may contain comments).");

		mJsonWriter->WriteRawValue(value.Get());
		return SerializationResult::Value;
	}

	[[nodiscard]] JsonWriteArrayScope<TFormat> OpenArrayScope(size_t) const
	{
		mJsonWriter->BeginArray();
		return {mJsonWriter, GetContext()};
	}

	[[nodiscard]] JsonWriteObjectScope<TFormat> OpenObjectScope(size_t) const
	{
		mJsonWriter->BeginObject();
		return {mJsonWriter, GetContext()};
	}

	void Finalize() { mJsonWriter->Flush(); }
};


//-----------------------------------------------------------------------------
// Json readers
//-----------------------------------------------------------------------------

// Forward declarations
template <ArchiveType TFormat> class JsonReadObjectScope;


template <ArchiveType TFormat>
class JsonReadScopeBase : public JsonArchiveTraits<TFormat>
{
public:
	JsonReadScopeBase(JsonReadScopeBase* parentScope = nullptr) noexcept
		: mParentScope(parentScope)
	{ }

	JsonReadScopeBase(const JsonReadScopeBase&) = delete;
	JsonReadScopeBase(JsonReadScopeBase&&) noexcept = delete;
	JsonReadScopeBase& operator=(const JsonReadScopeBase&) = delete;
	JsonReadScopeBase& operator=(JsonReadScopeBase&&) noexcept = delete;

	/**
	 * @brief Gets the current path in Json.
	 */
	[[nodiscard]] virtual ArchivePath GetPath() const
	{
		return mParentScope ? mParentScope->GetPathForChild() : ArchivePath{};
	}

	virtual void OnFinishChildScope() {}

protected:
	/**
	 * @brief Gets the path for a child scope.
	 *
	 * Array scopes adjust the last index to the active element without changing
	 * the cursor returned by a direct `GetPath()` call.
	 */
	[[nodiscard]] virtual ArchivePath GetPathForChild() const
	{
		return GetPath();
	}

	~JsonReadScopeBase()
	{
		if (mParentScope) {
			mParentScope->OnFinishChildScope();
		}
	}

private:
	JsonReadScopeBase* mParentScope;
};


/**
 * @brief Json scope for reading arrays (sequential values).
 */
template <ArchiveType TFormat>
class JsonReadArrayScope final : public JsonReadScopeBase<TFormat>, public ArchiveScope<SerializeMode::Load>
{
public:
	JsonReadArrayScope(IJsonReader* jsonReader, SerializationContext& serializationContext, JsonReadScopeBase<TFormat>* parentScope = nullptr) noexcept
		: JsonReadScopeBase<TFormat>(parentScope)
		, ArchiveScope<SerializeMode::Load>(serializationContext)
		, mJsonReader(jsonReader)
	{ }

	template <SerializationResult TResult>
	JsonReadArrayScope(ScopeUnopened<TResult> unopened, SerializationContext& serializationContext) noexcept
		: JsonReadScopeBase<TFormat>(nullptr)
		, ArchiveScope<SerializeMode::Load>(serializationContext, unopened)
		, mJsonReader(nullptr)
	{ }

	~JsonReadArrayScope() noexcept(false)
	{
		if (IsOpened())
		{
			try
			{
				mJsonReader->CloseArray(!!mIndex);
			}
			catch (...)
			{
				if (!GetContext().IsStackUnwinding())
				{
					throw;
				}
			}
		}
	}

	/**
	 * @brief Gets the current path in Json.
	 */
	[[nodiscard]] ArchivePath GetPath() const override
	{
		return BuildPath(mIndex);
	}

	template <typename T, std::enable_if_t<std::is_arithmetic_v<T> || std::is_null_pointer_v<T> || std::is_same_v<T, typename JsonReadScopeBase<TFormat>::string_view_type>, int> = 0>
	SerializationResult SerializeValue(T& value)
	{
		if (mIndex)
		{
			mJsonReader->ReadValueSeparator();
		}

		const auto result = ResolveJsonReadResult(*mJsonReader, GetOptions(), mJsonReader->ReadValue(value));
		// The array slot is consumed even when the value is skipped by the policy,
		// so the next value still has to read its separator.
		++mIndex;
		return result;
	}

	SerializationResult SerializeValue(std::string& value)
	{
		if (mIndex)
		{
			mJsonReader->ReadValueSeparator();
		}

		const auto result = ResolveJsonReadResult(*mJsonReader, GetOptions(), mJsonReader->ReadValue(value));
		++mIndex;
		return result;
	}

	template <ArchiveType FRaw>
	SerializationResult SerializeValue(RawPayload<std::string, FRaw>& value)
	{
		static_assert(IsRawPayloadCompatible(TFormat, FRaw),
			"BitSerializer. A raw payload of the requested format cannot be loaded from the source format.");
		if (mIndex)
		{
			mJsonReader->ReadValueSeparator();
		}

		const auto result = mJsonReader->ReadRawValue(value.Get());
		// The array slot is consumed even when the value is skipped by the policy.
		++mIndex;
		return result;
	}

	/**
	 * @brief Returns the estimated number of items to load (for reserving the size of containers).
	 */
	[[nodiscard]] size_t GetEstimatedSize() const noexcept
	{
		return mIndex;
	}

	/**
	 * @brief Returns `true` when there are no more values to load.
	 */
	[[nodiscard]] bool IsEnd() const
	{
		return mJsonReader->IsArrayEnd();
	}

	[[nodiscard]] JsonReadArrayScope<TFormat> OpenArrayScope(size_t)
	{
		if (mIndex)
		{
			mJsonReader->ReadValueSeparator();
		}

		const auto result = ResolveJsonReadResult(*mJsonReader, GetOptions(), mJsonReader->OpenArray());
		// The array slot is consumed in both cases (on mismatch the value was skipped by the policy).
		++mIndex;
		if (result == SerializationResult::Value) {
			return {mJsonReader, GetContext(), this};
		}
		if (result == SerializationResult::Null) {
			return {ScopeUnopened<SerializationResult::Null>{}, GetContext()};
		}
		return {ScopeUnopened<SerializationResult::Mismatch>{}, GetContext()};
	}

	[[nodiscard]] JsonReadObjectScope<TFormat> OpenObjectScope(size_t)
	{
		if (mIndex)
		{
			mJsonReader->ReadValueSeparator();
		}

		const auto result = ResolveJsonReadResult(*mJsonReader, GetOptions(), mJsonReader->OpenObject());
		// The array slot is consumed in both cases (on mismatch the value was skipped by the policy).
		++mIndex;
		if (result == SerializationResult::Value) {
			return {mJsonReader, GetContext(), this};
		}
		if (result == SerializationResult::Null) {
			return {ScopeUnopened<SerializationResult::Null>{}, GetContext()};
		}
		return {ScopeUnopened<SerializationResult::Mismatch>{}, GetContext()};
	}

protected:
	/**
	 * @brief Gets the path for the child scope of the current array element.
	 */
	[[nodiscard]] ArchivePath GetPathForChild() const override
	{
		return BuildPath(mIndex > 0 ? mIndex - 1 : 0);
	}

private:
	[[nodiscard]] ArchivePath BuildPath(size_t index) const
	{
		ArchivePath path = JsonReadScopeBase<TFormat>::GetPath();
		path.AppendIndex(index);
		return path;
	}

	IJsonReader* mJsonReader;
	size_t mIndex = 0;
};

/**
 * @brief Json scope for reading objects (key-value pairs).
 */
template <ArchiveType TFormat>
class JsonReadObjectScope final : public JsonReadScopeBase<TFormat>, public ArchiveScope<SerializeMode::Load>
{
public:
	JsonReadObjectScope(IJsonReader* jsonReader, SerializationContext& serializationContext, JsonReadScopeBase<TFormat>* parentScope = nullptr) noexcept
		: JsonReadScopeBase<TFormat>(parentScope)
		, ArchiveScope<SerializeMode::Load>(serializationContext)
		, mJsonReader(jsonReader)
		, mStartPos(jsonReader->GetPosition())
	{ }

	template <SerializationResult TResult>
	JsonReadObjectScope(ScopeUnopened<TResult> unopened, SerializationContext& serializationContext) noexcept
		: JsonReadScopeBase<TFormat>(nullptr)
		, ArchiveScope<SerializeMode::Load>(serializationContext, unopened)
		, mJsonReader(nullptr)
		, mStartPos(0)
	{ }

	~JsonReadObjectScope() noexcept(false)
	{
		if (IsOpened())
		{
			try
			{
				if (mHasCurrentKey)
				{
					SkipCurrentKeyValue();
				}
				mJsonReader->CloseObject(!!mIndex);
			}
			catch (...)
			{
				if (!GetContext().IsStackUnwinding())
				{
					throw;
				}
			}
		}
	}

	/**
	 * @brief Gets the current path in Json.
	 *
	 * An empty key that is still pending is appended as a trailing separator.
	 * In a nested path this adds an empty segment.
	 */
	[[nodiscard]] ArchivePath GetPath() const override
	{
		ArchivePath path = JsonReadScopeBase<TFormat>::GetPath();
		if (mHasCurrentKey)
		{
			path.AppendKey(mCurrentKey);
		}
		return path;
	}

	/**
	 * @brief Enumerates all keys in the current object.
	 *
	 * @tparam TCallback Callback function type.
	 * @param fn Callback to invoke for each key.
	 */
	template <typename TCallback>
	void VisitKeys(TCallback&& fn)
	{
		// Rewind to start of object
		if (mStartPos != mJsonReader->GetPosition())
		{
			if (mHasCurrentKey)
			{
				SkipCurrentKeyValue();
			}
			mJsonReader->SetPosition(mStartPos);
			mIndex = 0;
		}

		while (!mJsonReader->IsObjectEnd())
		{
			ReadKey();
			fn(mCurrentKey);

			if (mHasCurrentKey)
			{
				SkipCurrentKeyValue();
			}
		}
	}

	template <typename TKey, typename T, std::enable_if_t<std::is_arithmetic_v<T> || std::is_null_pointer_v<T> || std::is_same_v<T, typename JsonReadScopeBase<TFormat>::string_view_type>, int> = 0>
	SerializationResult SerializeValue(TKey&& key, T& value)
	{
		if (FindValueByKey(std::forward<TKey>(key)))
		{
			++mIndex;
			mCurrentKey = {};
			mHasCurrentKey = false;
			return ResolveJsonReadResult(*mJsonReader, GetOptions(), mJsonReader->ReadValue(value));
		}
		return SerializationResult::Absent;
	}

	template <typename TKey>
	SerializationResult SerializeValue(TKey&& key, std::string& value)
	{
		if (FindValueByKey(std::forward<TKey>(key)))
		{
			++mIndex;
			mCurrentKey = {};
			mHasCurrentKey = false;
			return ResolveJsonReadResult(*mJsonReader, GetOptions(), mJsonReader->ReadValue(value));
		}
		return SerializationResult::Absent;
	}

	template <typename TKey, ArchiveType FRaw>
	SerializationResult SerializeValue(TKey&& key, RawPayload<std::string, FRaw>& value)
	{
		static_assert(IsRawPayloadCompatible(TFormat, FRaw),
			"BitSerializer. A raw payload of the requested format cannot be loaded from the source format.");

		if (FindValueByKey(std::forward<TKey>(key)))
		{
			++mIndex;
			mCurrentKey = {};
			mHasCurrentKey = false;
			return mJsonReader->ReadRawValue(value.Get());
		}
		return SerializationResult::Absent;
	}

	template <typename TKey>
	[[nodiscard]] JsonReadArrayScope<TFormat> OpenArrayScope(TKey&& key, size_t)
	{
		if (FindValueByKey(std::forward<TKey>(key)))
		{
			const auto result = ResolveJsonReadResult(*mJsonReader, GetOptions(), mJsonReader->OpenArray());
			if (result == SerializationResult::Value) {
				return {mJsonReader, GetContext(), this};
			}
			OnFinishChildScope();
			if (result == SerializationResult::Null) {
				return {ScopeUnopened<SerializationResult::Null>{}, GetContext()};
			}
			return {ScopeUnopened<SerializationResult::Mismatch>{}, GetContext()};
		}
		return {ScopeUnopened<SerializationResult::Absent>{}, GetContext()};
	}

	template <typename TKey>
	[[nodiscard]] JsonReadObjectScope<TFormat> OpenObjectScope(TKey&& key, size_t)
	{
		if (FindValueByKey(std::forward<TKey>(key)))
		{
			const auto result = ResolveJsonReadResult(*mJsonReader, GetOptions(), mJsonReader->OpenObject());
			if (result == SerializationResult::Value) {
				return {mJsonReader, GetContext(), this};
			}
			OnFinishChildScope();
			if (result == SerializationResult::Null) {
				return {ScopeUnopened<SerializationResult::Null>{}, GetContext()};
			}
			return {ScopeUnopened<SerializationResult::Mismatch>{}, GetContext()};
		}
		return {ScopeUnopened<SerializationResult::Absent>{}, GetContext()};
	}

	void OnFinishChildScope() override
	{
		mCurrentKey = {};
		mHasCurrentKey = false;
		++mIndex;
	}

private:
	void ReadKey()
	{
		if (mIndex)
		{
			mJsonReader->ReadValueSeparator();
		}
		mJsonReader->ReadKey(mCurrentKey);
		mHasCurrentKey = true;
	}

	/**
	 * @brief Compares the current key with an archive key, keeping string literals as arrays.
	 *
	 * A `char[N]` key is compared through the compile-time-sized overload, which avoids the runtime
	 * length checks; any other key type is converted to `std::string_view` as before.
	 */
	template <typename TKey>
	[[nodiscard]] static bool AreKeysEqual(std::string_view currentKey, TKey&& key) noexcept
	{
		using TKeyType = std::remove_reference_t<TKey>;
		if constexpr (std::is_array_v<TKeyType> &&
			std::is_same_v<std::remove_cv_t<std::remove_extent_t<TKeyType>>, char>)
		{
			return Text::Equal(currentKey, key);
		}
		else
		{
			return Text::Equal(currentKey, Convert::ToStringView(key));
		}
	}

	template <typename TKey>
	bool FindValueByKey(TKey&& key)
	{
		if (mHasCurrentKey)
		{
			if (AreKeysEqual(mCurrentKey, key)) {
				return true;
			}
			SkipCurrentKeyValue();
		}

		// Start finding from the current key/value pair
		const size_t prevIndex = mIndex;
		do
		{
			// If the end is reached, rewind to the start of the object
			if (mJsonReader->IsObjectEnd())
			{
				// When object is empty
				if (prevIndex == 0)
				{
					return false;
				}
				mJsonReader->SetPosition(mStartPos);
				mIndex = 0;
			}

			ReadKey();
			if (AreKeysEqual(mCurrentKey, key)) {
				return true;
			}
			SkipCurrentKeyValue();
		} while (mIndex != prevIndex);
		return false;
	}

	void SkipCurrentKeyValue()
	{
		assert(mHasCurrentKey);
		mCurrentKey = {};
		mHasCurrentKey = false;
		mJsonReader->SkipValue();
		++mIndex;
	}

	IJsonReader* mJsonReader;
	size_t mStartPos;
	size_t mIndex = 0;
	std::string_view mCurrentKey;
	bool mHasCurrentKey = false;
};


/**
 * @brief Json root scope for reading data (can read array or object).
 *
 * @tparam TFormat JSON archive type enabled for reading (see `ArchiveType`).
 */
template <ArchiveType TFormat>
class BITSERIALIZER_API JsonReadRootScope final : public JsonArchiveTraits<TFormat>, public ArchiveScope<SerializeMode::Load>
{
public:
	JsonReadRootScope(std::string_view inputData, SerializationContext& serializationContext);
	JsonReadRootScope(std::istream& inputStream, SerializationContext& serializationContext);
	~JsonReadRootScope();

	/**
	 * @brief Gets the current path in Json.
	 */
	[[nodiscard]] static ArchivePath GetPath() noexcept
	{
		return {};
	}

	template <typename T, std::enable_if_t<std::is_arithmetic_v<T> || std::is_null_pointer_v<T> || std::is_same_v<T, typename JsonArchiveTraits<TFormat>::string_view_type>, int> = 0>
	SerializationResult SerializeValue(T& value) const
	{
		return ResolveJsonReadResult(*mJsonReader, GetOptions(), mJsonReader->ReadValue(value));
	}

	SerializationResult SerializeValue(std::string& value) const
	{
		return ResolveJsonReadResult(*mJsonReader, GetOptions(), mJsonReader->ReadValue(value));
	}

	template <ArchiveType FRaw>
	SerializationResult SerializeValue(RawPayload<std::string, FRaw>& value) const
	{
		static_assert(IsRawPayloadCompatible(TFormat, FRaw),
			"BitSerializer. A raw payload of the requested format cannot be loaded from the source format.");

		return mJsonReader->ReadRawValue(value.Get());
	}

	[[nodiscard]] JsonReadArrayScope<TFormat> OpenArrayScope(size_t) const
	{
		const auto result = ResolveJsonReadResult(*mJsonReader, GetOptions(), mJsonReader->OpenArray());
		if (result == SerializationResult::Value) {
			return {mJsonReader, GetContext()};
		}
		if (result == SerializationResult::Null) {
			return {ScopeUnopened<SerializationResult::Null>{}, GetContext()};
		}
		return {ScopeUnopened<SerializationResult::Mismatch>{}, GetContext()};
	}

	[[nodiscard]] JsonReadObjectScope<TFormat> OpenObjectScope(size_t) const
	{
		const auto result = ResolveJsonReadResult(*mJsonReader, GetOptions(), mJsonReader->OpenObject());
		if (result == SerializationResult::Value) {
			return {mJsonReader, GetContext()};
		}
		if (result == SerializationResult::Null) {
			return {ScopeUnopened<SerializationResult::Null>{}, GetContext()};
		}
		return {ScopeUnopened<SerializationResult::Mismatch>{}, GetContext()};
	}

	void Finalize() { mJsonReader->VerifyEnd(); }

private:
	IJsonReader* mJsonReader = nullptr;
};

}


/**
 * @brief Json archive with a configurable JSON dialect.
 *
 * Supports load/save from:
 * - `std::string`
 * - `std::istream` and `std::ostream`
 *
 * Readers are instantiated per archive type (see `ArchiveType`), so the set of
 * compiled instantiations stays linear even as new formats (e.g. JSON5) are added.
 *
 * @tparam TFormat JSON archive type (e.g. `ArchiveType::Jsonc`).
 */
template <ArchiveType TFormat>
using JsonArchiveWith = ArchiveBase<
	Detail::JsonArchiveTraits<TFormat>,
	Detail::JsonReadRootScope<TFormat>,
	Detail::JsonWriteRootScope<TFormat>>;

/**
 * @brief Strict JSON archive.
 */
using JsonArchive = JsonArchiveWith<ArchiveType::Json>;

/**
 * @brief JSONC archive (JSON with comments and trailing commas).
 *
 * Reading supports `//` line comments, block comments and a single trailing
 * comma before a closing `]` or `}`. Output is written as plain JSON.
 */
using JsoncArchive = JsonArchiveWith<ArchiveType::Jsonc>;

} // namespace BitSerializer::Json
