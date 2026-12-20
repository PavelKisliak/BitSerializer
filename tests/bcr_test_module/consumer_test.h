/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <string>
#include <vector>

#include <bitserializer/bit_serializer.h>
#include <bitserializer/types/std/vector.h>

namespace BcrTest
{

	struct Record
	{
		int id = 0;
		std::string name;

		bool operator==(const Record& other) const
		{
			return id == other.id && name == other.name;
		}

		template <class TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("id", id);
			archive << BitSerializer::KeyValue("name", name);
		}
	};

	template <class TArchive>
	int RoundTripArray()
	{
		const std::vector<Record> source{{1, "one"}, {2, "two"}};
		std::string data;
		BitSerializer::SaveObject<TArchive>(source, data);

		std::vector<Record> target;
		BitSerializer::LoadObject<TArchive>(target, data);
		return target == source ? 0 : 1;
	}

}
