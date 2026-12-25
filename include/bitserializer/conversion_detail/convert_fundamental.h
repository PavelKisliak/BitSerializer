/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include "bitserializer/config.h"
#if BITSERIALIZER_HAS_FAST_FLOAT
#  if BITSERIALIZER_USE_BUNDLED_FAST_FLOAT
#    include <bitserializer/third_party/fast_float/fast_float.h>
#  else
#    include <fast_float/fast_float.h>
#  endif
#endif
#include "bitserializer/conversion_detail/convert_integer.h"
#if BITSERIALIZER_HAS_FLOAT_FROM_CHARS == 0
#include "bitserializer/conversion_detail/convert_compatibility.h"
#endif
#include "bitserializer/conversion_detail/convert_utf.h"

namespace BitSerializer::Convert::Detail
{
	/// Character types supported by fast_float.
	template <typename TChar>
	inline constexpr bool IsSupportedFastFloatCharType =
		std::is_same_v<TChar, char> ||
		std::is_same_v<TChar, wchar_t> ||
		std::is_same_v<TChar, char16_t> ||
		std::is_same_v<TChar, char32_t>;

	/**
	 * @brief Parses an arithmetic value from a character range of type `TChar`.
	 *
	 * When fast_float support is enabled at build time, it is used for `float` and `double`
	 * with `char`, `wchar_t`, `char16_t` and `char32_t`. Other types and wide characters
	 * without fast_float support keep using `std::from_chars`; wide non-float parsing is
	 * handled by `To` through a UTF-8 fallback.
	 */
	template <typename T, typename TChar>
	[[nodiscard]] BITSERIALIZER_FORCEINLINE auto FromChars(const TChar* first, const TChar* lastChar, T& value) noexcept
	{
		static_assert(std::is_same_v<TChar, char> || IsSupportedFastFloatCharType<TChar>,
			"BitSerializer. Unsupported character type for number parsing");
#if BITSERIALIZER_HAS_FAST_FLOAT
		if constexpr (std::is_same_v<T, float> || std::is_same_v<T, double>)
		{
			const auto result = fast_float::from_chars(first, lastChar, value);
			if constexpr (std::is_same_v<TChar, char>) {
				return std::from_chars_result{result.ptr, result.ec};
			}
			else {
				return result;
			}
		}
		else
#endif
		{
			static_assert(std::is_same_v<TChar, char>,
				"BitSerializer. Wide character parsing without fast_float is handled by Convert::To");
			return std::from_chars(first, lastChar, value);
		}
	}

	/**
	 * @brief Converts between fundamental arithmetic types (integers, floating points, bool).
	 *
	 * This function safely converts one arithmetic type to another, checking for overflow or precision loss.
	 * Boolean conversions are also supported with strict range checks.
	 *
	 * @param[in] sourceValue The value to convert from.
	 * @param[out] targetValue The converted value will be stored here.
	 * @throws std::out_of_range If the value cannot be represented in the target type.
	 * @throws std::invalid_argument If the conversion is not allowed (float to integer, negative value to unsigned).
	 */
	template <typename TSource, typename TTarget, std::enable_if_t<std::is_arithmetic_v<TSource>&& std::is_arithmetic_v<TTarget>, int> = 0>
	void To(const TSource& sourceValue, TTarget& targetValue)
	{
		if constexpr (std::is_same_v<TSource, TTarget>)
		{
			targetValue = sourceValue;
		}
		else
		{
			if constexpr (std::is_signed_v<TSource> && std::is_unsigned_v<TTarget>)
			{
				if (sourceValue < 0) {
					throw std::invalid_argument("Negative value cannot be converted to unsigned type");
				}
			}

			if constexpr (std::is_floating_point_v<TSource>)
			{
				if constexpr (std::is_floating_point_v<TTarget>)
				{
					if constexpr (sizeof(TTarget) > sizeof(TSource)) {
						targetValue = sourceValue;
					}
					else if (sourceValue >= std::numeric_limits<TTarget>::lowest() && sourceValue <= (std::numeric_limits<TTarget>::max)()) {
						targetValue = static_cast<TTarget>(sourceValue);
					}
					else {
						throw std::out_of_range("Target type size is insufficient");
					}
				}
				else {
					throw std::invalid_argument("Floating point number cannot be converted to integer without losing precision");
				}
			}
			else if constexpr (std::is_same_v<bool, TSource> || std::is_same_v<bool, TTarget>)
			{
				auto value = static_cast<TTarget>(sourceValue);
				if (static_cast<TSource>(value) == sourceValue) {
					targetValue = value;
				}
				else
				{
					if constexpr (std::is_same_v<TTarget, bool>) {
						throw std::invalid_argument("Integer value cannot be converted to boolean, only 0 and 1 are allowed");
					}
					else {
						throw std::out_of_range("Target type size is insufficient");
					}
				}
			}
			else
			{
				auto value = static_cast<TTarget>(sourceValue);
				if (static_cast<TSource>(value) == sourceValue && !((value > 0 && sourceValue < 0) || (value < 0 && sourceValue > 0))) {
					targetValue = value;
				}
				else {
					throw std::out_of_range("Target type size is insufficient");
				}
			}
		}
	}

	/**
	 * @brief Converts a UTF string to an integral or floating-point numeric value.
	 *
	 * @param[in] in Input string to parse.
	 * @param[out] out Parsed numeric value.
	 * @throws std::invalid_argument On invalid numeric format.
	 * @throws std::out_of_range If parsed value exceeds the range of T.
	 * @note The decimal separator is always '.', regardless of the current C locale.
	 * @note Only the leading numeric value is parsed; trailing characters are ignored.
	 *       A fractional part is rejected when converting to an integer.
	 */
	template <typename T, typename TSym, std::enable_if_t<(std::is_integral_v<T>
#if BITSERIALIZER_HAS_FLOAT_FROM_CHARS
			|| std::is_floating_point_v<T>
#elif BITSERIALIZER_HAS_FAST_FLOAT
			|| std::is_same_v<T, float> || std::is_same_v<T, double>
#endif
			), int> = 0>
	void To(std::basic_string_view<TSym> in, T& out)
	{
		const auto* it = in.data();
		const auto* end = it + in.size();

		// Skip leading spaces
		for (; (it != end) && (*it == 0x20 || *it == 0x09); ++it) {}
		const auto validateResult = [](auto rc, const auto& str)
		{
			(void)str;
			if (rc.ec != std::errc())
			{
				if (rc.ec == std::errc::result_out_of_range) {
					throw std::out_of_range("Argument out of range");
				}
				if (rc.ec == std::errc::invalid_argument) {
					throw std::invalid_argument("Input string is not a number");
				}
				throw std::runtime_error("Unknown error");
			}

			// Check that string does not contain decimal fractions (parsing a float number to integer is not allowed)
			if constexpr (std::is_integral_v<T>)
			{
				if (rc.ptr + 1 < str.data() + str.size() && *rc.ptr == '.' &&
					*(rc.ptr + 1) >= '0' && *(rc.ptr + 1) <= '9')
				{
					throw std::invalid_argument("Unable to convert string with float number to integer");
				}
			}
		};

#if BITSERIALIZER_HAS_FAST_FLOAT
		constexpr bool useDirectFromChars = IsSupportedFastFloatCharType<TSym> &&
			(std::is_same_v<T, float> || std::is_same_v<T, double>);
#else
		constexpr bool useDirectFromChars = false;
#endif
		if constexpr (sizeof(TSym) == sizeof(char))
		{
			const auto* first = reinterpret_cast<const char*>(it);
			const auto* lastChar = first + (end - it);
			const std::string_view bytes(reinterpret_cast<const char*>(in.data()), in.size());
			validateResult(FromChars(first, lastChar, out), bytes);
		}
		else if constexpr (useDirectFromChars)
		{
			validateResult(FromChars(it, end, out), in);
		}
		else
		{
			std::string utf8Str;
			Utf::Utf8::Encode(it, end, utf8Str);
			validateResult(FromChars(utf8Str.data(), utf8Str.data() + utf8Str.size(), out), utf8Str);
		}
	}

	/**
	 * @brief Converts a UTF string to a boolean value.
	 *
	 * Accepts:
	 * - "true", "True", "TRUE", etc.
	 * - "false", "False", "FALSE", etc.
	 * - "1" or "0"
	 *
	 * Leading spaces and tabs are ignored. The recognized prefix is matched and trailing characters
	 * are ignored, except that `1`/`0` followed by a digit or `.` is rejected.
	 *
	 * @param[in] in Input string to parse.
	 * @param[out] ret_Val Resulting boolean value.
	 * @throws std::invalid_argument If input is not a valid boolean representation.
	 */
	template <typename TSym>
	BITSERIALIZER_FORCEINLINE void To(std::basic_string_view<TSym> in, bool& ret_Val)
	{
		const auto* startIt = in.data();
		const auto* endIt = startIt + in.size();

		// Skip leading spaces
		for (; (startIt != endIt) &&
			(*startIt == static_cast<TSym>(' ') || *startIt == static_cast<TSym>('\t')); ++startIt) {}

		const auto size = endIt - startIt;
		if (size >= 1)
		{
			if (size >= 4 &&
				(startIt[0] == 't' || startIt[0] == 'T') &&
				(startIt[1] == 'r' || startIt[1] == 'R') &&
				(startIt[2] == 'u' || startIt[2] == 'U') &&
				(startIt[3] == 'e' || startIt[3] == 'E'))
			{
				ret_Val = true;
				return;
			}

			if (size >= 5 &&
				(startIt[0] == 'f' || startIt[0] == 'F') &&
				(startIt[1] == 'a' || startIt[1] == 'A') &&
				(startIt[2] == 'l' || startIt[2] == 'L') &&
				(startIt[3] == 's' || startIt[3] == 'S') &&
				(startIt[4] == 'e' || startIt[4] == 'E'))
			{
				ret_Val = false;
				return;
			}

			// Allow reading an unsigned value into a boolean
			if (static_cast<unsigned>(startIt[0] - static_cast<TSym>('0')) <= 9u)
			{
				if (startIt[0] == '1' && (size == 1 ||
					!(static_cast<unsigned>(startIt[1] - static_cast<TSym>('0')) <= 9u ||
						startIt[1] == static_cast<TSym>('.'))))
				{
					ret_Val = true;
					return;
				}
				if (startIt[0] == '0' && (size == 1 ||
					!(static_cast<unsigned>(startIt[1] - static_cast<TSym>('0')) <= 9u ||
						startIt[1] == static_cast<TSym>('.'))))
				{
					ret_Val = false;
					return;
				}
			}
		}

		throw std::invalid_argument("Input string is not a boolean");
	}

	/**
	 * @brief Converts a numeric value (integral or floating-point) to a UTF string.
	 *
	 * The output uses the shortest round-trippable representation (it may use scientific notation).
	 *
	 * @param[in] in Value to convert.
	 * @param[out] out Output string containing the UTF-encoded representation.
	 */
	template <class T, typename TSym, typename TAllocator, std::enable_if_t<(std::is_integral_v<T>
#if BITSERIALIZER_HAS_FLOAT_FROM_CHARS
			|| std::is_floating_point_v<T>
#endif
			), int> = 0>
	void To(const T& in, std::basic_string<TSym, std::char_traits<TSym>, TAllocator>& out)
	{
		if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= sizeof(std::uint64_t))
		{
			FormatInteger(out, in);
			return;
		}
		else
		{
			if constexpr (std::is_floating_point_v<T> && std::numeric_limits<T>::has_quiet_NaN)
			{
				// Handle NAN for cross-platform compatibility
				if (std::isnan(in))
				{
					if (std::signbit(in)) {
						out.append({ '-', 'n', 'a', 'n' });
					}
					else {
						out.append({ 'n', 'a', 'n' });
					}
					return;
				}
			}

			char buf[std::numeric_limits<T>::digits];
			const std::to_chars_result rc = std::to_chars(buf, buf + sizeof(buf), in);
			if (rc.ec != std::errc())
			{
				throw std::runtime_error("Internal error, insufficient buffer size");
			}
			if constexpr (std::is_same_v<char, TSym>)
			{
				out.append(buf, rc.ptr);
			}
			else
			{
				Utf::Utf8::Decode(buf, rc.ptr, out);
			}
		}
	}

	/**
	 * @brief Converts a boolean type to any UTF string.
	 *
	 * The output representation is "true|false"; cast the boolean to `int` if you want to represent it as "1|0".
	 *
	 * @param[in] in Boolean value to convert.
	 * @param[out] out Output string with "true" or "false".
	 */
	template <typename TSym, typename TAllocator>
	void To(const bool& in, std::basic_string<TSym, std::char_traits<TSym>, TAllocator>& out)
	{
		if (in)
		{
			out.append({ static_cast<TSym>('t'), static_cast<TSym>('r'), static_cast<TSym>('u'), static_cast<TSym>('e') });
		}
		else
		{
			out.append({ static_cast<TSym>('f'), static_cast<TSym>('a'), static_cast<TSym>('l'), static_cast<TSym>('s'), static_cast<TSym>('e') });
		}
	}
}
