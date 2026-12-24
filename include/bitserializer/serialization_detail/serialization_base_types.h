/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <cstddef>
#include <type_traits>
#include "bitserializer/serialization_detail/object_traits.h"
#include "bitserializer/serialization_detail/archive_traits.h"
#include "bitserializer/serialization_detail/errors_handling.h"
#include "bitserializer/convert.h"
#include "bitserializer/common/text.h"

namespace BitSerializer
{
	//-----------------------------------------------------------------------------
	// Serialize fundamental types
	//-----------------------------------------------------------------------------
	template <typename TArchive, typename TKey, typename TValue, std::enable_if_t<std::is_fundamental_v<TValue>, int> = 0>
	SerializationResult Serialize(TArchive& archive, TKey&& key, TValue& value)
	{
		constexpr auto hasValueWithKeySupport = can_serialize_value_with_key_v<TArchive, TValue, TKey>;
		static_assert(hasValueWithKeySupport, "BitSerializer. The archive doesn't support serialize fundamental type with key on this level.");

		if constexpr (hasValueWithKeySupport) {
			return archive.SerializeValue(std::forward<TKey>(key), value);
		}
		else {
			return SerializationResult::Mismatch;
		}
	}

	template <typename TArchive, typename TValue, std::enable_if_t<std::is_fundamental_v<TValue>, int> = 0>
	SerializationResult Serialize(TArchive& archive, TValue& value)
	{
		constexpr auto hasValueTypeSupport = can_serialize_value_v<TArchive, TValue>;
		static_assert(hasValueTypeSupport, "BitSerializer. The archive doesn't support serialize fundamental type without key on this level.");

		if constexpr (hasValueTypeSupport) {
			return archive.SerializeValue(value);
		}
		else {
			return SerializationResult::Mismatch;
		}
	}

	//-----------------------------------------------------------------------------
	// Serialize std::byte
	//-----------------------------------------------------------------------------
	template <typename TArchive, typename TKey>
	SerializationResult Serialize(TArchive& archive, TKey&& key, std::byte& value)
	{
		constexpr auto hasValueWithKeySupport = can_serialize_value_with_key_v<TArchive, unsigned char, TKey>;
		static_assert(hasValueWithKeySupport, "BitSerializer. The archive doesn't support serialize `std::byte` with key on this level.");

		if constexpr (hasValueWithKeySupport)
		{
			unsigned char temp;
			if constexpr (TArchive::IsLoading())
			{
				const auto result = archive.SerializeValue(std::forward<TKey>(key), temp);
				if (result == SerializationResult::Value) {
					value = static_cast<std::byte>(temp);
				}
				return result;
			}
			else
			{
				temp = static_cast<unsigned char>(value);
				return archive.SerializeValue(std::forward<TKey>(key), temp);
			}
		}
	}

	template <typename TArchive>
	SerializationResult Serialize(TArchive& archive, std::byte& value)
	{
		constexpr auto hasValueTypeSupport = can_serialize_value_v<TArchive, unsigned char>;
		static_assert(hasValueTypeSupport, "BitSerializer. The archive doesn't support serialize `std::byte` without key on this level.");

		if constexpr (hasValueTypeSupport)
		{
			unsigned char temp;
			if constexpr (TArchive::IsLoading())
			{
				const auto result = archive.SerializeValue(temp);
				if (result == SerializationResult::Value) {
					value = static_cast<std::byte>(temp);
				}
				return result;
			}
			else
			{
				temp = static_cast<unsigned char>(value);
				return archive.SerializeValue(temp);
			}
		}
	}

	//-----------------------------------------------------------------------------
	// Serialize nullptr type
	//-----------------------------------------------------------------------------
	template <typename TArchive, typename TKey>
	SerializationResult Serialize(TArchive& archive, TKey&& key, std::nullptr_t& value)
	{
		constexpr auto hasValueWithKeySupport = can_serialize_value_with_key_v<TArchive, std::nullptr_t, TKey>;
		static_assert(hasValueWithKeySupport, "BitSerializer. The archive doesn't support serialize nullptr type with key on this level.");

		if constexpr (hasValueWithKeySupport) {
			return archive.SerializeValue(std::forward<TKey>(key), value);
		}
		else {
			return SerializationResult::Mismatch;
		}
	}

	template <typename TArchive>
	SerializationResult Serialize(TArchive& archive, std::nullptr_t& value)
	{
		constexpr auto hasValueTypeSupport = can_serialize_value_v<TArchive, std::nullptr_t>;
		static_assert(hasValueTypeSupport, "BitSerializer. The archive doesn't support serialize nullptr type without key on this level.");

		if constexpr (hasValueTypeSupport) {
			return archive.SerializeValue(value);
		}
		else {
			return SerializationResult::Mismatch;
		}
	}

	//------------------------------------------------------------------------------
	// Serialize string types
	//------------------------------------------------------------------------------

	namespace Detail
	{
		/**
		 * @brief Transcodes string according to the specified encoding policy.
		 *
		 * @param[in] sourceString Input string view.
		 * @param[out] targetString Output string view (transcoded).
		 * @param context Serialization context for error handling and buffers.
		 *
		 * @important The output string will be valid until the next call.
		 */
		template <typename TInChar, typename TOutChar>
		void TranscodeStringByPolicy(const std::basic_string_view<TInChar>& sourceString, std::basic_string_view<TOutChar>& targetString, SerializationContext& context)
		{
			auto& valueBuffer = context.GetStringValueBuffer<std::basic_string<TOutChar>>();
			valueBuffer.clear();
			if (Convert::Utf::Transcode(sourceString, valueBuffer, context.GetOptions().utfEncodingErrorPolicy)) {
				targetString = std::basic_string_view<TOutChar>(valueBuffer);
			}
			else {
				throw SerializationException(SerializationErrorCode::UtfEncodingError);
			}
		}

		/**
		 * @brief Serializes a `std::basic_string_view` with a key.
		 *
		 * Handles transcoding between different string types if necessary.
		 *
		 * @param archive   Archive used for serialization.
		 * @param key       The key associated with the value.
		 * @param value     Reference to the string_view being serialized.
		 * @return Serialization status of the operation.
		 *
		 * @important The deserialized value will be valid until the next call.
		 */
		template <class TArchive, typename TKey, typename TSym>
		SerializationResult SerializeString(TArchive& archive, TKey&& key, std::basic_string_view<TSym>& value)
		{
			using archive_string_view = typename TArchive::string_view_type;

			constexpr auto hasKnownStringViewWithKeySupport = can_serialize_value_with_key_v<TArchive, archive_string_view, TKey>;
			constexpr auto hasExactStringViewWithKeySupport = can_serialize_value_with_key_v<TArchive, std::basic_string_view<TSym>, TKey>;
			static_assert(hasExactStringViewWithKeySupport || hasKnownStringViewWithKeySupport,
				"BitSerializer. The archive doesn't support serialize string type with key on this level.");

			if constexpr (hasExactStringViewWithKeySupport)
			{
				return archive.SerializeValue(std::forward<TKey>(key), value);
			}
			else if constexpr (hasKnownStringViewWithKeySupport)
			{
				archive_string_view archiveStringView;
				if constexpr (TArchive::IsLoading())
				{
					const auto result = archive.SerializeValue(std::forward<TKey>(key), archiveStringView);
					if (result == SerializationResult::Value) {
						TranscodeStringByPolicy(archiveStringView, value, archive.GetContext());
					}
					return result;
				}
				else
				{
					TranscodeStringByPolicy(value, archiveStringView, archive.GetContext());
					return archive.SerializeValue(std::forward<TKey>(key), archiveStringView);
				}
			}
		}

		/**
		 * @brief Serializes a `std::basic_string_view` without a key.
		 *
		 * Handles transcoding between different string types if necessary.
		 *
		 * @param archive   Archive used for serialization.
		 * @param value     Reference to the string_view being serialized.
		 * @return Serialization status of the operation.
		 *
		 * @important The deserialized value will be valid until the next call.
		 */
		template <class TArchive, typename TSym>
		SerializationResult SerializeString(TArchive& archive, std::basic_string_view<TSym>& value)
		{
			using archive_string_view = typename TArchive::string_view_type;

			constexpr auto hasExactStringViewSupport = can_serialize_value_v<TArchive, std::basic_string_view<TSym>>;
			constexpr auto hasKnownStringViewSupport = can_serialize_value_v<TArchive, archive_string_view>;
			static_assert(hasExactStringViewSupport || hasKnownStringViewSupport,
				"BitSerializer. The archive doesn't support serialize string type without key on this level.");

			if constexpr (hasExactStringViewSupport)
			{
				return archive.SerializeValue(value);
			}
			else if constexpr (hasKnownStringViewSupport)
			{
				archive_string_view archiveStringView;
				if constexpr (TArchive::IsLoading())
				{
					const auto result = archive.SerializeValue(archiveStringView);
					if (result == SerializationResult::Value) {
						TranscodeStringByPolicy(archiveStringView, value, archive.GetContext());
					}
					return result;
				}
				else
				{
					TranscodeStringByPolicy(value, archiveStringView, archive.GetContext());
					return archive.SerializeValue(archiveStringView);
				}
			}
		}

		/**
		 * @brief Trims a loaded string-like value when `trimStringFields` is enabled.
		 */
		template <typename TArchive, typename TString>
		void TrimStringLikeIfNeeded(TArchive& archive, TString& value)
		{
			if constexpr (TArchive::IsLoading())
			{
				if (archive.GetOptions().trimStringFields)
				{
					using namespace Convert::Detail;
					auto stringView = StringViewOf(value);
					Text::TrimWhitespace(stringView);
					AssignString(value, stringView);
				}
			}
		}
	}

	/**
	 * @brief Serializes a string-like type with a key.
	 *
	 * A string-like type is any type that has `StringViewOf(const T&)` and `AssignString(T&, ...)` functions
	 * (usually generated via `BITSERIALIZER_DECLARE_STRING_TYPE`). The value is serialized as a zero-copy
	 * string view on save and assigned back on load.
	 *
	 * @param archive   Archive used for serialization.
	 * @param key       The key associated with the value.
	 * @param value     Reference to the string-like value being serialized.
	 * @return Serialization status of the operation.
	 */
	template <class TArchive, typename TKey, class TValue, std::enable_if_t<Convert::Detail::is_string_type_v<TValue>, int> = 0>
	SerializationResult Serialize(TArchive& archive, TKey&& key, TValue& value)
	{
		using namespace Convert::Detail;

		// Prefer the archive's direct value overload when it supports this string type
		if constexpr (can_serialize_value_with_key_v<TArchive, TValue, TKey>)
		{
			const auto result = archive.SerializeValue(std::forward<TKey>(key), value);
			if (result == SerializationResult::Value) {
				Detail::TrimStringLikeIfNeeded(archive, value);
			}
			return result;
		}
		else if constexpr (TArchive::IsLoading())
		{
			auto stringView = StringViewOf(value);
			const auto result = Detail::SerializeString(archive, std::forward<TKey>(key), stringView);
			if (result == SerializationResult::Value)
			{
				if (archive.GetOptions().trimStringFields) {
					Text::TrimWhitespace(stringView);
				}
				AssignString(value, stringView);
			}
			return result;
		}
		else
		{
			auto stringView = StringViewOf(value);
			return Detail::SerializeString(archive, std::forward<TKey>(key), stringView);
		}
	}

	/**
	 * @brief Serializes a string-like type without a key.
	 *
	 * A string-like type is any type that has `StringViewOf(const T&)` and `AssignString(T&, ...)` functions
	 * (usually generated via `BITSERIALIZER_DECLARE_STRING_TYPE`). The value is serialized as a zero-copy
	 * string view on save and assigned back on load.
	 *
	 * @param archive   Archive used for serialization.
	 * @param value     Reference to the string-like value being serialized.
	 * @return Serialization status of the operation.
	 */
	template <class TArchive, class TValue, std::enable_if_t<Convert::Detail::is_string_type_v<TValue>, int> = 0>
	SerializationResult Serialize(TArchive& archive, TValue& value)
	{
		using namespace Convert::Detail;

		// Prefer the archive's direct value overload when it supports this string type
		if constexpr (can_serialize_value_v<TArchive, TValue>)
		{
			const auto result = archive.SerializeValue(value);
			if (result == SerializationResult::Value) {
				Detail::TrimStringLikeIfNeeded(archive, value);
			}
			return result;
		}
		else if constexpr (TArchive::IsLoading())
		{
			auto stringView = StringViewOf(value);
			const auto result = Detail::SerializeString(archive, stringView);
			if (result == SerializationResult::Value)
			{
				if (archive.GetOptions().trimStringFields) {
					Text::TrimWhitespace(stringView);
				}
				AssignString(value, stringView);
			}
			return result;
		}
		else
		{
			auto stringView = StringViewOf(value);
			return Detail::SerializeString(archive, stringView);
		}
	}

	/**
	 * @brief Serializes a `std::basic_string_view` with a key (saving only).
	 *
	 * Loading into a string view is not supported because the resulting view may refer to a
	 * temporary archive buffer. Use a string type for deserialization instead.
	 *
	 * @param archive   Archive used for serialization.
	 * @param key       The key associated with the value.
	 * @param value     Reference to the string view being serialized.
	 * @return Serialization status of the operation.
	 */
	template <class TArchive, typename TKey, typename TSym>
	SerializationResult Serialize(TArchive& archive, TKey&& key, std::basic_string_view<TSym>& value)
	{
		static_assert(!TArchive::IsLoading(),
			"BitSerializer. Loading into std::basic_string_view is not supported; use std::basic_string instead.");
		return Detail::SerializeString(archive, std::forward<TKey>(key), value);
	}

	/**
	 * @brief Serializes a `std::basic_string_view` without a key (saving only).
	 *
	 * Loading into a string view is not supported because the resulting view may refer to a
	 * temporary archive buffer. Use a string type for deserialization instead.
	 *
	 * @param archive   Archive used for serialization.
	 * @param value     Reference to the string view being serialized.
	 * @return Serialization status of the operation.
	 */
	template <class TArchive, typename TSym>
	SerializationResult Serialize(TArchive& archive, std::basic_string_view<TSym>& value)
	{
		static_assert(!TArchive::IsLoading(),
			"BitSerializer. Loading into std::basic_string_view is not supported; use std::basic_string instead.");
		return Detail::SerializeString(archive, value);
	}

	//-----------------------------------------------------------------------------
	// Serialize enum types
	//-----------------------------------------------------------------------------
	template <class TArchive, typename TKey, class TValue, std::enable_if_t<std::is_enum_v<TValue>, int> = 0>
	SerializationResult Serialize(TArchive& archive, TKey&& key, TValue& value)
	{
		if constexpr (TArchive::IsLoading())
		{
			std::string_view stringView;
			const auto result = Detail::SerializeString(archive, std::forward<TKey>(key), stringView);
			if (result == SerializationResult::Value) {
				return Detail::ConvertByPolicy(stringView, value, archive.GetOptions().mismatchedTypesPolicy, archive.GetOptions().overflowNumberPolicy);
			}
			return result;
		}
		else
		{
			if (auto metadata = Convert::Detail::EnumRegistry<TValue>::GetEnumMetadata(value))
			{
				std::string_view valueName(metadata->name);
				return Detail::SerializeString(archive, std::forward<TKey>(key), valueName);
			}
			if (Convert::Detail::EnumRegistry<TValue>::IsRegistered())
			{
				throw SerializationException(SerializationErrorCode::UnregisteredEnum,
					"Enum value (" + Convert::ToString(static_cast<std::underlying_type_t<TValue>>(value)) + ") is invalid or not registered");
			}
			throw SerializationException(SerializationErrorCode::UnregisteredEnum);
		}
	}

	template <class TArchive, class TValue, std::enable_if_t<std::is_enum_v<TValue>, int> = 0>
	SerializationResult Serialize(TArchive& archive, TValue& value)
	{
		if constexpr (TArchive::IsLoading())
		{
			std::string_view stringView;
			const auto result = Detail::SerializeString(archive, stringView);
			if (result == SerializationResult::Value) {
				return Detail::ConvertByPolicy(stringView, value, archive.GetOptions().mismatchedTypesPolicy, archive.GetOptions().overflowNumberPolicy);
			}
			return result;
		}
		else
		{
			if (auto metadata = Convert::Detail::EnumRegistry<TValue>::GetEnumMetadata(value))
			{
				std::string_view valueName(metadata->name);
				return Detail::SerializeString(archive, valueName);
			}
			if (Convert::Detail::EnumRegistry<TValue>::IsRegistered())
			{
				throw SerializationException(SerializationErrorCode::UnregisteredEnum,
					"Enum value (" + Convert::ToString(static_cast<std::underlying_type_t<TValue>>(value)) + ") is invalid or not registered");
			}
			throw SerializationException(SerializationErrorCode::UnregisteredEnum);
		}
	}

	/**
	 * @brief Allows serialization of enum types as their underlying integer values.
	 *
	 * Registration via `BITSERIALIZER_REGISTER_ENUM` is not required when using this wrapper.
	 *
	 * Usage example: `archive << KeyValue("EnumValue", EnumAsInteger(enumValue));`
	 */
	template <typename T, std::enable_if_t<std::is_enum_v<T>, int> = 0>
	struct EnumAsInteger
	{
		using value_type = std::underlying_type_t<T>;

		explicit EnumAsInteger(T& inValue) noexcept : value(inValue) {}

		T& value;
	};

	/**
	 * @brief Deprecated compatibility wrapper; use `EnumAsInteger` instead.
	 */
	template <typename T, std::enable_if_t<std::is_enum_v<T>, int> = 0>
	struct [[deprecated("Use EnumAsInteger instead")]] EnumAsBin : EnumAsInteger<T>
	{
		[[deprecated("Use EnumAsInteger instead")]]
		explicit EnumAsBin(T& inValue) noexcept : EnumAsInteger<T>(inValue) {}
	};

	template <class TArchive, typename TKey, class TValue>
	SerializationResult Serialize(TArchive& archive, TKey&& key, EnumAsInteger<TValue> value)
	{
		using TUnderlying = typename EnumAsInteger<TValue>::value_type;
		if constexpr (TArchive::IsSaving())
		{
			TUnderlying underlying = static_cast<TUnderlying>(value.value);
			return Serialize(archive, std::forward<TKey>(key), underlying);
		}
		else
		{
			TUnderlying underlying{};
			const auto result = Serialize(archive, std::forward<TKey>(key), underlying);
			if (result == SerializationResult::Value) {
				value.value = static_cast<TValue>(underlying);
			}
			return result;
		}
	}

	template <class TArchive, class TValue>
	SerializationResult Serialize(TArchive& archive, EnumAsInteger<TValue> value)
	{
		using TUnderlying = typename EnumAsInteger<TValue>::value_type;
		if constexpr (TArchive::IsSaving())
		{
			TUnderlying underlying = static_cast<TUnderlying>(value.value);
			return Serialize(archive, underlying);
		}
		else
		{
			TUnderlying underlying{};
			const auto result = Serialize(archive, underlying);
			if (result == SerializationResult::Value) {
				value.value = static_cast<TValue>(underlying);
			}
			return result;
		}
	}

	//------------------------------------------------------------------------------
	// Serialize classes
	//------------------------------------------------------------------------------
	template <class TArchive, typename TKey, typename TValue, std::enable_if_t<(std::is_class_v<TValue> || std::is_union_v<TValue>) && !Convert::Detail::is_string_type_v<TValue>, int> = 0>
	SerializationResult Serialize(TArchive& archive, TKey&& key, TValue& value)
	{
		constexpr auto hasArchiveBuiltInSerialize = can_serialize_value_with_key_v<TArchive, TValue, TKey>;
		constexpr auto hasSerializeMethod = has_serialize_method_v<TValue>;
		constexpr auto hasGlobalSerializeObject = has_global_serialize_object_v<TValue>;
		constexpr auto hasGlobalSerializeArray = has_global_serialize_array_v<TValue>;

		// If you are trying to serialize one of known STD types, please make sure that you are included
		// required header with implementation (from "bitserializer/types/std/").
		static_assert(hasArchiveBuiltInSerialize || hasSerializeMethod || hasGlobalSerializeObject || hasGlobalSerializeArray,
			"BitSerializer. The class must have defined Serialize() method or one of global functions - SerializeObject() or SerializeArray().");

		if constexpr (hasArchiveBuiltInSerialize || hasSerializeMethod || hasGlobalSerializeObject || hasGlobalSerializeArray)
		{
			static_assert(!(hasGlobalSerializeObject && hasGlobalSerializeArray),
				"BitSerializer. Only one function from SerializeObject() or SerializeArray() should be defined for particular type.");

			// Built-in archive serialization has the highest priority
			if constexpr (hasArchiveBuiltInSerialize)
			{
				return archive.SerializeValue(std::forward<TKey>(key), value);
			}
			// Internal Serialize() method has higher priority than global one
			else if constexpr (hasSerializeMethod)
			{
				constexpr auto hasObjectWithKeySupport = can_serialize_object_with_key_v<TArchive, TKey>;
				static_assert(hasObjectWithKeySupport, "BitSerializer. The archive doesn't support serialize class with key on this level.");

				if constexpr (hasObjectWithKeySupport)
				{
					const size_t mapSize = CountMapObjectFields(archive, value);
					auto objectScope = archive.OpenObjectScope(std::forward<TKey>(key), mapSize);
					if (objectScope) {
						value.Serialize(objectScope);
					}
					return objectScope.GetResult();
				}
			}
			else if constexpr (hasGlobalSerializeObject)
			{
				constexpr auto hasObjectWithKeySupport = can_serialize_object_with_key_v<TArchive, TKey>;
				static_assert(hasObjectWithKeySupport, "BitSerializer. The archive doesn't support serialize class with key on this level.");

				if constexpr (hasObjectWithKeySupport)
				{
					const size_t mapSize = CountMapObjectFields(archive, value);
					auto objectScope = archive.OpenObjectScope(std::forward<TKey>(key), mapSize);
					if (objectScope) {
						SerializeObject(objectScope, value);
					}
					return objectScope.GetResult();
				}
			}
			else if constexpr (hasGlobalSerializeArray)
			{
				constexpr auto hasArrayWithKeySupport = can_serialize_array_with_key_v<TArchive, TKey>;
				constexpr auto hasBinaryWithKeySupport = TArchive::is_binary && can_serialize_binary_with_key_v<TArchive, TKey>;
				constexpr auto isBinaryContainer = is_binary_container<TValue>;
				static_assert(hasArrayWithKeySupport, "BitSerializer. The archive doesn't support serialize array with key on this level.");

				size_t arraySize = 0;
				if constexpr (TArchive::IsSaving())
				{
					constexpr auto hasSize = has_size_v<TValue> || has_global_size_v<TValue>;
					constexpr auto isEnumerable = is_enumerable_v<TValue>;
					static_assert(!TArchive::is_binary || (hasSize || isEnumerable), "BitSerializer. Saving to a binary archive requires a known container size.");

					if constexpr (hasSize || isEnumerable) {
						arraySize = GetContainerSize(value);
					}
				}

				// Try to serialize as binary first. The key is passed as an lvalue here so that it
				// remains intact for the array-scope fallback below.
				if constexpr (hasBinaryWithKeySupport && isBinaryContainer)
				{
					auto binaryScope = archive.OpenBinaryScope(key, arraySize);
					if (binaryScope.GetResult() != SerializationResult::Mismatch)
					{
						if (binaryScope)
						{
							SerializeArray(binaryScope, value);
						}
						return binaryScope.GetResult();
					}
				}
				if constexpr (hasArrayWithKeySupport)
				{
					auto arrayScope = archive.OpenArrayScope(std::forward<TKey>(key), arraySize);
					if (arrayScope) {
						SerializeArray(arrayScope, value);
					}
					return arrayScope.GetResult();
				}
				else
				{
					return SerializationResult::Mismatch;
				}
			}
		}
		else
		{
			return SerializationResult::Mismatch;
		}
	}

	template <class TArchive, class TValue, std::enable_if_t<(std::is_class_v<TValue> || std::is_union_v<TValue>) && !Convert::Detail::is_string_type_v<TValue>, int> = 0>
	SerializationResult Serialize(TArchive& archive, TValue& value)
	{
		constexpr auto hasArchiveBuiltInSerialize = can_serialize_value_v<TArchive, TValue>;
		constexpr auto hasSerializeMethod = has_serialize_method_v<TValue>;
		constexpr auto hasGlobalSerializeObject = has_global_serialize_object_v<TValue>;
		constexpr auto hasGlobalSerializeArray = has_global_serialize_array_v<TValue>;

		// If you are trying to serialize one of known STD types, please make sure that you are included
		// required header with implementation (from "bitserializer/types/std/").
		static_assert(hasArchiveBuiltInSerialize || hasSerializeMethod || hasGlobalSerializeObject || hasGlobalSerializeArray,
			"BitSerializer. The class must have defined Serialize() method or one of global functions - SerializeObject() or SerializeArray().");

		if constexpr (hasArchiveBuiltInSerialize || hasSerializeMethod || hasGlobalSerializeObject || hasGlobalSerializeArray)
		{
			static_assert(!(hasGlobalSerializeObject && hasGlobalSerializeArray),
				"BitSerializer. Only one function from SerializeObject() or SerializeArray() should be defined.");

			// Built-in archive serialization has the highest priority
			if constexpr (hasArchiveBuiltInSerialize)
			{
				return archive.SerializeValue(value);
			}
			// Internal Serialize() method has higher priority than global one
			else if constexpr (hasSerializeMethod)
			{
				constexpr auto hasObjectSupport = can_serialize_object_v<TArchive>;
				static_assert(hasObjectSupport, "BitSerializer. The archive doesn't support serialize class without key on this level.");

				if constexpr (hasObjectSupport)
				{
					const size_t mapSize = CountMapObjectFields(archive, value);
					auto objectScope = archive.OpenObjectScope(mapSize);
					if (objectScope) {
						value.Serialize(objectScope);
					}
					return objectScope.GetResult();
				}
			}
			else if constexpr (hasGlobalSerializeObject)
			{
				constexpr auto hasObjectSupport = can_serialize_object_v<TArchive>;
				static_assert(hasObjectSupport, "BitSerializer. The archive doesn't support serialize class without key on this level.");

				if constexpr (hasObjectSupport)
				{
					const size_t mapSize = CountMapObjectFields(archive, value);
					auto objectScope = archive.OpenObjectScope(mapSize);
					if (objectScope) {
						SerializeObject(objectScope, value);
					}
					return objectScope.GetResult();
				}
			}
			else if constexpr (hasGlobalSerializeArray)
			{
				constexpr auto hasArraySupport = can_serialize_array_v<TArchive>;
				constexpr auto hasBinarySupport = TArchive::is_binary && can_serialize_binary_v<TArchive>;
				constexpr auto isBinaryContainer = is_binary_container<TValue>;
				static_assert(hasArraySupport, "BitSerializer. The archive doesn't support serialize array without key on this level.");

				size_t arraySize = 0;
				if constexpr (TArchive::IsSaving())
				{
					constexpr auto hasSize = has_size_v<TValue> || has_global_size_v<TValue>;
					constexpr auto isEnumerable = is_enumerable_v<TValue>;
					static_assert(!TArchive::is_binary || (hasSize || isEnumerable), "BitSerializer. Saving to a binary archive requires a known container size.");

					if constexpr (hasSize || isEnumerable) {
						arraySize = GetContainerSize(value);
					}
				}

				// Try to serialize as binary first
				if constexpr (hasBinarySupport && isBinaryContainer)
				{
					auto binaryScope = archive.OpenBinaryScope(arraySize);
					if (binaryScope.GetResult() != SerializationResult::Mismatch)
					{
						if (binaryScope)
						{
							SerializeArray(binaryScope, value);
						}
						return binaryScope.GetResult();
					}
				}
				if constexpr (hasArraySupport)
				{
					auto arrayScope = archive.OpenArrayScope(arraySize);
					if (arrayScope) {
						SerializeArray(arrayScope, value);
					}
					return arrayScope.GetResult();
				}
				else
				{
					return SerializationResult::Mismatch;
				}
			}
		}
		else
		{
			return SerializationResult::Mismatch;
		}
	}

	/**
	 * @brief Serializes the base class part of a derived object.
	 *
	 * @param archive   Archive used for serialization.
	 * @param value     Reference to the `BaseObject` wrapper containing the base class instance.
	 * @return Serialization status of the operation.
	 */
	template <typename TArchive, class TBase>
	SerializationResult Serialize(TArchive& archive, BaseObject<TBase>& value)
	{
		constexpr auto isObjectScope = is_object_scope_v<TArchive, typename TArchive::key_type>;
		constexpr auto hasSerializeMethod = has_serialize_method_v<TBase>;
		constexpr auto hasGlobalSerializeObject = has_global_serialize_object_v<TBase>;

		// Usage of the BaseObject<>() helper method is expected in the global SerializeObject() function or in the Serialize() class method.
		static_assert(isObjectScope, "BitSerializer. Incorrect usage of BaseObject, should be as part of class serialization.");

		// Make sure your class supports serialization using internal or global serialize methods.
		static_assert(hasSerializeMethod || hasGlobalSerializeObject,
			"BitSerializer. The class must have defined Serialize() method or global function SerializeObject().");

		if constexpr (isObjectScope && (hasSerializeMethod || hasGlobalSerializeObject))
		{
			// Internal Serialize() method has higher priority than global one
			if constexpr (hasSerializeMethod)
			{
				value.object.Serialize(archive);
				return SerializationResult::Value;
			}
			else
			{
				SerializeObject(archive, value.object);
				return SerializationResult::Value;
			}
		}
		else
		{
			return SerializationResult::Mismatch;
		}
	}

	//-----------------------------------------------------------------------------
	// Serialize C-arrays
	//------------------------------------------------------------------------------

	namespace Detail
	{
		/**
		 * @brief Generic function for serialization arrays with fixed size (like native C-arrays and `std::array`).
		 *
		 * @param arrayScope Archive scope used for array serialization.
		 * @param startIt    Start iterator.
		 * @param endIt      End iterator.
		 * @return `SerializationResult::Value` when serialization succeeded.
		 */
		template<typename TArchive, typename TIterator>
		SerializationResult SerializeFixedSizeArray(TArchive& arrayScope, TIterator startIt, TIterator endIt)
		{
			if constexpr (TArchive::IsLoading())
			{
				auto it = startIt;
				for (; it != endIt && !arrayScope.IsEnd(); ++it)
				{
					Serialize(arrayScope, *it);
				}

				if (it != endIt || !arrayScope.IsEnd())
				{
					throw SerializationException(SerializationErrorCode::OutOfRange,
						"Target array with fixed size does not match the number of loading items");
				}
			}
			else
			{
				for (auto it = startIt; it != endIt; ++it)
				{
					Serialize(arrayScope, *it);
				}
			}
			return SerializationResult::Value;
		}
	}

	template<typename TArchive, typename TKey, typename TValue, size_t ArraySize>
	SerializationResult Serialize(TArchive& archive, TKey&& key, TValue(&cont)[ArraySize])
	{
		constexpr auto hasArrayWithKeySupport = can_serialize_array_with_key_v<TArchive, TKey>;
		constexpr auto hasBinaryWithKeySupport = TArchive::is_binary && can_serialize_binary_with_key_v<TArchive, TKey>;
		constexpr auto isBinaryArray = std::is_same_v<TValue, char> || std::is_same_v<TValue, signed char> || std::is_same_v<TValue, unsigned char>;
		static_assert(hasArrayWithKeySupport, "BitSerializer. The archive doesn't support serialize array with key on this level.");

		// Try to serialize as binary first. The key is passed as an lvalue here so that it
		// remains intact for the array-scope fallback below.
		if constexpr (hasBinaryWithKeySupport && isBinaryArray)
		{
			auto binaryScope = archive.OpenBinaryScope(key, ArraySize);
			if (binaryScope.GetResult() != SerializationResult::Mismatch)
			{
				if (binaryScope) {
					return Detail::SerializeFixedSizeArray(binaryScope, std::begin(cont), std::end(cont));
				}
				return binaryScope.GetResult();
			}
		}
		if constexpr (hasArrayWithKeySupport)
		{
			auto arrayScope = archive.OpenArrayScope(std::forward<TKey>(key), ArraySize);
			if (arrayScope) {
				return Detail::SerializeFixedSizeArray(arrayScope, std::begin(cont), std::end(cont));
			}
			return arrayScope.GetResult();
		}
		else
		{
			return SerializationResult::Mismatch;
		}
	}

	template<typename TArchive, typename TValue, size_t ArraySize>
	SerializationResult Serialize(TArchive& archive, TValue(&cont)[ArraySize])
	{
		constexpr auto hasArraySupport = can_serialize_array_v<TArchive>;
		constexpr auto hasBinarySupport = TArchive::is_binary && can_serialize_binary_v<TArchive>;
		constexpr auto isBinaryArray = std::is_same_v<TValue, char> || std::is_same_v<TValue, signed char> || std::is_same_v<TValue, unsigned char>;
		static_assert(hasArraySupport, "BitSerializer. The archive doesn't support serialize array without key on this level.");

		// Try to serialize as binary first
		if constexpr (hasBinarySupport && isBinaryArray)
		{
			auto binaryScope = archive.OpenBinaryScope(ArraySize);
			if (binaryScope.GetResult() != SerializationResult::Mismatch)
			{
				if (binaryScope) {
					return Detail::SerializeFixedSizeArray(binaryScope, std::begin(cont), std::end(cont));
				}
				return binaryScope.GetResult();
			}
		}
		if constexpr (hasArraySupport)
		{
			auto arrayScope = archive.OpenArrayScope(ArraySize);
			if (arrayScope) {
				return Detail::SerializeFixedSizeArray(arrayScope, std::begin(cont), std::end(cont));
			}
			return arrayScope.GetResult();
		}
		else
		{
			return SerializationResult::Mismatch;
		}
	}

	//-----------------------------------------------------------------------------
	// Serialize constant values (only saving is allowed)
	//-----------------------------------------------------------------------------
	template <typename TArchive, typename TKey, typename TValue>
	SerializationResult Serialize(TArchive& archive, TKey&& key, const TValue& value)
	{
		static_assert(!TArchive::IsLoading(), "BitSerializer. Cannot load into constant object.");
		return Serialize(archive, std::forward<TKey>(key), const_cast<TValue&>(value));
	}

	template <typename TArchive, typename TValue>
	SerializationResult Serialize(TArchive& archive, const TValue& value)
	{
		static_assert(!TArchive::IsLoading(), "BitSerializer. Cannot load into constant object.");
		return Serialize(archive, const_cast<TValue&>(value));
	}
}
