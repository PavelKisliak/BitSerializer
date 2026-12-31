/*******************************************************************************
* Copyright (C) 2018-2025 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <cassert>
#include <iosfwd>
#include <type_traits>
#include <variant>
#include "bitserializer/common/text.h"
#include "bitserializer/serialization_detail/archive_base.h"
#include "bitserializer/serialization_detail/errors_handling.h"

// External dependency (RapidJson)
#include "rapidjson/document.h"
#include "rapidjson/encodings.h"
#include "rapidjson/istreamwrapper.h"
#include "rapidjson/ostreamwrapper.h"
#include "rapidjson/prettywriter.h"
#include "rapidjson/stream.h"
#include "rapidjson/writer.h"
#include "rapidjson/error/en.h"

#ifdef GetObject
// See https://github.com/Tencent/rapidjson/issues/1448.
// If windows.h was included earlier, it might have defined a macro named GetObject,
// which conflicts with the GetObject method defined here. This ensures the macro is not applied.
#pragma push_macro("GetObject")
#define RAPIDJSON_WINDOWS_GETOBJECT_WORKAROUND_APPLIED
#undef GetObject
#endif

namespace BitSerializer::Json::RapidJson {
namespace Detail {

template <typename TSym>
using RapidJsonEncoding = typename rapidjson::UTF8<TSym>;

/**
 * @brief JSON archive traits (based on RapidJson).
 */
template <class TEncoding = RapidJsonEncoding<char>>
struct RapidJsonArchiveTraits  // NOLINT(cppcoreguidelines-special-member-functions)
{
	static constexpr ArchiveType archive_type = ArchiveType::Json;
	using key_type = std::basic_string<typename TEncoding::Ch, std::char_traits<typename TEncoding::Ch>>;
	using string_view_type = std::basic_string_view<typename TEncoding::Ch>;
	using supported_key_types = SupportedKeyTypes<const typename TEncoding::Ch*, key_type, string_view_type>;
	using preferred_output_type = std::basic_string<char, std::char_traits<char>>;
	using raw_type = rapidjson::GenericDocument<RapidJsonEncoding<char>>;
	static constexpr char path_separator = '/';
	static constexpr bool is_binary = false;

protected:
	~RapidJsonArchiveTraits() = default;
};

// Forward declarations
template <SerializeMode TMode, class TEncoding, class TAllocator>
class RapidJsonObjectScope;


/**
 * @brief Base class of JSON scope.
 */
template <class TEncoding>
class RapidJsonScopeBase : public RapidJsonArchiveTraits<TEncoding>
{
public:
	using RapidJsonNode = rapidjson::GenericValue<TEncoding>;
	using key_type_view = std::basic_string_view<typename TEncoding::Ch>;
	using string_view_type = typename RapidJsonArchiveTraits<TEncoding>::string_view_type;

	RapidJsonScopeBase(RapidJsonNode* node, RapidJsonScopeBase<TEncoding>* parent = nullptr, key_type_view parentKey = {})
		: mNode(node)
		, mParent(parent)
		, mParentKey(parentKey)
	{ }

	RapidJsonScopeBase(const RapidJsonScopeBase&) = delete;
	RapidJsonScopeBase& operator=(const RapidJsonScopeBase&) = delete;

	/**
	 * @brief Gets the current path in JSON.
	 *
	 * Paths of object members and array elements addressed by active scopes use
	 * RFC 6901 JSON Pointer tokens; a direct array scope call follows the slot cursor.
	 */
	[[nodiscard]] virtual ArchivePath GetPath() const
	{
		ArchivePath path = mParent == nullptr ? ArchivePath{} : mParent->GetPathForChild();
		// Null data marks a scope without a parent key (root or array-element scope).
		if (mParentKey.data() != nullptr)
		{
			path.AppendKey(Convert::ToString(mParentKey));
		}
		return path;
	}

	/**
	 * @brief Normalizes an absent parent key to a non-null empty view.
	 *
	 * A default-constructed `key_type_view` has null `data()` and denotes an absent key.
	 * A real empty key remains distinguishable as a non-null view with zero size.
	 */
	[[nodiscard]] static key_type_view NormalizeParentKey(key_type_view parentKey) noexcept
	{
		if (parentKey.data() == nullptr)
		{
			static constexpr typename key_type_view::value_type emptyKey[1] = {};
			return { emptyKey };
		}
		return parentKey;
	}

protected:
	~RapidJsonScopeBase() = default;
	RapidJsonScopeBase(RapidJsonScopeBase&&) noexcept = default;
	RapidJsonScopeBase& operator=(RapidJsonScopeBase&&) noexcept = default;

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

	template <typename T, std::enable_if_t<std::is_fundamental_v<T>, int> = 0>
	SerializationResult LoadValue(const RapidJsonNode& jsonValue, T& value, const SerializationOptions& serializationOptions)
	{
		// NULL value from the source JSON is excluded from MismatchedTypesPolicy processing
		if (jsonValue.IsNull()) {
			return std::is_null_pointer_v<T> ? SerializationResult::Value : SerializationResult::Null;
		}

		using BitSerializer::Detail::ConvertByPolicy;
		if constexpr (std::is_integral_v<T>)
		{
			if (jsonValue.IsNumber())
			{
				if (jsonValue.IsInt64()) {
					return ConvertByPolicy(jsonValue.GetInt64(), value, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
				}
				if (jsonValue.IsUint64()) {
					return ConvertByPolicy(jsonValue.GetUint64(), value, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
				}
			}
			else if (jsonValue.IsBool())
			{
				return ConvertByPolicy(jsonValue.GetBool(), value, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
		}
		else if constexpr (std::is_floating_point_v<T>)
		{
			if (jsonValue.IsNumber()) {
				return ConvertByPolicy(jsonValue.GetDouble(), value, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
		}

		HandleMismatchedTypesPolicy(serializationOptions.mismatchedTypesPolicy);
		return SerializationResult::Mismatch;
	}

	SerializationResult LoadValue(const RapidJsonNode& jsonValue, string_view_type& value, const SerializationOptions& serializationOptions)
	{
		// NULL value from the source JSON is excluded from MismatchedTypesPolicy processing
		if (jsonValue.IsNull()) {
			return SerializationResult::Null;
		}

		if (!jsonValue.IsString())
		{
			HandleMismatchedTypesPolicy(serializationOptions.mismatchedTypesPolicy);
			return SerializationResult::Mismatch;
		}

		value = string_view_type(jsonValue.GetString(), jsonValue.GetStringLength());
		return SerializationResult::Value;
	}

	static void HandleMismatchedTypesPolicy(MismatchedTypesPolicy mismatchedTypesPolicy)
	{
		if (mismatchedTypesPolicy == MismatchedTypesPolicy::ThrowError)
		{
			throw SerializationException(SerializationErrorCode::MismatchedTypes,
				"The type of target field does not match the value being loaded");
		}
	}

	RapidJsonNode* mNode;
	RapidJsonScopeBase* mParent;
	key_type_view mParentKey;
};


/**
 * @brief JSON scope for serializing arrays (sequential values).
 */
template <SerializeMode TMode, class TEncoding, class TAllocator>
class RapidJsonArrayScope final : public ArchiveScope<TMode>, public RapidJsonScopeBase<TEncoding>
{
public:
	using RapidJsonNode = rapidjson::GenericValue<TEncoding>;
	using iterator = typename RapidJsonNode::ValueIterator;
	using key_type_view = std::basic_string_view<typename TEncoding::Ch>;
	using string_view_type = typename RapidJsonArchiveTraits<TEncoding>::string_view_type;
	using raw_type = typename RapidJsonArchiveTraits<TEncoding>::raw_type;

	RapidJsonArrayScope(RapidJsonNode* node, TAllocator& allocator, SerializationContext& serializationContext, RapidJsonScopeBase<TEncoding>* parent = nullptr, key_type_view parentKey = {})
		: ArchiveScope<TMode>(serializationContext)
		, RapidJsonScopeBase<TEncoding>(node, parent, parentKey)
		, mAllocator(allocator)
		, mValueIt(this->mNode->GetArray().Begin())
	{
		assert(this->mNode->IsArray());
	}

	template <SerializationResult TResult>
	RapidJsonArrayScope(ScopeUnopened<TResult> unopened, TAllocator& allocator, SerializationContext& serializationContext, RapidJsonScopeBase<TEncoding>* parent = nullptr)
		: ArchiveScope<TMode>(serializationContext, unopened)
		, RapidJsonScopeBase<TEncoding>(nullptr, parent)
		, mAllocator(allocator)
		, mValueIt()
	{ }

	/**
	 * @brief Returns the estimated number of items to load (for reserving the size of containers).
	 */
	[[nodiscard]] size_t GetEstimatedSize() const {
		return this->mNode->Size();
	}

	/**
	 * @brief Returns `true` when there are no more values to load.
	 */
	bool IsEnd()
	{
		static_assert(TMode == SerializeMode::Load);
		return mValueIt == this->mNode->GetArray().End();
	}

	/**
	 * @brief Gets the current path in JSON.
	 *
	 * Returns the slot cursor index; child scopes use `GetPathForChild()` to
	 * address the active element as an RFC 6901 JSON Pointer token.
	 */
	[[nodiscard]] ArchivePath GetPath() const override
	{
		return BuildPath(static_cast<size_t>(GetCursorIndex()));
	}

	template <typename T, std::enable_if_t<std::is_arithmetic_v<T> || std::is_null_pointer_v<T>, int> = 0>
	SerializationResult SerializeValue(T& value)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			return this->LoadValue(LoadNextItem(), value, this->GetOptions());
		}
		else
		{
			SaveJsonValue(value);
			return SerializationResult::Value;
		}
	}

	SerializationResult SerializeValue(string_view_type& value)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			return this->LoadValue(LoadNextItem(), value, this->GetOptions());
		}
		else 
		{
			SaveJsonValue(RapidJsonNode(value.data(), static_cast<rapidjson::SizeType>(value.size()), mAllocator));
			return SerializationResult::Value;
		}
	}

	SerializationResult SerializeValue(raw_type& value)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			RapidJsonNode& jsonNode = LoadNextItem();
			value.CopyFrom(jsonNode, value.GetAllocator());
			return SerializationResult::Value;
		}
		else
		{
			SaveJsonValue(RapidJsonNode(value, mAllocator));
			return SerializationResult::Value;
		}
	}

	RapidJsonObjectScope<TMode, TEncoding, TAllocator> OpenObjectScope(size_t)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			auto& jsonValue = LoadNextItem();
			if (jsonValue.IsObject()) {
				return RapidJsonObjectScope<TMode, TEncoding, TAllocator>(&jsonValue, mAllocator, this->GetContext(), this);
			}
			if (jsonValue.IsNull()) {
				return RapidJsonObjectScope<TMode, TEncoding, TAllocator>(ScopeUnopened<SerializationResult::Null>{}, mAllocator, this->GetContext());
			}
			RapidJsonScopeBase<TEncoding>::HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
			return RapidJsonObjectScope<TMode, TEncoding, TAllocator>(ScopeUnopened<SerializationResult::Mismatch>{}, mAllocator, this->GetContext());
		}
		else
		{
			SaveJsonValue(RapidJsonNode(rapidjson::kObjectType));
			auto& lastJsonValue = (*this->mNode)[this->mNode->Size() - 1];
			return RapidJsonObjectScope<TMode, TEncoding, TAllocator>(&lastJsonValue, mAllocator, this->GetContext(), this);
		}
	}

	RapidJsonArrayScope<TMode, TEncoding, TAllocator> OpenArrayScope(size_t arraySize)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			auto& jsonValue = LoadNextItem();
			if (jsonValue.IsArray()) {
				return RapidJsonArrayScope<TMode, TEncoding, TAllocator>(&jsonValue, mAllocator, this->GetContext(), this);
			}
			if (jsonValue.IsNull()) {
				return RapidJsonArrayScope<TMode, TEncoding, TAllocator>(ScopeUnopened<SerializationResult::Null>{}, mAllocator, this->GetContext());
			}
			RapidJsonScopeBase<TEncoding>::HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
			return RapidJsonArrayScope<TMode, TEncoding, TAllocator>(ScopeUnopened<SerializationResult::Mismatch>{}, mAllocator, this->GetContext());
		}
		else
		{
			auto rapidJsonArray = RapidJsonNode(rapidjson::kArrayType);
			if (arraySize) {
				rapidJsonArray.Reserve(static_cast<rapidjson::SizeType>(arraySize), mAllocator);
			}
			SaveJsonValue(std::move(rapidJsonArray));
			auto& lastJsonValue = (*this->mNode)[this->mNode->Size() - 1];
			return RapidJsonArrayScope<TMode, TEncoding, TAllocator>(&lastJsonValue, mAllocator, this->GetContext(), this);
		}
	}

protected:
	/**
	 * @brief Gets the path for the child scope of the current array element.
	 */
	[[nodiscard]] ArchivePath GetPathForChild() const override
	{
		const int64_t cursorIndex = GetCursorIndex();
		return BuildPath(static_cast<size_t>(cursorIndex > 0 ? cursorIndex - 1 : 0));
	}

	[[nodiscard]] int64_t GetCursorIndex() const
	{
		if constexpr (TMode == SerializeMode::Load) {
			return std::distance(this->mNode->Begin(), mValueIt);
		}
		else {
			return this->mNode->GetArray().Size();
		}
	}

	RapidJsonNode& LoadNextItem()
	{
		static_assert(TMode == SerializeMode::Load);
		if (mValueIt != this->mNode->End())
		{
			auto& jsonValue = *mValueIt;
			++mValueIt;
			return jsonValue;
		}
		throw SerializationException(SerializationErrorCode::OutOfRange, "No more items to load");
	}

	template <typename T>
	void SaveJsonValue(T&& value) const
	{
		assert(this->mNode->Size() < this->mNode->Capacity());
		if constexpr (std::is_constructible_v<RapidJsonNode, T>) {
			this->mNode->PushBack(std::forward<T>(value), mAllocator);
		}
		else
		{
			// Some integer types do not have a fixed-size convertible representation
			const auto compatibleValue = static_cast<compatible_fixed_t<T>>(value);
			this->mNode->PushBack(compatibleValue, mAllocator);
		}
	}

	void SaveJsonValue(std::nullptr_t&) const
	{
		assert(this->mNode->Size() < this->mNode->Capacity());
		this->mNode->PushBack(RapidJsonNode(), mAllocator);
	}

	TAllocator& mAllocator;
	iterator mValueIt;

private:
	[[nodiscard]] ArchivePath BuildPath(size_t index) const
	{
		ArchivePath path = RapidJsonScopeBase<TEncoding>::GetPath();
		path.AppendIndex(index);
		return path;
	}
};


/**
 * @brief JSON scope for serializing objects (key-value pairs).
 */
template <SerializeMode TMode, class TEncoding, class TAllocator>
class RapidJsonObjectScope final : public ArchiveScope<TMode>, public RapidJsonScopeBase<TEncoding>
{
public:
	using RapidJsonNode = rapidjson::GenericValue<TEncoding>;
	using key_type = typename RapidJsonArchiveTraits<TEncoding>::key_type;
	using key_type_view = std::basic_string_view<typename TEncoding::Ch>;
	using string_view_type = typename RapidJsonArchiveTraits<TEncoding>::string_view_type;
	using raw_type = typename RapidJsonArchiveTraits<TEncoding>::raw_type;
	using key_raw_ptr = const typename TEncoding::Ch*;

	RapidJsonObjectScope(RapidJsonNode* node, TAllocator& allocator, SerializationContext& serializationContext, RapidJsonScopeBase<TEncoding>* parent = nullptr, key_type_view parentKey = {})
		: ArchiveScope<TMode>(serializationContext)
		, RapidJsonScopeBase<TEncoding>(node, parent, parentKey)
		, mAllocator(allocator)
	{
		assert(this->mNode->IsObject());
	}

	template <SerializationResult TResult>
	RapidJsonObjectScope(ScopeUnopened<TResult> unopened, TAllocator& allocator, SerializationContext& serializationContext, RapidJsonScopeBase<TEncoding>* parent = nullptr)
		: ArchiveScope<TMode>(serializationContext, unopened)
		, RapidJsonScopeBase<TEncoding>(nullptr, parent)
		, mAllocator(allocator)
	{ }

	/**
	 * @brief Enumerates all keys in the current object.
	 *
	 * @tparam TCallback Callback function type.
	 * @param fn Callback to invoke for each key.
	 */
	template <typename TCallback>
	void VisitKeys(TCallback&& fn)
	{
		for (const auto& keyVal : this->mNode->GetObject()) {
			fn(keyVal.name.GetString());
		}
	}

	template <typename TKey, typename T, std::enable_if_t<std::is_arithmetic_v<T> || std::is_null_pointer_v<T>, int> = 0>
	SerializationResult SerializeValue(TKey&& key, T& value)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			auto* jsonValue = this->LoadJsonValue(key);
			return jsonValue == nullptr ? SerializationResult::Absent : this->LoadValue(*jsonValue, value, this->GetOptions());
		}
		else
		{
			if constexpr (std::is_arithmetic_v<T>) {
				if constexpr (std::is_constructible_v<RapidJsonNode, T>) {
					return SaveJsonValue(Convert::ToStringView(key), RapidJsonNode(value));
				}
				else {
					// Some integer types do not have a fixed-size convertible representation
					return SaveJsonValue(Convert::ToStringView(key), RapidJsonNode(static_cast<compatible_fixed_t<T>>(value)));
				}
			}
			else {
				return SaveJsonValue(Convert::ToStringView(key), RapidJsonNode());
			}
		}
	}

	template <typename TKey>
	SerializationResult SerializeValue(TKey&& key, string_view_type& value)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			auto* jsonValue = this->LoadJsonValue(key);
			return jsonValue == nullptr ? SerializationResult::Absent : this->LoadValue(*jsonValue, value, this->GetOptions());
		}
		else {
			return SaveJsonValue(Convert::ToStringView(key), RapidJsonNode(value.data(), static_cast<rapidjson::SizeType>(value.size()), mAllocator));
		}
	}

	template <typename TKey>
	SerializationResult SerializeValue(TKey&& key, raw_type& value)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			auto* jsonValue = this->LoadJsonValue(key);
			if (jsonValue)
			{
				value.CopyFrom(*jsonValue, value.GetAllocator());
				return SerializationResult::Value;	// NOLINT(clang-analyzer-cplusplus.NewDeleteLeaks) - False positive: RapidJSON properly manages memory via RAII
			}
			return SerializationResult::Absent;
		}
		else {
			return SaveJsonValue(Convert::ToStringView(key), RapidJsonNode(value, mAllocator));
		}
	}

	template <typename TKey>
	RapidJsonObjectScope<TMode, TEncoding, TAllocator> OpenObjectScope(TKey&& key, size_t)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			if (auto* jsonValue = LoadJsonValue(key))
			{
				if (jsonValue->IsObject())
				{
					return RapidJsonObjectScope<TMode, TEncoding, TAllocator>(jsonValue, mAllocator, this->GetContext(), this, RapidJsonScopeBase<TEncoding>::NormalizeParentKey(Convert::ToStringView(key)));
				}
				if (jsonValue->IsNull()) {
					return RapidJsonObjectScope<TMode, TEncoding, TAllocator>(ScopeUnopened<SerializationResult::Null>{}, mAllocator, this->GetContext());
				}
				RapidJsonScopeBase<TEncoding>::HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
				return RapidJsonObjectScope<TMode, TEncoding, TAllocator>(ScopeUnopened<SerializationResult::Mismatch>{}, mAllocator, this->GetContext());
			}
			return RapidJsonObjectScope<TMode, TEncoding, TAllocator>(ScopeUnopened<SerializationResult::Absent>{}, mAllocator, this->GetContext());
		}
		else
		{
			SaveJsonValue(Convert::ToStringView(key), RapidJsonNode(rapidjson::kObjectType));
			auto& insertedMember = FindMember(key)->value;
			return RapidJsonObjectScope<TMode, TEncoding, TAllocator>(&insertedMember, mAllocator, this->GetContext(), this, RapidJsonScopeBase<TEncoding>::NormalizeParentKey(Convert::ToStringView(key)));
		}
	}

	template <typename TKey>
	RapidJsonArrayScope<TMode, TEncoding, TAllocator> OpenArrayScope(TKey&& key, size_t arraySize)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			if (auto* jsonValue = LoadJsonValue(key))
			{
				if (jsonValue->IsArray())
				{
					return RapidJsonArrayScope<TMode, TEncoding, TAllocator>(jsonValue, mAllocator, this->GetContext(), this, RapidJsonScopeBase<TEncoding>::NormalizeParentKey(Convert::ToStringView(key)));
				}
				if (jsonValue->IsNull()) {
					return RapidJsonArrayScope<TMode, TEncoding, TAllocator>(ScopeUnopened<SerializationResult::Null>{}, mAllocator, this->GetContext());
				}
				RapidJsonScopeBase<TEncoding>::HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
				return RapidJsonArrayScope<TMode, TEncoding, TAllocator>(ScopeUnopened<SerializationResult::Mismatch>{}, mAllocator, this->GetContext());
			}
			return RapidJsonArrayScope<TMode, TEncoding, TAllocator>(ScopeUnopened<SerializationResult::Absent>{}, mAllocator, this->GetContext());
		}
		else
		{
			auto rapidJsonArray = RapidJsonNode(rapidjson::kArrayType);
			if (arraySize) {
				rapidJsonArray.Reserve(static_cast<rapidjson::SizeType>(arraySize), mAllocator);
			}
			SaveJsonValue(Convert::ToStringView(key), std::move(rapidJsonArray));
			auto& insertedMember = FindMember(key)->value;
			return RapidJsonArrayScope<TMode, TEncoding, TAllocator>(&insertedMember, mAllocator, this->GetContext(), this, RapidJsonScopeBase<TEncoding>::NormalizeParentKey(Convert::ToStringView(key)));
		}
	}

protected:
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
	[[nodiscard]] typename RapidJsonNode::MemberIterator FindMember(TKey&& key) const
	{
		if constexpr (std::is_same_v<typename TEncoding::Ch, char>)
		{
			const auto keyView = Convert::ToStringView(key);
			auto jObject = this->mNode->GetObject();
			for (auto it = jObject.MemberBegin(); it != jObject.MemberEnd(); ++it)
			{
				const auto& name = it->name;
				if (name.GetStringLength() == keyView.size() &&
					AreKeysEqual(std::string_view(name.GetString(), name.GetStringLength()), key)) {
					return it;
				}
			}
			return jObject.MemberEnd();
		}
		else
		{
			const auto keyView = Convert::ToStringView(key);
			return this->mNode->GetObject().FindMember(
				RapidJsonNode(rapidjson::StringRef(keyView.data(), static_cast<rapidjson::SizeType>(keyView.size()))));
		}
	}

	template <typename TKey>
	[[nodiscard]] RapidJsonNode* LoadJsonValue(TKey&& key) const
	{
		auto jObject = this->mNode->GetObject();
		const auto it = FindMember(key);
		return it == jObject.MemberEnd() ? nullptr : &it->value;
	}

	SerializationResult SaveJsonValue(const key_type& key, RapidJsonNode&& jsonValue) const
	{
		// Checks that the object has not already been saved under the same key
		assert(this->mNode->GetObject().FindMember(key.c_str()) == this->mNode->GetObject().MemberEnd());

		auto jsonKey = RapidJsonNode(key.data(), static_cast<rapidjson::SizeType>(key.size()), mAllocator);
		this->mNode->AddMember(std::move(jsonKey), std::move(jsonValue), mAllocator);
		return SerializationResult::Value;
	}

	SerializationResult SaveJsonValue(key_raw_ptr key, RapidJsonNode&& jsonValue) const
	{
		// Checks that the object has not already been saved under the same key
		assert(this->mNode->GetObject().FindMember(key) == this->mNode->GetObject().MemberEnd());

		this->mNode->AddMember(RapidJsonNode(typename RapidJsonNode::StringRefType(key)), std::move(jsonValue), mAllocator);
		return SerializationResult::Value;
	}

	SerializationResult SaveJsonValue(key_type_view key, RapidJsonNode&& jsonValue) const
	{
		// Checks that the object has not already been saved under the same key
		assert(FindMember(key) == this->mNode->GetObject().MemberEnd());

		auto jsonKey = RapidJsonNode(key.data(), static_cast<rapidjson::SizeType>(key.size()), mAllocator);
		this->mNode->AddMember(std::move(jsonKey), std::move(jsonValue), mAllocator);
		return SerializationResult::Value;
	}

private:
	TAllocator& mAllocator;
};


/**
 * @brief JSON root scope for serializing data (can serialize one value, array or object without key).
 */
template <SerializeMode TMode, class TEncoding = RapidJsonEncoding<char>>
class RapidJsonRootScope final : public ArchiveScope<TMode>, public RapidJsonScopeBase<TEncoding>
{
protected:
	using RapidJsonDocument = rapidjson::GenericDocument<TEncoding>;
	using allocator_type = typename RapidJsonDocument::AllocatorType;
	using char_type = typename TEncoding::Ch;
	using raw_type = typename RapidJsonArchiveTraits<TEncoding>::raw_type;

public:
	using string_view_type = typename RapidJsonArchiveTraits<TEncoding>::string_view_type;

	RapidJsonRootScope(const std::string_view& encodedInputStr, SerializationContext& serializationContext)
		: ArchiveScope<TMode>(serializationContext)
		, RapidJsonScopeBase<TEncoding>(&mRootJson)
		, mOutput(nullptr)
	{
		static_assert(TMode == SerializeMode::Load, "BitSerializer. This data type can be used only in 'Load' mode.");
		if (mRootJson.Parse(encodedInputStr.data(), encodedInputStr.length()).HasParseError()) {
			throw ParsingException(rapidjson::GetParseError_En(mRootJson.GetParseError()), 0, mRootJson.GetErrorOffset());
		}
	}

	RapidJsonRootScope(std::string& encodedOutputStr, SerializationContext& serializationContext)
		: ArchiveScope<TMode>(serializationContext)
		, RapidJsonScopeBase<TEncoding>(&mRootJson)
		, mOutput(&encodedOutputStr)
	{
		static_assert(TMode == SerializeMode::Save, "BitSerializer. This data type can be used only in 'Save' mode.");
	}

	RapidJsonRootScope(std::istream& encodedInputStream, SerializationContext& serializationContext)
		: ArchiveScope<TMode>(serializationContext)
		, RapidJsonScopeBase<TEncoding>(&mRootJson)
		, mOutput(nullptr)
	{
		static_assert(TMode == SerializeMode::Load, "BitSerializer. This data type can be used only in 'Load' mode.");
		rapidjson::IStreamWrapper isw(encodedInputStream);
		rapidjson::AutoUTFInputStream<uint32_t, rapidjson::IStreamWrapper> eis(isw);
		if (mRootJson.ParseStream(eis).HasParseError()) {
			throw ParsingException(rapidjson::GetParseError_En(mRootJson.GetParseError()), 0, mRootJson.GetErrorOffset());
		}
	}

	RapidJsonRootScope(std::ostream& outputStream, SerializationContext& serializationContext)
		: ArchiveScope<TMode>(serializationContext)
		, RapidJsonScopeBase<TEncoding>(&mRootJson)
		, mOutput(&outputStream)
	{
		static_assert(TMode == SerializeMode::Save, "BitSerializer. This data type can be used only in 'Save' mode.");
	}

	template <typename T, std::enable_if_t<std::is_arithmetic_v<T> || std::is_null_pointer_v<T>, int> = 0>
	SerializationResult SerializeValue(T& value)
	{
		if constexpr (TMode == SerializeMode::Load) {
			return this->LoadValue(mRootJson, value, this->GetOptions());
		}
		else
		{
			if constexpr (std::is_same_v<T, bool>) {
				mRootJson.SetBool(value);
			}
			else if constexpr (std::is_integral_v<T>)
			{
				if constexpr (std::is_signed_v<T>)
				{
					if constexpr (sizeof(T) == sizeof(int64_t)) {
						mRootJson.SetInt64(value);
					}
					else {
						mRootJson.SetInt(value);
					}
				}
				else
				{
					if constexpr (sizeof(T) == sizeof(uint64_t)) {
						mRootJson.SetUint64(value);
					}
					else {
						mRootJson.SetUint(value);
					}
				}
			}
			else if constexpr (std::is_floating_point_v<T>) {
				mRootJson.SetDouble(value);
			} else {
				mRootJson.SetNull();
			}
			return SerializationResult::Value;
		}
	}

	SerializationResult SerializeValue(string_view_type& value)
	{
		if constexpr (TMode == SerializeMode::Load) {
			return this->LoadValue(mRootJson, value, this->GetOptions());
		}
		else
		{
			mRootJson.SetString(value.data(), static_cast<rapidjson::SizeType>(value.size()), mRootJson.GetAllocator());
			return SerializationResult::Value;	// NOLINT(clang-analyzer-cplusplus.NewDeleteLeaks) - False positive: RapidJSON properly manages memory via RAII
		}
	}

	SerializationResult SerializeValue(raw_type& value)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			value.CopyFrom(mRootJson, value.GetAllocator());
		}
		else {
			mRootJson.CopyFrom(value, mRootJson.GetAllocator());
		}
		return SerializationResult::Value;	// NOLINT(clang-analyzer-cplusplus.NewDeleteLeaks) - False positive: RapidJSON properly manages memory via RAII
	}

	RapidJsonArrayScope<TMode, TEncoding, allocator_type> OpenArrayScope(size_t arraySize)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			if (mRootJson.IsArray())
			{
				return RapidJsonArrayScope<TMode, TEncoding, allocator_type>(&mRootJson, mRootJson.GetAllocator(), this->GetContext());
			}
			if (mRootJson.IsNull()) {
				return RapidJsonArrayScope<TMode, TEncoding, allocator_type>(ScopeUnopened<SerializationResult::Null>{}, mRootJson.GetAllocator(), this->GetContext());
			}
			RapidJsonScopeBase<TEncoding>::HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
			return RapidJsonArrayScope<TMode, TEncoding, allocator_type>(ScopeUnopened<SerializationResult::Mismatch>{}, mRootJson.GetAllocator(), this->GetContext());
		}
		else
		{
			mRootJson.SetArray();
			if (arraySize) {
				mRootJson.Reserve(static_cast<rapidjson::SizeType>(arraySize), mRootJson.GetAllocator());
			}
			return RapidJsonArrayScope<TMode, TEncoding, allocator_type>(&mRootJson, mRootJson.GetAllocator(), this->GetContext());
		}
	}

	RapidJsonObjectScope<TMode, TEncoding, allocator_type> OpenObjectScope(size_t)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			if (mRootJson.IsObject())
			{
				return RapidJsonObjectScope<TMode, TEncoding, allocator_type>(&mRootJson, mRootJson.GetAllocator(), this->GetContext());
			}
			if (mRootJson.IsNull()) {
				return RapidJsonObjectScope<TMode, TEncoding, allocator_type>(ScopeUnopened<SerializationResult::Null>{}, mRootJson.GetAllocator(), this->GetContext());
			}
			RapidJsonScopeBase<TEncoding>::HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
			return RapidJsonObjectScope<TMode, TEncoding, allocator_type>(ScopeUnopened<SerializationResult::Mismatch>{}, mRootJson.GetAllocator(), this->GetContext());
		}
		else
		{
			mRootJson.SetObject();
			return RapidJsonObjectScope<TMode, TEncoding, allocator_type>(&mRootJson, mRootJson.GetAllocator(), this->GetContext());
		}
	}

	void Finalize()
	{
		if constexpr (TMode == SerializeMode::Save)
		{
			std::visit([this](auto&& arg)
			{
				using T = std::decay_t<decltype(arg)>;

				auto& options = this->GetOptions();
				if constexpr (std::is_same_v<T, std::string*>)
				{
					using StringBuffer = rapidjson::GenericStringBuffer<rapidjson::UTF8<>>;
					StringBuffer buffer;
					if (options.formatOptions.enableFormat)
					{
						rapidjson::PrettyWriter<StringBuffer, TEncoding, rapidjson::UTF8<>> writer(buffer);
						writer.SetIndent(options.formatOptions.paddingChar, options.formatOptions.paddingCharNum);
						mRootJson.Accept(writer);
					}
					else
					{
						rapidjson::Writer<StringBuffer, TEncoding, rapidjson::UTF8<>> writer(buffer);
						mRootJson.Accept(writer);
					}
					*arg = buffer.GetString();
				}
				else if constexpr (std::is_same_v<T, std::ostream*>)
				{
					rapidjson::OStreamWrapper osw(*arg);
					using AutoOutputStream = rapidjson::AutoUTFOutputStream<uint32_t, rapidjson::OStreamWrapper>;
					AutoOutputStream eos(osw, ToRapidUtfType(options.streamOptions.encoding), options.streamOptions.writeBom);
					if (options.formatOptions.enableFormat)
					{
						rapidjson::PrettyWriter<AutoOutputStream, TEncoding, rapidjson::AutoUTF<uint32_t>> writer(eos);
						writer.SetIndent(options.formatOptions.paddingChar, options.formatOptions.paddingCharNum);
						mRootJson.Accept(writer);
					}
					else
					{
						rapidjson::Writer<AutoOutputStream, TEncoding, rapidjson::AutoUTF<uint32_t>> writer(eos);
						mRootJson.Accept(writer);
					}
				}
			}, mOutput);
			mOutput = nullptr;
		}
	}

private:
	static rapidjson::UTFType ToRapidUtfType(const Convert::Utf::UtfType utfType)
	{
		switch (utfType)
		{
		case Convert::Utf::UtfType::Utf8:
			return rapidjson::UTFType::kUTF8;
		case Convert::Utf::UtfType::Utf16le:
			return rapidjson::UTFType::kUTF16LE;
		case Convert::Utf::UtfType::Utf16be:
			return rapidjson::UTFType::kUTF16BE;
		case Convert::Utf::UtfType::Utf32le:
			return rapidjson::UTFType::kUTF32LE;
		case Convert::Utf::UtfType::Utf32be:
			return rapidjson::UTFType::kUTF32BE;
		default:
			const auto strEncodingType = Convert::TryTo<std::string>(utfType);
			throw SerializationException(SerializationErrorCode::UnsupportedEncoding,
				"The archive does not support encoding: " +
					(strEncodingType.has_value() ? strEncodingType.value() : std::to_string(static_cast<int>(utfType))));
		}
	}

	RapidJsonDocument mRootJson;
	std::variant<decltype(nullptr), std::string*, std::ostream*> mOutput;
};

}


/**
 * @brief JSON archive based on RapidJson library.
 *
 * Supports load/save from:
 * - `std::string`: UTF-8
 * - `std::istream`, `std::ostream`: UTF-8, UTF-16LE, UTF-16BE, UTF-32LE, UTF-32BE
 *
 * @deprecated Use `BitSerializer::Json::JsonArchive` from `bitserializer/json_archive.h` instead.
 */
#if defined(BITSERIALIZER_DISABLE_RAPIDJSON_DEPRECATION)
#define BITSERIALIZER_RAPIDJSON_DEPRECATED
#else
#define BITSERIALIZER_RAPIDJSON_DEPRECATED [[deprecated("Use BitSerializer::Json::JsonArchive from bitserializer/json_archive.h instead")]]
#endif
using JsonArchive BITSERIALIZER_RAPIDJSON_DEPRECATED = ArchiveBase<
	Detail::RapidJsonArchiveTraits<>,
	Detail::RapidJsonRootScope<SerializeMode::Load>,
	Detail::RapidJsonRootScope<SerializeMode::Save>>;
#undef BITSERIALIZER_RAPIDJSON_DEPRECATED

/**
 * @brief Represents an opaque JSON subtree for efficient pass-through handling.
 *
 * This type captures a JSON subtree as a DOM fragment during deserialization, avoiding conversion to C++ objects.
 * During serialization, the fragment is directly inserted without re-parsing (cannot be used with another archive).
 *
 * @deprecated Use `JsonArchive::raw_type` instead. The free alias is removed in favor of the uniform
 *             per-archive `raw_type` accessor.
 */
using Raw [[deprecated("Use JsonArchive::raw_type instead")]] = JsonArchive::raw_type;

} // namespace BitSerializer::Json::RapidJson

#ifdef RAPIDJSON_WINDOWS_GETOBJECT_WORKAROUND_APPLIED
#pragma pop_macro("GetObject")
#undef RAPIDJSON_WINDOWS_GETOBJECT_WORKAROUND_APPLIED
#endif
