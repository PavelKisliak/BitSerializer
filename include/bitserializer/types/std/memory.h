/*******************************************************************************
* Copyright (C) 2018-2025 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <memory>
#include <utility>
#include "bitserializer/serialization_detail/nullable_serializer.h"
#include "bitserializer/serialization_detail/serialization_base_types.h"

namespace BitSerializer
{
	/**
	 * @brief Serializes `std::unique_ptr`.
	 */
	template <class TArchive, typename TKey, class TValue>
	SerializationResult Serialize(TArchive& archive, TKey&& key, std::unique_ptr<TValue>& ptr)
	{
		if constexpr (TArchive::IsLoading())
		{
			if (!ptr) {
				ptr = std::make_unique<TValue>();
			}
			const auto result = Serialize(archive, std::forward<TKey>(key), *ptr);
			if (result == SerializationResult::Value) {
				return result;
			}
			ptr.reset();
			return result;
		}
		else
		{
			if (ptr) {
				return Serialize(archive, std::forward<TKey>(key), *ptr);
			}

			std::nullptr_t nullValue = nullptr;
			return Serialize(archive, std::forward<TKey>(key), nullValue);
		}
	}

	template<typename TArchive, typename TValue>
	SerializationResult Serialize(TArchive& archive, std::unique_ptr<TValue>& ptr)
	{
		if constexpr (TArchive::IsLoading())
		{
			if (!ptr) {
				ptr = std::make_unique<TValue>();
			}
			const auto result = Serialize(archive, *ptr);
			if (result == SerializationResult::Value) {
				return result;
			}
			ptr.reset();
			return result;
		}
		else
		{
			if (ptr) {
				return Serialize(archive, *ptr);
			}

			std::nullptr_t nullValue = nullptr;
			return Serialize(archive, nullValue);
		}
	}

	/**
	 * @brief Serializes `std::shared_ptr`.
	 */
	template <class TArchive, typename TKey, class TValue>
	SerializationResult Serialize(TArchive& archive, TKey&& key, std::shared_ptr<TValue>& ptr)
	{
		if constexpr (TArchive::IsLoading())
		{
			if (!ptr) {
				ptr = std::make_shared<TValue>();
			}
			const auto result = Serialize(archive, std::forward<TKey>(key), *ptr);
			if (result == SerializationResult::Value) {
				return result;
			}
			ptr.reset();
			return result;
		}
		else
		{
			if (ptr) {
				return Serialize(archive, std::forward<TKey>(key), *ptr);
			}

			std::nullptr_t nullValue = nullptr;
			return Serialize(archive, std::forward<TKey>(key), nullValue);
		}
	}

	template<typename TArchive, typename TValue>
	SerializationResult Serialize(TArchive& archive, std::shared_ptr<TValue>& ptr)
	{
		if constexpr (TArchive::IsLoading())
		{
			if (!ptr) {
				ptr = std::make_shared<TValue>();
			}
			const auto result = Serialize(archive, *ptr);
			if (result == SerializationResult::Value) {
				return result;
			}
			ptr.reset();
			return result;
		}
		else
		{
			if (ptr) {
				return Serialize(archive, *ptr);
			}

			std::nullptr_t nullValue = nullptr;
			return Serialize(archive, nullValue);
		}
	}
}

namespace BitSerializer::Detail
{
	template <typename TValue, typename TDeleter>
	struct NullableSerializer<std::unique_ptr<TValue, TDeleter>>
	{
		static_assert(std::is_same_v<TDeleter, std::default_delete<TValue>>,
			"BitSerializer. OmitIfNull supports std::unique_ptr with the default deleter only.");

		template <class TArchive, class TKey>
		static SerializationResult Serialize(TArchive& archive, TKey&& key, std::unique_ptr<TValue, TDeleter>& value)
		{
			return BitSerializer::Serialize(archive, std::forward<TKey>(key), value);
		}
	};

	template <typename TValue>
	struct NullableSerializer<std::shared_ptr<TValue>>
	{
		template <class TArchive, class TKey>
		static SerializationResult Serialize(TArchive& archive, TKey&& key, std::shared_ptr<TValue>& value)
		{
			return BitSerializer::Serialize(archive, std::forward<TKey>(key), value);
		}
	};
}
