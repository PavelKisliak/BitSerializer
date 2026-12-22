/*******************************************************************************
* Copyright (C) 2018-2025 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include "bitserializer/conversion_detail/convert_filesystem.h"
#include "bitserializer/serialization_detail/archive_base.h"

namespace BitSerializer
{
	/**
	 * @brief Serializes `std::filesystem::path` as string value.
	 */
	template <class TArchive, typename TKey>
	SerializationResult Serialize(TArchive& archive, TKey&& key, std::filesystem::path& value)
	{
		std::string strPath;
		if constexpr (TArchive::IsLoading())
		{
			const auto result = Serialize(archive, std::forward<TKey>(key), strPath);
			if (result == SerializationResult::Value) {
				Convert::Detail::To(std::string_view(strPath), value);
			}
			return result;
		}
		else
		{
			Convert::Detail::To(value, strPath);
			return Serialize(archive, std::forward<TKey>(key), strPath);
		}
	}

	template<typename TArchive>
	SerializationResult Serialize(TArchive& archive, std::filesystem::path& value)
	{
		std::string strPath;
		if constexpr (TArchive::IsLoading())
		{
			const auto result = Serialize(archive, strPath);
			if (result == SerializationResult::Value) {
				Convert::Detail::To(std::string_view(strPath), value);
			}
			return result;
		}
		else
		{
			Convert::Detail::To(value, strPath);
			return Serialize(archive, strPath);
		}
	}
}
