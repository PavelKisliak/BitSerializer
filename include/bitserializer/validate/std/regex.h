/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <optional>
#include <regex>
#include <string>
#include <string_view>
#include <type_traits>
#include "bitserializer/validate.h"

namespace BitSerializer::Validate
{
	namespace Detail
	{
		/**
		 * @brief Default error message for `Validate::Regex`.
		 */
		inline constexpr const char* RegexDefaultErrorMessage = "Value does not match pattern";
	}

	/**
	 * @brief Validates that a string matches a regular expression.
	 *
	 * The expression uses the ECMAScript grammar (`std::regex_constants::ECMAScript`), matching the OpenAPI / JSON Schema `pattern` behavior.
	 * The expression is searched anywhere in the value; use `^` and `$` for full-string matching.
	 *
	 * Narrow strings are matched as UTF-8 bytes.
	 * Wide, UTF-16 and UTF-32 string-like values are transcoded to UTF-8 before matching.
	 * Character classes over non-ASCII code points and other Unicode-specific ECMA-262 features are not guaranteed by the `std::regex` implementation.
	 *
	 * Invalid UTF-16 sequences in wide input are handled by the transcoding skip policy: invalid surrogate code units are usually replaced with U+FFFD, and an unterminated surrogate pair can be dropped.
	 * UTF-32 input is encoded without validating its code units.
	 *
	 * The pattern is compiled when the validator is constructed; reuse the validator if it is applied in a hot loop.
	 *
	 * The constructor throws `std::regex_error` if the pattern is not a valid ECMAScript expression.
	 */
	class Regex
	{
	public:
		/**
		 * @param pattern ECMAScript regular expression.
		 * @param errorMessage Optional custom error message.
		 */
		explicit Regex(const std::string_view pattern, const char* errorMessage = Detail::RegexDefaultErrorMessage)
			: mRegex(std::string(pattern), std::regex_constants::ECMAScript)
			, mErrorMessage(errorMessage)
		{ }

		template <class TValue>
		std::optional<std::string> operator()(const TValue& value, SerializationResult result) const
		{
			using TActual = BitSerializer::Detail::nullable_value_t<TValue>;
			static_assert(Convert::Detail::is_string_like_v<TActual>,
				"BitSerializer. 'Regex' validator can only be used for string-like types.");

			// Automatically pass if value is not loaded. "Required" validator should be used to check this case.
			if (result != SerializationResult::Value) {
				return std::nullopt;
			}

			const auto strView = Convert::ToStringView(BitSerializer::Detail::UnwrapNullable(value));
			if (IsMatched(strView)) {
				return std::nullopt;
			}
			return mErrorMessage ? mErrorMessage : Detail::RegexDefaultErrorMessage;
		}

	private:
		template <typename TChar>
		[[nodiscard]] bool IsMatched(const std::basic_string_view<TChar>& str) const
		{
			if constexpr (std::is_same_v<TChar, char>) {
				return std::regex_search(str.cbegin(), str.cend(), mRegex);
			}
			else {
				std::string utf8;
				Convert::Utf::Transcode(str, utf8, Convert::Utf::UtfEncodingErrorPolicy::Skip);
				return std::regex_search(utf8.cbegin(), utf8.cend(), mRegex);
			}
		}

		std::regex mRegex;
		const char* mErrorMessage;
	};
}
