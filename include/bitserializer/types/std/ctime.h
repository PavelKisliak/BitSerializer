/*******************************************************************************
* Copyright (C) 2018-2025 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <ctime>
#include "bitserializer/conversion_detail/convert_chrono.h"
#include "bitserializer/serialization_detail/archive_traits.h"
#include "bitserializer/serialization_detail/bin_timestamp.h"

namespace BitSerializer
{
	/**
	 * @brief A wrapper that holds a reference to a `time_t` value.
	 *
	 * Use this when need to serialize Unix timestamps as ISO datetime.
	 *
	 * @par Example:
	 * @code
	 * time_t now = std::time(nullptr);
	 * archive << KeyValue("Time", TimeRef(now));
	 * @endcode
	 */
	struct TimeRef
	{
		explicit TimeRef(time_t& inTimeRef) noexcept : time(inTimeRef) {}

		time_t& time; ///< Reference to the underlying time value.
	};

	/// @deprecated Use `TimeRef` instead.
	using CTimeRef [[deprecated("Use TimeRef instead")]] = TimeRef;

	namespace Detail
	{
		/**
		 * @brief Safely converts an ISO date string to a `time_t` value.
		 *
		 * Handles invalid input gracefully based on the provided policy.
		 *
		 * @param[in] isoDate ISO 8601 formatted date-time string.
		 * @param[out] time Output reference to store the converted time.
		 * @param[in] options Serialization options controlling behavior on mismatched types.
		 * @return `SerializationResult::Value` if conversion succeeded, `SerializationResult::Mismatch` otherwise.
		 * @throws SerializationException If MismatchedTypesPolicy::ThrowError is set and parsing fails.
		 */
		inline SerializationResult SafeConvertIsoDate(const std::string& isoDate, TimeRef time, const SerializationOptions& options)
		{
			try
			{
				time.time = Convert::To<UnixTime>(isoDate);
				return SerializationResult::Value;
			}
			catch (const std::invalid_argument&)
			{
				if (options.mismatchedTypesPolicy == MismatchedTypesPolicy::ThrowError)
				{
					throw SerializationException(SerializationErrorCode::MismatchedTypes,
						"The value being loaded is not a valid ISO datetime: " + isoDate);
				}
			}
			catch (...) {
				throw SerializationException(SerializationErrorCode::ParsingError, "Unknown error when parsing datetime");
			}
			return SerializationResult::Mismatch;
		}
	}

	/**
	 * @brief Serializes a Unix timestamp (`time_t`) as ISO 8601/UTC string (YYYY-MM-DDThh:mm:ssZ) or binary (if supported by archive).
	 */
	template <typename TArchive, typename TKey>
	SerializationResult Serialize(TArchive& archive, TKey&& key, TimeRef timeRef)
	{
		if constexpr (can_serialize_value_with_key_v<TArchive, Detail::BinTimestamp, TKey>)
		{
			// Serialize as binary timestamp
			if constexpr (TArchive::IsLoading())
			{
				Detail::BinTimestamp timestamp;
				const auto result = archive.SerializeValue(std::forward<TKey>(key), timestamp);
				if (result == SerializationResult::Value)
				{
					// Ignore nanoseconds
					timeRef.time = timestamp.seconds;
				}
				return result;
			}
			else
			{
				Detail::BinTimestamp timestamp(timeRef.time);
				return archive.SerializeValue(std::forward<TKey>(key), timestamp);
			}
		}
		else
		{
			// Serialize as ISO 8601 string
			if constexpr (TArchive::IsLoading())
			{
				std::string isoDate;
				const auto result = Serialize(archive, std::forward<TKey>(key), isoDate);
				if (result == SerializationResult::Value) {
					return Detail::SafeConvertIsoDate(isoDate, timeRef, archive.GetOptions());
				}
				return result;
			}
			else
			{
				std::string isoDate = Convert::ToString(UnixTime(timeRef.time));
				return Serialize(archive, std::forward<TKey>(key), isoDate);
			}
		}
	}

	/**
	 * @brief Serializes a Unix timestamp (`time_t`) as ISO 8601/UTC string (YYYY-MM-DDThh:mm:ssZ) or binary (if supported by archive).
	 */
	template<typename TArchive>
	SerializationResult Serialize(TArchive& archive, TimeRef timeRef)
	{
		if constexpr (can_serialize_value_v<TArchive, Detail::BinTimestamp>)
		{
			// Serialize as binary timestamp
			if constexpr (TArchive::IsLoading())
			{
				Detail::BinTimestamp timestamp;
				const auto result = archive.SerializeValue(timestamp);
				if (result == SerializationResult::Value)
				{
					// Ignore nanoseconds
					timeRef.time = timestamp.seconds;
				}
				return result;
			}
			else
			{
				Detail::BinTimestamp timestamp(timeRef.time);
				return archive.SerializeValue(timestamp);
			}
		}
		else
		{
			// Serialize as ISO 8601 string
			if constexpr (TArchive::IsLoading())
			{
				std::string isoDate;
				const auto result = Serialize(archive, isoDate);
				if (result == SerializationResult::Value) {
					return Detail::SafeConvertIsoDate(isoDate, timeRef, archive.GetOptions());
				}
				return result;
			}
			else
			{
				std::string isoDate = Convert::ToString(UnixTime(timeRef.time));
				return Serialize(archive, isoDate);
			}
		}
	}
}
