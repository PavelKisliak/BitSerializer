/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <type_traits>
#include <utility>
#include "bitserializer/serialization_detail/archive_traits.h"
#include "bitserializer/serialization_detail/nullable_serializer.h"
#include "bitserializer/serialization_detail/nullable_traits.h"

namespace BitSerializer
{
	/**
	 * @brief Wrapper which skips an empty nullable field on saving.
	 *
	 * Nullable values are saved as `null` by default:
	 * `std::optional`, `std::unique_ptr`, `std::shared_ptr` and custom optional-like types.
	 * This wrapper is intended for fields of a non-nullable schema.
	 * An empty value must not produce a key at all
	 * (e.g. a non-required field of an OpenAPI model):
	 * @code
	 * archive << KeyValue("email", OmitIfNull(value.email), Validate::Email());
	 * @endcode
	 *
	 * The wrapped type must be a class with an explicit const boolean conversion
	 * and `operator*` which returns a reference.
	 * The dereference operator must be available for const and non-const values.
	 * Exceptions from these operators propagate to the caller.
	 * Its serialization header must be included as usual (for example `types/std/optional.h`);
	 * a custom nullable type can provide a `Serialize()` overload in its namespace.
	 *
	 * On loading the value is deserialized as usual, so an absent key leaves the value empty.
	 *
	 * CSV is a positional format, so an empty value is written as an empty cell.
	 * This keeps the columns aligned.
	 *
	 * @tparam TNullable Type of the wrapped nullable value.
	 */
	template <class TNullable>
	struct OmitIfNull
	{
		static_assert(Detail::is_nullable_v<std::remove_cv_t<std::remove_reference_t<TNullable>>>,
			"BitSerializer. OmitIfNull requires a const boolean conversion and operator* returning a reference.");

		/// Type which validators and refiners receive instead of the wrapper.
		using validation_value_type = TNullable;

		explicit OmitIfNull(TNullable& value) noexcept
			: value(value)
		{ }

		/// Wrapped nullable value.
		TNullable& value;

		/// Returns the wrapped value for validators and refiners.
		TNullable& GetValidationTarget() noexcept
		{
			return value;
		}

		/// Checks whether the wrapped value is empty.
		[[nodiscard]] bool IsEmpty() const
		{
			return !value;
		}
	};

	/**
	 * @brief Serializes a nullable value wrapped with `OmitIfNull`.
	 *
	 * When saving an empty value to a key-value archive, the key is not written at all.
	 *
	 * @return `SerializationResult::Absent` when an empty value is omitted on saving
	 * to a non-CSV archive, otherwise the status returned by the wrapped nullable
	 * serializer (`Value`, `Null`, `Mismatch`, `Overflow` or `Absent`).
	 */
	template <class TArchive, class TKey, class TNullable>
	SerializationResult Serialize(TArchive& archive, TKey&& key, OmitIfNull<TNullable> wrapper)
	{
		if constexpr (TArchive::IsSaving())
		{
			constexpr bool isPositionalFormat = TArchive::archive_type == ArchiveType::Csv;
			if constexpr (!isPositionalFormat)
			{
				if (wrapper.IsEmpty()) {
					return SerializationResult::Absent;
				}
			}
		}

		using TSerializableType = std::remove_cv_t<TNullable>;
		return Detail::NullableSerializer<TSerializableType>::Serialize(
			archive, std::forward<TKey>(key), wrapper.value);
	}
}

namespace BitSerializer::Detail
{
	template <class TNullable>
	struct is_omit_if_null<OmitIfNull<TNullable>> : std::true_type
	{ };
}
