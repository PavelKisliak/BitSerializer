/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <type_traits>
#include <utility>

namespace BitSerializer::Detail
{
	/**
	 * @brief Determines whether a type is a nullable value.
	 *
	 * A nullable type is a class with an explicit const boolean conversion
	 * and `operator*` which returns a reference.
	 * The dereference operator must be available for const and non-const values.
	 * Examples: `std::optional<T>`, `std::unique_ptr<T>` or `std::shared_ptr<T>`.
	 * Raw pointers are excluded (ownership semantics are undefined for them).
	 * The operators are not required to be `noexcept`; exceptions propagate to the caller.
	 */
	template <class T, class = void>
	struct is_nullable : std::false_type { };

	template <class T>
	struct is_nullable<T, std::void_t<
		decltype(static_cast<bool>(std::declval<const T&>())),
		decltype(*std::declval<T&>()),
		decltype(*std::declval<const T&>())>> : std::bool_constant<
			std::is_class_v<T> &&
			std::is_reference_v<decltype(*std::declval<T&>())> &&
			std::is_reference_v<decltype(*std::declval<const T&>())>>
	{ };

	template <class T>
	inline constexpr bool is_nullable_v = is_nullable<std::remove_cv_t<std::remove_reference_t<T>>>::value;

	/**
	 * @brief Determines whether dereferencing a nullable type cannot throw.
	 *
	 * Non-nullable types are returned unchanged, so they are considered nothrow.
	 */
	template <class T, class = void>
	struct is_nothrow_nullable : std::true_type { };

	template <class T>
	struct is_nothrow_nullable<T, std::enable_if_t<is_nullable_v<T>>>
		: std::bool_constant<noexcept(*std::declval<T&>())>
	{ };

	template <class T>
	inline constexpr bool is_nothrow_nullable_v = is_nothrow_nullable<std::remove_cv_t<std::remove_reference_t<T>>>::value;

	/**
	 * @brief Determines whether a value is wrapped with `OmitIfNull`.
	 *
	 * The trait is specialized in the header with the wrapper definition.
	 * Headers which only count object fields can detect the wrapper without including it.
	 */
	template <class T>
	struct is_omit_if_null : std::false_type { };

	template <class T>
	inline constexpr bool is_omit_if_null_v = is_omit_if_null<T>::value;

	/**
	 * @brief Extracts the stored type from a nullable type (or keeps the type unchanged).
	 *
	 * For example, `nullable_value_t<std::optional<int>>` is `int`.
	 */
	template <class T, class = void>
	struct nullable_value
	{
		using type = std::remove_cv_t<std::remove_reference_t<T>>;
	};

	template <class T>
	struct nullable_value<T, std::enable_if_t<is_nullable_v<T>>>
	{
		using type = std::remove_cv_t<std::remove_reference_t<decltype(*std::declval<T&>())>>;
	};

	template <class T>
	using nullable_value_t = typename nullable_value<std::remove_cv_t<std::remove_reference_t<T>>>::type;

	/**
	 * @brief Returns the value stored in a nullable type, or the value itself for non-nullable types.
	 *
	 * The nullable branch must be used only when the value is not empty.
	 * Exceptions from the nullable operators propagate to the caller.
	 */
	template <class T>
	decltype(auto) UnwrapNullable(T&& value)
	{
		if constexpr (is_nullable_v<std::remove_cv_t<std::remove_reference_t<T>>>) {
			return *std::forward<T>(value); // NOLINT(bugprone-unchecked-optional-access) - The caller checked the value.
		}
		else {
			return std::forward<T>(value);
		}
	}
}
