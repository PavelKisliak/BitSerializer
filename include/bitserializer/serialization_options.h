/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <cstdint>
#include <string_view>
#include "bitserializer/conversion_detail/convert_utf.h"

namespace BitSerializer
{
	/**
	 * @brief Configuration options for text formatting in output archives.
	 *
	 * These settings control how structured data is formatted when serializing into human-readable formats,
	 * such as JSON or XML. Some options may be ignored depending on the archive format being used.
	 */
	struct FormatOptions
	{
		/**
		 * @brief Enables pretty-printing (indentation and line breaks) for the output archive.
		 */
		bool enableFormat = false;

		/**
		 * @brief Character used to pad each indentation level; must be whitespace (' ' or '\t').
		 */
		char paddingChar = '\t';

		/**
		 * @brief Number of padding characters per indentation level.
		 */
		uint16_t paddingCharNum = 1;
	};

	/**
	 * @brief Configuration options for output stream behavior.
	 *
	 * Controls byte-level characteristics of the output stream, mostly relevant for text-based formats.
	 */
	struct StreamOptions
	{
		/**
		 * @brief Whether to write a Byte Order Mark (BOM) at the beginning of the output stream.
		 * Applicable only for UTF encodings that support BOM (UTF-8, UTF-16, etc.).
		 */
		bool writeBom = true;

		/**
		 * @brief Specifies the UTF encoding used for the output stream (only applies to text-based formats).
		 */
		Convert::Utf::UtfType encoding = Convert::Utf::UtfType::Utf8;
	};

	/**
	 * @brief Defines the policy for handling numeric overflow during deserialization.
	 *
	 * Used when the value read from the archive exceeds the capacity of the target type.
	 */
	enum class OverflowNumberPolicy
	{
		/**
		 * @brief Skips the out-of-range value silently and returns `SerializationResult::Overflow`
		 * (can be handled later by `Required()` validator).
		 */
		Skip,

		/**
		 * @brief Throws a `SerializationException` with error code `SerializationErrorCode::Overflow`
		 * if the target type cannot hold the loaded value.
		 */
		ThrowError
	};

	/**
	 * @brief Defines the policy for handling type mismatches during deserialization.
	 *
	 * Triggered when the type of value in the archive does not match the expected type in the target object.
	 */
	enum class MismatchedTypesPolicy
	{
		/**
		 * @brief Silently skips the mismatched value and returns `SerializationResult::Mismatch`
		 * (can be handled later by `Required()` validator).
		 */
		Skip,

		/**
		 * @brief Throws a `SerializationException` with error code `SerializationErrorCode::MismatchedTypes`
		 * when the archive contains a value of an unexpected type.
		 */
		ThrowError
	};

	/**
	 * @brief Defines the default representation used to serialize `std::variant`.
	 *
	 * The chosen representation applies to every `std::variant` value that is not wrapped
	 * explicitly with one of the `VariantAs*` helpers, including elements of containers.
	 */
	enum class VariantSerializationMode
	{
		/**
		 * @brief Serializes as an object with `index` and `value` fields (default).
		 *
		 * No registration is required and any alternative type is supported.
		 */
		Indexed,

		/**
		 * @brief Serializes as an object with `type` and `value` fields, using registered type names.
		 *
		 * Requires every alternative to be registered via `BITSERIALIZER_REGISTER_TYPE`.
		 */
		Named,

		/**
		 * @brief Serializes as an object with an embedded discriminator, flattening the active alternative's fields.
		 *
		 * Requires every alternative to be registered via `BITSERIALIZER_REGISTER_TYPE` and to be
		 * an object type (has a `Serialize()` method or a global `SerializeObject()`).
		 */
		Discriminated
	};

	/**
	 * @brief Configuration options for serialization of `std::variant`.
	 *
	 * @warning The key names are non-owning `std::string_view`s. The referenced strings must
	 *          outlive the serialization call; use string literals or static strings, not temporaries.
	 */
	struct VariantOptions
	{
		/**
		 * @brief Default representation used for serialization of `std::variant`.
		 */
		VariantSerializationMode mode = VariantSerializationMode::Indexed;

		/**
		 * @brief Default key name for the discriminator field (used by the `Named` representation).
		 */
		std::string_view typeKey = "type";

		/**
		 * @brief Default key name for the value field (used by the `Indexed` and `Named` representations).
		 */
		std::string_view valueKey = "value";

		/**
		 * @brief Default key name for the index field (used by the `Indexed` representation).
		 */
		std::string_view indexKey = "index";
	};

	/**
	 * @brief Defines how a map (or multimap) is loaded into existing content.
	 *
	 * Applies to `std::map`, `std::unordered_map`, `std::multimap` and `std::unordered_multimap`
	 * while loading. For unique-key containers an entry updates the value of an existing key,
	 * whereas for multi-key (multimap) containers an entry adds a new value to the existing key
	 * (duplicates are preserved in both cases).
	 */
	enum class MapLoadMode
	{
		/**
		 * @brief Clears the container, then loads every entry from the archive (default).
		 *
		 * If the loaded data contains duplicate keys, the value of the last entry wins.
		 */
		Replace,

		/**
		 * @brief Loads an entry only if its key already exists in the container; new keys are ignored.
		 *
		 * Existing values are reused (updated in place); for multimaps a value is appended to the
		 * existing key.
		 */
		UpdateExisting,

		/**
		 * @brief Loads every entry, updating existing keys and inserting new ones as needed.
		 *
		 * For multimaps every entry is appended (duplicates are preserved).
		 */
		InsertOrUpdate
	};

	/**
	 * @brief Configuration options for serialization of maps (`std::map`, `std::multimap`, etc.).
	 */
	struct MapOptions
	{
		/**
		 * @brief Default load mode for maps that are not wrapped with `MapAsObject` / `MapAsDictionary`.
		 */
		MapLoadMode loadMode = MapLoadMode::Replace;
	};

	/**
	 * @brief Serialization options.
	 */
	struct SerializationOptions
	{
		/**
		 * @brief Options controlling text formatting (applies to text-based archives).
		 */
		FormatOptions formatOptions;

		/**
		 * @brief Options affecting output stream properties such as encoding and BOM.
		 */
		StreamOptions streamOptions;

		/**
		 * @brief Policy for handling numeric overflows during deserialization.
		 *
		 * For example: attempting to load the number 500 into a `char`.
		 *
		 * @see OverflowNumberPolicy
		 */
		OverflowNumberPolicy overflowNumberPolicy = OverflowNumberPolicy::ThrowError;

		/**
		 * @brief Policy for handling type mismatches during deserialization.
		 *
		 * For example: expecting a number but reading a string from the archive.
		 *
		 * @see MismatchedTypesPolicy
		 */
		MismatchedTypesPolicy mismatchedTypesPolicy = MismatchedTypesPolicy::ThrowError;

		/**
		 * @brief Policy for handling UTF encoding/decoding errors.
		 *
		 * Applied when invalid UTF sequences are encountered during parsing or writing.
		 *
		 * @see Convert::Utf::UtfEncodingErrorPolicy
		 */
		Convert::Utf::UtfEncodingErrorPolicy utfEncodingErrorPolicy = Convert::Utf::UtfEncodingErrorPolicy::ThrowError;

		/**
		 * @brief Maximum number of fields with validation errors to collect before throwing an exception (0 means no limit).
		 */
		uint32_t maxValidationErrors = 0;

		/**
		 * @brief Trims leading and trailing whitespace from every string-like value during deserialization.
		 *
		 * Applies to direct fields, array elements, and nested strings (for example in containers or `std::optional`).
		 * Map/object keys and enum names are not affected, and saving does not trim values.
		 */
		bool trimStringFields = false;

		/**
		 * @brief Separator character used between values in flat-file formats like CSV.
		 *
		 * Supported separators: ',', ';', '\t', ' ', '|'
		 */
		char valuesSeparator = ',';

		/**
		 * @brief Options controlling serialization of `std::variant`.
		 */
		VariantOptions variantOptions;

		/**
		 * @brief Options controlling serialization of maps.
		 */
		MapOptions mapOptions;
	};
}
