/*******************************************************************************
* Copyright (C) 2018-2025 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <optional>
#include <utility>
#include "bitserializer/serialization_detail/nullable_serializer.h"
#include "bitserializer/serialization_detail/serialization_base_types.h"

namespace BitSerializer
{
	/**
	 * @brief Serializes `std::optional`.
	 */
	template <class TArchive, typename TKey, class TValue>
	SerializationResult Serialize(TArchive& archive, TKey&& key, std::optional<TValue>& optionalValue)
	{
		if constexpr (TArchive::IsLoading())
		{
			if (!optionalValue.has_value()) {
				optionalValue = TValue();
			}
			const auto result = Serialize(archive, std::forward<TKey>(key), optionalValue.value());
			if (result == SerializationResult::Value) {
				return result;
			}
			optionalValue = std::nullopt;
			return result;
		}
		else
		{
			if (optionalValue.has_value()) {
				return Serialize(archive, std::forward<TKey>(key), optionalValue.value());
			}

			std::nullptr_t value = nullptr;
			return Serialize(archive, std::forward<TKey>(key), value);
		}
	}

	template<typename TArchive, typename TValue>
	SerializationResult Serialize(TArchive& archive, std::optional<TValue>& optionalValue)
	{
		if constexpr (TArchive::IsLoading())
		{
			if (!optionalValue.has_value()) {
				optionalValue = TValue();
			}
			const auto result = Serialize(archive, optionalValue.value());
			if (result == SerializationResult::Value) {
				return result;
			}
			optionalValue = std::nullopt;
			return result;
		}
		else
		{
			if (optionalValue.has_value()) {
				return Serialize(archive, optionalValue.value());
			}

			std::nullptr_t value = nullptr;
			return Serialize(archive, value);
		}
	}
}

namespace BitSerializer::Detail
{
	template <typename TValue>
	struct NullableSerializer<std::optional<TValue>>
	{
		template <class TArchive, class TKey>
		static SerializationResult Serialize(TArchive& archive, TKey&& key, std::optional<TValue>& value)
		{
			return BitSerializer::Serialize(archive, std::forward<TKey>(key), value);
		}
	};
}
