/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include "bitserializer/serialization_detail/archive_base.h"

namespace BitSerializer::Detail
{
	/**
	 * @brief Checks whether a type implements a validator for the specified value type.
	 */
	template <typename TValidator, typename TValue>
	struct is_validator
	{
	private:
		template <typename T>
		static std::enable_if_t<std::is_same_v<std::optional<std::string>,
			decltype(std::declval<const T>()(std::declval<const TValue&>(), std::declval<SerializationResult>()))>, std::true_type> test(int);

		template <typename>
		static std::false_type test(...);

	public:
		using type = decltype(test<TValidator>(0));
		enum { value = type::value };
	};

	template <typename TValidator, typename TValue>
	constexpr bool is_validator_v = is_validator<TValidator, TValue>::value;

	/**
	 * @brief Checks whether a type implements a refiner for the specified value type.
	 */
	template <typename TRefiner, typename TValue>
	struct is_refiner
	{
	private:
		template <typename T>
		static std::enable_if_t<std::is_same_v<void, decltype(std::declval<const T>()(std::declval<TValue&>(), std::declval<SerializationResult>()))>, std::true_type> test(int);

		template <typename>
		static std::false_type test(...);

	public:
		using type = decltype(test<TRefiner>(0));
		enum { value = type::value };
	};

	template <typename TRefiner, typename TValue>
	constexpr bool is_refiner_v = is_refiner<TRefiner, TValue>::value;

	/**
	 * @brief Resolves the type which should be passed to validators and refiners.
	 *
	 * By default the value type is used unchanged.
	 * A wrapper can expose its target type with the `validation_value_type` alias.
	 * For example, `OmitIfNull` resolves to the wrapped nullable value.
	 */
	template <class T, class = void>
	struct validation_value
	{
		using type = T;
	};

	template <class T>
	struct validation_value<T, std::void_t<typename T::validation_value_type>>
	{
		using type = typename T::validation_value_type;
	};

	/**
	 * @brief Determines whether a value provides a custom target for validators and refiners.
	 */
	template <class T, class = void>
	struct has_validation_target : std::false_type { };

	template <class T>
	struct has_validation_target<T, std::void_t<decltype(std::declval<T&>().GetValidationTarget())>> : std::true_type { };

	template <class T>
	inline constexpr bool has_validation_target_v = has_validation_target<T>::value;

	/**
	 * @brief Returns the value which validators and refiners should see.
	 *
	 * Wrappers (e.g. `OmitIfNull`) return the wrapped value.
	 * Other values are forwarded unchanged.
	 */
	template <class T>
	decltype(auto) GetValidationTarget(T&& value)
	{
		if constexpr (has_validation_target_v<std::remove_cv_t<std::remove_reference_t<T>>>) {
			return std::forward<T>(value).GetValidationTarget();
		}
		else {
			return std::forward<T>(value);
		}
	}
}
