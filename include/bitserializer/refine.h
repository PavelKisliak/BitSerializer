/*******************************************************************************
* Copyright (C) 2018-2025 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include "bitserializer/common/text.h"
#include "bitserializer/convert.h"
#include "bitserializer/serialization_detail/archive_base.h"
#include "bitserializer/serialization_detail/object_traits.h"
#include "bitserializer/serialization_detail/nullable_traits.h"

namespace BitSerializer::Refine
{
	/**
	 * @brief Provides a fallback value for absent or invalid deserialization data.
	 *
	 * Applies the default value when the value is absent or has a `Mismatch`/`Overflow`
	 * status (for example when skipped by the corresponding policy).
	 * An explicit `null` is preserved and a loaded value is not changed.
	 */
	template <class T>
	class Fallback
	{
	public:
		constexpr explicit Fallback() noexcept = default;

		template <typename... TInitArgs, std::enable_if_t<std::is_constructible_v<T, TInitArgs...>, int> = 0>
		constexpr explicit Fallback(TInitArgs&&... initArgs) noexcept(std::is_nothrow_constructible_v<T, TInitArgs...>)
			: mDefaultValue(std::forward<TInitArgs>(initArgs)...)
		{ }

		template <typename TValue>
		void operator()(TValue& value, SerializationResult result) const
		{
			static_assert(std::is_assignable_v<TValue&, T>, "BitSerializer. The specified fallback value cannot be assigned to the target value.");

			if (result == SerializationResult::Absent || IsError(result)) {
				value = mDefaultValue;
			}
		}

	private:
		T mDefaultValue;
	};

	// Deduction guide for constructing `Fallback` class
	template<class T>
	Fallback(T&&) -> Fallback<std::decay_t<T>>;

	namespace Detail
	{
		/**
		 * @brief Type of the value after unwrapping a nullable wrapper.
		 *
		 * For example, `std::optional<T>` becomes `T`.
		 */
		template <typename T>
		using UnwrappedType = BitSerializer::Detail::nullable_value_t<T>;

		/**
		 * @brief Determines whether a string transformation can be marked as `noexcept`.
		 *
		 * A nullable target can throw when its dereference operator throws.
		 */
		template <typename TString>
		inline constexpr bool is_nothrow_transform_v =
			is_enumerable_v<UnwrappedType<TString>> && BitSerializer::Detail::is_nothrow_nullable_v<TString>;

		/**
		 * @brief Applies a character transformation to a mutable string-like value.
		 *
		 * Enumerable types are transformed in-place. Types registered via
		 * `BITSERIALIZER_DECLARE_STRING_TYPE` are copied into a temporary buffer, transformed,
		 * and assigned back (their view is read-only).
		 */
		template <typename TString, typename TFunc>
		void TransformChars(TString& str, TFunc&& func)
		{
			constexpr auto isEnumerable = is_enumerable_v<TString>;
			constexpr auto isStringLike = Convert::Detail::is_string_type_v<TString>;
			static_assert(isEnumerable || isStringLike,
				"BitSerializer. Target string must support iterators or be registered as a string-like type.");

			if constexpr (isEnumerable)
			{
				for (auto& c : str) {
					func(c);
				}
			}
			else
			{
				using namespace Convert::Detail;
				const auto view = Convert::ToStringView(str);
				using char_type = typename decltype(view)::value_type;
				std::basic_string<char_type> buffer(view);
				for (auto& c : buffer) {
					func(c);
				}
				AssignString(str, std::basic_string_view<char_type>(buffer));
			}
		}
	}

	/**
	 * @brief Trims leading and trailing whitespace from string-like types.
	 */
	class TrimWhitespace
	{
	public:
		template <typename TString>
		void operator()(TString& str, SerializationResult result) const
		{
			constexpr auto isEnumerable = is_enumerable_v<Detail::UnwrappedType<TString>>;
			constexpr auto isStringLike = Convert::Detail::is_string_type_v<Detail::UnwrappedType<TString>>;
			static_assert(isEnumerable || isStringLike,
				"BitSerializer. Target string must support iterators or be registered as a string-like type.");

			if (result != SerializationResult::Value) {
				return;
			}

			auto& actual = BitSerializer::Detail::UnwrapNullable(str);
			if constexpr (isEnumerable) {
				Text::TrimWhitespace(actual);
			}
			else
			{
				using namespace Convert::Detail;
				const auto view = Convert::ToStringView(actual);
				using char_type = typename decltype(view)::value_type;
				std::basic_string<char_type> buffer(view);
				Text::TrimWhitespace(buffer);
				AssignString(actual, std::basic_string_view<char_type>(buffer));
			}
		}
	};

	/**
	 * @brief Converts string to lowercase (ASCII only, leaves other characters unchanged).
	 */
	class ToLowerCase
	{
	public:
		template <typename TString>
		void operator()(TString& str, SerializationResult result) const
			noexcept(Detail::is_nothrow_transform_v<TString>)
		{
			if (result == SerializationResult::Value)
			{
				auto& actual = BitSerializer::Detail::UnwrapNullable(str);
				Detail::TransformChars(actual, [](auto& c)
				{
					c = Text::ToAsciiLower(c);
				});
			}
		}
	};

	/**
	 * @brief Converts string to uppercase (ASCII only, leaves other characters unchanged).
	 */
	class ToUpperCase
	{
	public:
		template <typename TString>
		void operator()(TString& str, SerializationResult result) const
			noexcept(Detail::is_nothrow_transform_v<TString>)
		{
			if (result == SerializationResult::Value)
			{
				auto& actual = BitSerializer::Detail::UnwrapNullable(str);
				Detail::TransformChars(actual, [](auto& c)
				{
					c = Text::ToAsciiUpper(c);
				});
			}
		}
	};

} // namespace BitSerializer::Refine
