/*******************************************************************************
* Copyright (C) 2018-2025 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <chrono>
#include <type_traits>
#include "bitserializer/serialization_detail/archive_traits.h"
#include "bitserializer/serialization_detail/bin_timestamp.h"

namespace BitSerializer
{
	/**
	 * @brief Serializes `std::chrono::time_point` (wall clock types) as ISO 8601 string in format: YYYY-MM-DDThh:mm:ss[.SSS]Z.
	 */
	template <typename TArchive, typename TKey, typename TClock, typename TDuration, std::enable_if_t<!TClock::is_steady, int> = 0>
	SerializationResult Serialize(TArchive& archive, TKey&& key, std::chrono::time_point<TClock, TDuration>& tpValue)
	{
		if constexpr (can_serialize_value_with_key_v<TArchive, Detail::BinTimestamp, TKey>)
		{
			// Serialize as binary timestamp
			Detail::BinTimestamp timestamp;
			if constexpr (TArchive::IsLoading())
			{
				const auto result = archive.SerializeValue(std::forward<TKey>(key), timestamp);
				if (result != SerializationResult::Value) {
					return result;
				}
				return Detail::ConvertByPolicy(timestamp, tpValue, archive.GetOptions().mismatchedTypesPolicy, archive.GetOptions().overflowNumberPolicy);
			}
			else
			{
				const auto result = Detail::ConvertByPolicy(tpValue, timestamp, archive.GetOptions().mismatchedTypesPolicy, archive.GetOptions().overflowNumberPolicy);
				if (result != SerializationResult::Value) {
					return result;
				}
				return archive.SerializeValue(std::forward<TKey>(key), timestamp);
			}
		}
		else
		{
			// Serialize as ISO 8601
			if constexpr (TArchive::IsLoading())
			{
				std::string isoDate;
				const auto result = Serialize(archive, std::forward<TKey>(key), isoDate);
				if (result == SerializationResult::Value) {
					return Detail::ConvertByPolicy(isoDate, tpValue, archive.GetOptions().mismatchedTypesPolicy, archive.GetOptions().overflowNumberPolicy);
				}
				return result;
			}
			else
			{
				std::string isoDate = Convert::ToString(tpValue);
				return Serialize(archive, std::forward<TKey>(key), isoDate);
			}
		}
	}

	/**
	 * @brief Serializes `std::chrono::time_point` (wall clock types) as ISO 8601 string in format: YYYY-MM-DDThh:mm:ss[.SSS]Z.
	 */
	template<typename TArchive, typename TClock, typename TDuration, std::enable_if_t<!TClock::is_steady, int> = 0>
	SerializationResult Serialize(TArchive& archive, std::chrono::time_point<TClock, TDuration>& tpValue)
	{
		if constexpr (can_serialize_value_v<TArchive, Detail::BinTimestamp>)
		{
			// Serialize as binary timestamp
			Detail::BinTimestamp timestamp;
			if constexpr (TArchive::IsLoading())
			{
				const auto result = archive.SerializeValue(timestamp);
				if (result != SerializationResult::Value) {
					return result;
				}
				return Detail::ConvertByPolicy(timestamp, tpValue, archive.GetOptions().mismatchedTypesPolicy, archive.GetOptions().overflowNumberPolicy);
			}
			else
			{
				const auto result = Detail::ConvertByPolicy(tpValue, timestamp, archive.GetOptions().mismatchedTypesPolicy, archive.GetOptions().overflowNumberPolicy);
				if (result != SerializationResult::Value) {
					return result;
				}
				return archive.SerializeValue(timestamp);
			}
		}
		else
		{
			// Serialize as ISO 8601
			if constexpr (TArchive::IsLoading())
			{
				std::string isoDate;
				const auto result = Serialize(archive, isoDate);
				if (result == SerializationResult::Value) {
					return Detail::ConvertByPolicy(isoDate, tpValue, archive.GetOptions().mismatchedTypesPolicy, archive.GetOptions().overflowNumberPolicy);
				}
				return result;
			}
			else
			{
				std::string isoDate = Convert::ToString(tpValue);
				return Serialize(archive, isoDate);
			}
		}
	}

	/**
	 * @brief Serializes `std::chrono::duration` as ISO 8601 string in format: PnWnDTnHnMnS.
	 */
	template <typename TArchive, typename TKey, typename TRep, typename TPeriod>
	SerializationResult Serialize(TArchive& archive, TKey&& key, std::chrono::duration<TRep, TPeriod>& value)
	{
		if constexpr (can_serialize_value_with_key_v<TArchive, Detail::BinTimestamp, TKey>)
		{
			// Serialize as binary timestamp
			Detail::BinTimestamp timestamp;
			if constexpr (TArchive::IsLoading())
			{
				const auto result = archive.SerializeValue(std::forward<TKey>(key), timestamp);
				if (result != SerializationResult::Value) {
					return result;
				}
				return Detail::ConvertByPolicy(timestamp, value, archive.GetOptions().mismatchedTypesPolicy, archive.GetOptions().overflowNumberPolicy);
			}
			else
			{
				const auto result = Detail::ConvertByPolicy(value, timestamp, archive.GetOptions().mismatchedTypesPolicy, archive.GetOptions().overflowNumberPolicy);
				if (result != SerializationResult::Value) {
					return result;
				}
				return archive.SerializeValue(std::forward<TKey>(key), timestamp);
			}
		}
		else
		{
			// Serialize as ISO 8601
			if constexpr (TArchive::IsLoading())
			{
				std::string isoDate;
				const auto result = Serialize(archive, std::forward<TKey>(key), isoDate);
				if (result == SerializationResult::Value) {
					return Detail::ConvertByPolicy(isoDate, value, archive.GetOptions().mismatchedTypesPolicy, archive.GetOptions().overflowNumberPolicy);
				}
				return result;
			}
			else
			{
				std::string isoDate = Convert::ToString(value);
				return Serialize(archive, std::forward<TKey>(key), isoDate);
			}
		}
	}

	/**
	 * @brief Serializes `std::chrono::duration` as ISO 8601 string in format: PnWnDTnHnMnS.
	 */
	template<typename TArchive, typename TRep, typename TPeriod>
	SerializationResult Serialize(TArchive& archive, std::chrono::duration<TRep, TPeriod>& value)
	{
		if constexpr (can_serialize_value_v<TArchive, Detail::BinTimestamp>)
		{
			// Serialize as binary timestamp
			Detail::BinTimestamp timestamp;
			if constexpr (TArchive::IsLoading())
			{
				const auto result = archive.SerializeValue(timestamp);
				if (result != SerializationResult::Value) {
					return result;
				}
				return Detail::ConvertByPolicy(timestamp, value, archive.GetOptions().mismatchedTypesPolicy, archive.GetOptions().overflowNumberPolicy);
			}
			else
			{
				const auto result = Detail::ConvertByPolicy(value, timestamp, archive.GetOptions().mismatchedTypesPolicy, archive.GetOptions().overflowNumberPolicy);
				if (result != SerializationResult::Value) {
					return result;
				}
				return archive.SerializeValue(timestamp);
			}
		}
		else
		{
			// Serialize as ISO 8601
			if constexpr (TArchive::IsLoading())
			{
				std::string isoDate;
				const auto result = Serialize(archive, isoDate);
				if (result == SerializationResult::Value) {
					return Detail::ConvertByPolicy(isoDate, value, archive.GetOptions().mismatchedTypesPolicy, archive.GetOptions().overflowNumberPolicy);
				}
				return result;
			}
			else
			{
				std::string isoDate = Convert::ToString(value);
				return Serialize(archive, isoDate);
			}
		}
	}

#if defined(__cpp_lib_chrono) && __cpp_lib_chrono >= 201907L
	/**
	 * @brief Serializes `std::chrono::year_month_day` as ISO 8601 date string (YYYY-MM-DD).
	 */
	template <typename TArchive, typename TKey>
	SerializationResult Serialize(TArchive& archive, TKey&& key, std::chrono::year_month_day& value)
	{
		if constexpr (TArchive::IsLoading())
		{
			std::string isoDate;
			const auto result = Serialize(archive, std::forward<TKey>(key), isoDate);
			if (result == SerializationResult::Value) {
				return Detail::ConvertByPolicy(isoDate, value, archive.GetOptions().mismatchedTypesPolicy, archive.GetOptions().overflowNumberPolicy);
			}
			return result;
		}
		else
		{
			std::string isoDate = Convert::ToString(value);
			return Serialize(archive, std::forward<TKey>(key), isoDate);
		}
	}

	/**
	 * @brief Serializes `std::chrono::year_month_day` as ISO 8601 date string (YYYY-MM-DD).
	 */
	template <typename TArchive>
	SerializationResult Serialize(TArchive& archive, std::chrono::year_month_day& value)
	{
		if constexpr (TArchive::IsLoading())
		{
			std::string isoDate;
			const auto result = Serialize(archive, isoDate);
			if (result == SerializationResult::Value) {
				return Detail::ConvertByPolicy(isoDate, value, archive.GetOptions().mismatchedTypesPolicy, archive.GetOptions().overflowNumberPolicy);
			}
			return result;
		}
		else
		{
			std::string isoDate = Convert::ToString(value);
			return Serialize(archive, isoDate);
		}
	}

	/**
	 * @brief Serializes `std::chrono::hh_mm_ss` as ISO 8601 time string ([-]hh:mm:ss[.fff]).
	 */
	template <typename TArchive, typename TKey, typename TDuration>
	SerializationResult Serialize(TArchive& archive, TKey&& key, std::chrono::hh_mm_ss<TDuration>& value)
	{
		if constexpr (TArchive::IsLoading())
		{
			std::string isoTime;
			const auto result = Serialize(archive, std::forward<TKey>(key), isoTime);
			if (result == SerializationResult::Value) {
				return Detail::ConvertByPolicy(isoTime, value, archive.GetOptions().mismatchedTypesPolicy, archive.GetOptions().overflowNumberPolicy);
			}
			return result;
		}
		else
		{
			std::string isoTime = Convert::ToString(value);
			return Serialize(archive, std::forward<TKey>(key), isoTime);
		}
	}

	/**
	 * @brief Serializes `std::chrono::hh_mm_ss` as ISO 8601 time string ([-]hh:mm:ss[.fff]).
	 */
	template <typename TArchive, typename TDuration>
	SerializationResult Serialize(TArchive& archive, std::chrono::hh_mm_ss<TDuration>& value)
	{
		if constexpr (TArchive::IsLoading())
		{
			std::string isoTime;
			const auto result = Serialize(archive, isoTime);
			if (result == SerializationResult::Value) {
				return Detail::ConvertByPolicy(isoTime, value, archive.GetOptions().mismatchedTypesPolicy, archive.GetOptions().overflowNumberPolicy);
			}
			return result;
		}
		else
		{
			std::string isoTime = Convert::ToString(value);
			return Serialize(archive, isoTime);
		}
	}
#endif
}
