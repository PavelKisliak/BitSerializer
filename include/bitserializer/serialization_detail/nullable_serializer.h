/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <utility>
#include "bitserializer/serialization_detail/archive_base.h"

namespace BitSerializer::Detail
{
	/**
	 * @brief Forwards serialization of a nullable value to its `Serialize()` overload.
	 *
	 * A class member name would hide the `Serialize()` overloads found via ADL.
	 * The wrapper uses a free function.
	 */
	template <class TArchive, class TKey, class TNullable>
	SerializationResult SerializeNullableValue(TArchive& archive, TKey&& key, TNullable& value)
	{
		return Serialize(archive, std::forward<TKey>(key), value);
	}

	/**
	 * @brief Customization point for serializing a nullable value (used by `OmitIfNull`).
	 *
	 * The primary template forwards to `Serialize()` via ADL.
	 * A custom nullable type can provide a `Serialize()` overload in its namespace
	 * or specialize this trait.
	 * Standard nullable types provide specializations next to their serializers
	 * (`types/std/optional.h`, `types/std/memory.h`).
	 *
	 * The serializer returns `Value` when a value was loaded or saved, `Null` for an explicit null,
	 * `Absent` for an omitted value and `Mismatch` or `Overflow` when the value was skipped by a policy.
	 * A non-`Value` load must leave the nullable empty.
	 * The type must provide a const boolean conversion and `operator*` which returns a reference.
	 * The dereference operator must be available for const and non-const values.
	 * Exceptions from these operators propagate to the caller.
	 */
	template <class TNullable, class = void>
	struct NullableSerializer
	{
		template <class TArchive, class TKey>
		static SerializationResult Serialize(TArchive& archive, TKey&& key, TNullable& value)
		{
			return SerializeNullableValue(archive, std::forward<TKey>(key), value);
		}
	};
}
