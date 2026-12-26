/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <cmath>
#include <cstdint>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include "bitserializer/serialization_detail/archive_base.h"
#include "bitserializer/serialization_detail/object_traits.h"
#include "bitserializer/serialization_detail/nullable_traits.h"
#include "bitserializer/convert.h"

/**
 * @namespace BitSerializer::Validate
 * @brief Validators for deserialized values.
 *
 * @warning Custom error messages are stored as non-owning `const char*`.
 *          The string must outlive the validator and the whole serialization/validation call.
 *          Do not pass `c_str()` of a temporary string or a pointer into temporary storage.
 */
namespace BitSerializer::Validate
{
	/**
	 * @brief Validates that field is deserialized.
	 *
	 * An explicit `null` is accepted for nullable-capable targets (`std::optional`,
	 * smart pointers, custom nullable types); a non-nullable target cannot store it.
	 */
	class Required
	{
	public:
		/**
		 * @param errorMessage Custom message to show if validation fails.
		 */
		constexpr explicit Required(const char* errorMessage = "Value is required") noexcept
			: mErrorMessage(errorMessage)
		{ }

		template <class TValue>
		std::optional<std::string> operator()(const TValue&, SerializationResult result) const
		{
			if (result == SerializationResult::Value) {
				return std::nullopt;
			}
			if (result == SerializationResult::Null && BitSerializer::Detail::is_nullable_v<TValue>) {
				return std::nullopt;
			}

			return mErrorMessage;
		}

	private:
		const char* mErrorMessage;
	};

	/**
	 * @brief Validates that field value is not null.
	 *
	 * `Absent`, `Mismatch`, `Overflow` and `Value` pass; use `Required()` to reject an absent field.
	 */
	class NotNull
	{
	public:
		/**
		 * @param errorMessage Custom message to show if validation fails.
		 */
		constexpr explicit NotNull(const char* errorMessage = "Value must not be null") noexcept
			: mErrorMessage(errorMessage)
		{ }

		template <class TValue>
		std::optional<std::string> operator()(const TValue&, SerializationResult result) const
		{
			return result == SerializationResult::Null
				? std::optional<std::string>(mErrorMessage)
				: std::nullopt;
		}

	private:
		const char* mErrorMessage;
	};

	namespace Detail
	{
		/**
		 * @brief Default error message for `Validate::Unique`.
		 */
		inline constexpr const char* UniqueDefaultErrorMessage = "Items must be unique";

		/**
		 * @brief Compares two values without signed/unsigned conversion surprises.
		 *
		 * For integral types, mixed signedness is handled explicitly instead of
		 * relying on the usual arithmetic conversions. Other types fall back to
		 * their normal comparison operators.
		 */
		template <typename T, typename U>
		[[nodiscard]] constexpr bool SafeLess(const T& lhs, const U& rhs)
			noexcept(std::is_arithmetic_v<T> && std::is_arithmetic_v<U>)
		{
			if constexpr (std::is_integral_v<T> && std::is_integral_v<U>)
			{
				if constexpr (std::is_same_v<T, bool> && std::is_same_v<U, bool>) {
					return static_cast<int>(lhs) < static_cast<int>(rhs);
				}
				else if constexpr (std::is_same_v<T, bool>) {
					return SafeLess(static_cast<int>(lhs), rhs);
				}
				else if constexpr (std::is_same_v<U, bool>) {
					return SafeLess(lhs, static_cast<int>(rhs));
				}
				else if constexpr (std::is_signed_v<T> == std::is_signed_v<U>)
				{
					using TCommon = std::common_type_t<T, U>;
					return static_cast<TCommon>(lhs) < static_cast<TCommon>(rhs);
				}
				else if constexpr (std::is_signed_v<T>)
				{
					// T is signed and U is unsigned.
					return lhs < 0 || static_cast<std::make_unsigned_t<T>>(lhs) < rhs;
				}
				else
				{
					// T is unsigned and U is signed.
					return rhs >= 0 && lhs < static_cast<std::make_unsigned_t<U>>(rhs);
				}
			}
			else
			{
				return lhs < rhs;
			}
		}

		template <typename T, typename U>
		[[nodiscard]] constexpr bool SafeGreater(const T& lhs, const U& rhs)
			noexcept(std::is_arithmetic_v<T> && std::is_arithmetic_v<U>)
		{
			if constexpr (std::is_integral_v<T> && std::is_integral_v<U>) {
				return SafeLess(rhs, lhs); // NOLINT(readability-suspicious-call-argument)
			}
			else {
				return lhs > rhs;
			}
		}

		template <typename T, typename U>
		[[nodiscard]] constexpr bool SafeGreaterEqual(const T& lhs, const U& rhs)
			noexcept(std::is_arithmetic_v<T> && std::is_arithmetic_v<U>)
		{
			if constexpr (std::is_integral_v<T> && std::is_integral_v<U>) {
				return !SafeLess(lhs, rhs);
			}
			else {
				return lhs >= rhs;
			}
		}

		template <typename T, typename U>
		[[nodiscard]] constexpr bool SafeLessEqual(const T& lhs, const U& rhs)
			noexcept(std::is_arithmetic_v<T> && std::is_arithmetic_v<U>)
		{
			if constexpr (std::is_integral_v<T> && std::is_integral_v<U>) {
				return !SafeLess(rhs, lhs); // NOLINT(readability-suspicious-call-argument)
			}
			else {
				return lhs <= rhs;
			}
		}

		/**
		 * @brief Compares a value with a threshold of type `T`.
		 *
		 * Mixed-type arithmetic values are compared without truncation or
		 * signed/unsigned wraparound.
		 */
		template <typename T, template <typename> class TCompareOp>
		class Compare
		{
		public:
			Compare(T threshold, const char* errorMessage = nullptr) noexcept(std::is_nothrow_move_constructible_v<T>)
				: mThreshold(std::move(threshold))
				, mErrorMessage(errorMessage)
			{ }

			template <class TValue>
			[[nodiscard]] std::optional<std::string> operator()(const TValue& value, SerializationResult result) const
			{
				// Automatically pass if value is not loaded.
				// "Required" validator should be used to check this case.
				if (result != SerializationResult::Value) {
					return std::nullopt;
				}

				const auto& actual = BitSerializer::Detail::UnwrapNullable(value);
				bool isPassed;
				if constexpr (std::is_same_v<TCompareOp<T>, std::greater<T>>) {
					isPassed = SafeGreater(actual, mThreshold);
				}
				else if constexpr (std::is_same_v<TCompareOp<T>, std::greater_equal<T>>) {
					isPassed = SafeGreaterEqual(actual, mThreshold);
				}
				else if constexpr (std::is_same_v<TCompareOp<T>, std::less<T>>) {
					isPassed = SafeLess(actual, mThreshold);
				}
				else if constexpr (std::is_same_v<TCompareOp<T>, std::less_equal<T>>) {
					isPassed = SafeLessEqual(actual, mThreshold);
				}
				else {
					TCompareOp<void> comp;
					isPassed = comp(actual, mThreshold);
				}

				if (!isPassed) {
					return mErrorMessage ? mErrorMessage : GenerateDefaultMessage();
				}
				return std::nullopt;
			}

		private:
			[[nodiscard]] std::string GenerateDefaultMessage() const
			{
				if constexpr (std::is_same_v<TCompareOp<T>, std::greater<T>>) {
					return "Value must be greater than " + Convert::ToString(mThreshold);
				}
				else if constexpr (std::is_same_v<TCompareOp<T>, std::greater_equal<T>>) {
					return "Value must be greater than or equal to " + Convert::ToString(mThreshold);
				}
				else if constexpr (std::is_same_v<TCompareOp<T>, std::less<T>>) {
					return "Value must be less than " + Convert::ToString(mThreshold);
				}
				else if constexpr (std::is_same_v<TCompareOp<T>, std::less_equal<T>>) {
					return "Value must be less than or equal to " + Convert::ToString(mThreshold);
				}
				return "Validation failed";
			}

			T mThreshold;
			const char* mErrorMessage;
		};

		/**
		 * @brief Selects the arithmetic type for `MultipleOf` checks.
		 *
		 * Uses `std::common_type_t` when both operands are arithmetic and their
		 * combination does not change signedness; otherwise falls back to the divisor type
		 * to select the integral branch. Mixed-signedness integral values are handled
		 * separately by `IsMultipleOf`.
		 */
		template <typename T, typename TActual,
			bool = std::is_arithmetic_v<T> && std::is_arithmetic_v<TActual> &&
				(std::is_floating_point_v<T> || std::is_floating_point_v<TActual> ||
					std::is_signed_v<T> == std::is_signed_v<TActual>)>
		struct MultipleOfArithmeticType
		{
			using type = T;
		};

		template <typename T, typename TActual>
		struct MultipleOfArithmeticType<T, TActual, true>
		{
			using type = std::common_type_t<T, TActual>;
		};

		/**
		 * @brief Resolves the unsigned counterpart of an integral type.
		 *
		 * `bool` is promoted to `unsigned int` because `std::make_unsigned_t` does
		 * not support it.
		 */
		template <typename T, bool = std::is_same_v<T, bool>>
		struct MakeUnsigned
		{
			using type = std::make_unsigned_t<T>;
		};

		template <typename T>
		struct MakeUnsigned<T, true>
		{
			using type = unsigned int;
		};

		template <typename TUnsigned, typename T>
		[[nodiscard]] constexpr TUnsigned Magnitude(const T& value) noexcept
		{
			static_assert(std::is_integral_v<T>, "Magnitude supports only integral types");
			if constexpr (std::is_signed_v<T>) {
				return value < 0
					? TUnsigned{ 0 } - static_cast<TUnsigned>(value)
					: static_cast<TUnsigned>(value);
			}
			else {
				return static_cast<TUnsigned>(value);
			}
		}

		/**
		 * @brief Checks divisibility of two integral values without signed/unsigned conversion.
		 */
		template <typename T, typename U>
		[[nodiscard]] constexpr bool IsMultipleOf(const T& value, const U& divisor) noexcept
		{
			static_assert(std::is_integral_v<T> && std::is_integral_v<U>,
				"IsMultipleOf supports only integral types");

			using TValueUnsigned = typename MakeUnsigned<T>::type;
			using TDivisorUnsigned = typename MakeUnsigned<U>::type;
			using TUnsigned = std::common_type_t<TValueUnsigned, TDivisorUnsigned>;

			return Magnitude<TUnsigned>(value) % Magnitude<TUnsigned>(divisor) == TUnsigned{ 0 };
		}
	}

	/// Validates that the value is strictly greater than the specified threshold.
	template <typename T>
	class GreaterThan : public Detail::Compare<T, std::greater>
	{
	public:
		GreaterThan(T threshold, const char* errorMessage = nullptr) noexcept(std::is_nothrow_move_constructible_v<T>)
			: Detail::Compare<T, std::greater>(std::move(threshold), errorMessage)
		{ }
	};

	/// Validates that the value is greater than or equal to the specified threshold.
	template <typename T>
	class GreaterThanOrEqual : public Detail::Compare<T, std::greater_equal>
	{
	public:
		GreaterThanOrEqual(T threshold, const char* errorMessage = nullptr) noexcept(std::is_nothrow_move_constructible_v<T>)
			: Detail::Compare<T, std::greater_equal>(std::move(threshold), errorMessage)
		{ }
	};

	/// Validates that the value is strictly less than the specified threshold.
	template <typename T>
	class LessThan : public Detail::Compare<T, std::less>
	{
	public:
		LessThan(T threshold, const char* errorMessage = nullptr) noexcept(std::is_nothrow_move_constructible_v<T>)
			: Detail::Compare<T, std::less>(std::move(threshold), errorMessage)
		{ }
	};

	/// Validates that the value is less than or equal to the specified threshold.
	template <typename T>
	class LessThanOrEqual : public Detail::Compare<T, std::less_equal>
	{
	public:
		LessThanOrEqual(T threshold, const char* errorMessage = nullptr) noexcept(std::is_nothrow_move_constructible_v<T>)
			: Detail::Compare<T, std::less_equal>(std::move(threshold), errorMessage)
		{ }
	};

	/// Validates that the value is within the specified range.
	template <class TValue>
	class Range
	{
	public:
		/**
		 * @param min Minimum allowed value (inclusive).
		 * @param max Maximum allowed value (inclusive).
		 * @param errorMessage Optional custom error message.
		 */
		constexpr Range(const TValue& min, const TValue& max, const char* errorMessage = nullptr) noexcept(std::is_nothrow_copy_constructible_v<TValue>)
			: mMin(min)
			, mMax(max)
			, mErrorMessage(errorMessage)
		{ }

		template <class T>
		std::optional<std::string> operator()(const T& value, SerializationResult result) const
		{
			// Automatically pass if value is not loaded. "Required" validator should be used to check this case.
			if (result != SerializationResult::Value) {
				return std::nullopt;
			}

			const auto& actual = BitSerializer::Detail::UnwrapNullable(value);
			if (Detail::SafeLess(actual, mMin) || Detail::SafeGreater(actual, mMax))
			{
				if (mErrorMessage) {
					return mErrorMessage;
				}
				return "Must be between " + Convert::ToString(mMin) + " and " + Convert::ToString(mMax) + " (inclusive)";
			}

			return std::nullopt;
		}

	private:
		TValue mMin;
		TValue mMax;
		const char* mErrorMessage;
	};

	/**
	 * @brief Validates that a numeric value is a multiple of a specified divisor.
	 *
	 * For floating-point types, uses epsilon-based comparison to handle precision issues.
	 * Negative divisors are supported.
	 * Mixed integral/floating-point values are evaluated in their common arithmetic
	 * type; mixed-signedness integral values are checked without signed/unsigned conversion.
	 *
	 * @throws std::invalid_argument If the divisor is zero or too small.
	 */
	template <typename T>
	class MultipleOf
	{
	public:
		MultipleOf(T divisor, const char* errorMessage = nullptr)
			: mDivisor(divisor)
			, mErrorMessage(errorMessage)
		{
			static_assert(std::is_arithmetic_v<T>, "MultipleOf supports only arithmetic types");
			if constexpr (std::is_floating_point_v<T>)
			{
				if (std::abs(mDivisor) <= std::numeric_limits<T>::epsilon()) {
					throw std::invalid_argument("Absolute divisor must be greater than epsilon for floating-point types");
				}
			}
			else
			{
				if (mDivisor == T{ 0 }) {
					throw std::invalid_argument("Divisor cannot be zero");
				}
			}
		}

		template <class TValue>
		[[nodiscard]] std::optional<std::string> operator()(const TValue& value, SerializationResult result) const
		{
			if (result != SerializationResult::Value) {
				return std::nullopt;
			}

			const auto& actual = BitSerializer::Detail::UnwrapNullable(value);
			using TActual = std::remove_cv_t<std::remove_reference_t<decltype(actual)>>;
			using TArithmetic = typename Detail::MultipleOfArithmeticType<T, TActual>::type;

			if constexpr (std::is_integral_v<TArithmetic>)
			{
				if constexpr (std::is_integral_v<TActual>)
				{
					if (Detail::IsMultipleOf(actual, mDivisor)) {
						return std::nullopt;
					}
				}
				else
				{
					const TArithmetic actualValue = static_cast<TArithmetic>(actual);
					if (actualValue % mDivisor == TArithmetic{ 0 }) {
						return std::nullopt;
					}
				}
			}
			else if constexpr (std::is_floating_point_v<TArithmetic>)
			{
				// For floating-point types - epsilon-based comparison
				const TArithmetic actualValue = static_cast<TArithmetic>(actual);
				const TArithmetic divisor = static_cast<TArithmetic>(mDivisor);
				const TArithmetic remainder = std::fmod(std::abs(actualValue), divisor);
				const TArithmetic epsilon = std::numeric_limits<TArithmetic>::epsilon() * std::abs(actualValue);
				if (remainder <= epsilon || std::abs(divisor - remainder) <= epsilon) {
					return std::nullopt;
				}
			}
			return mErrorMessage ? mErrorMessage : "Value must be a multiple of " + Convert::ToString(mDivisor);
		}

	private:
		T mDivisor;
		const char* mErrorMessage;
	};

	/**
	 * @brief Validates that the container or string size is not less than the specified minimum.
	 *
	 * The target type must either have a `size()` method or be registered as a string-like
	 * type via `BITSERIALIZER_DECLARE_STRING_TYPE`.
	 */
	class MinSize
	{
	public:
		/**
		 * @param minSize Minimum required size.
		 * @param errorMessage Optional custom error message.
		 */
		constexpr MinSize(const size_t minSize, const char* errorMessage = nullptr) noexcept
			: mMinSize(minSize)
			, mErrorMessage(errorMessage)
		{ }

		template <class TValue>
		std::optional<std::string> operator()(const TValue& value, SerializationResult result) const
		{
			using TActual = BitSerializer::Detail::nullable_value_t<TValue>;
			constexpr auto isStringLike = Convert::Detail::is_convertible_to_string_view_v<TActual>;
			constexpr auto hasSizeMethod = has_size_v<TActual>;
			static_assert(isStringLike || hasSizeMethod,
				"BitSerializer. 'MinSize' validator can only be used for string-like types or types with a size() method.");

			// Automatically pass if value is not loaded. "Required" validator should be used to check this case.
			if (result != SerializationResult::Value) {
				return std::nullopt;
			}

			const auto& actual = BitSerializer::Detail::UnwrapNullable(value);
			size_t valueSize;
			if constexpr (isStringLike) {
				valueSize = Convert::ToStringView(actual).size();
			}
			else {
				valueSize = actual.size();
			}

			if (valueSize >= mMinSize) {
				return std::nullopt;
			}

			if (mErrorMessage) {
				return mErrorMessage;
			}
			return "Size must be at least " + Convert::ToString(mMinSize);
		}

	private:
		size_t mMinSize;
		const char* mErrorMessage;
	};

	/**
	 * @brief Validates that the size of a container or string does not exceed the specified maximum.
	 *
	 * The target type must either have a `size()` method or be registered as a string-like
	 * type via `BITSERIALIZER_DECLARE_STRING_TYPE`.
	 */
	class MaxSize
	{
	public:
		/**
		 * @param maxSize Maximum allowed size.
		 * @param errorMessage Optional custom error message.
		 */
		constexpr MaxSize(const size_t maxSize, const char* errorMessage = nullptr) noexcept
			: mMaxSize(maxSize)
			, mErrorMessage(errorMessage)
		{ }

		template <class TValue>
		std::optional<std::string> operator()(const TValue& value, SerializationResult result) const
		{
			using TActual = BitSerializer::Detail::nullable_value_t<TValue>;
			constexpr auto isStringLike = Convert::Detail::is_convertible_to_string_view_v<TActual>;
			constexpr auto hasSizeMethod = has_size_v<TActual>;
			static_assert(isStringLike || hasSizeMethod,
				"BitSerializer. 'MaxSize' validator can only be used for string-like types or types with a size() method.");

			// Automatically pass if value is not loaded. "Required" validator should be used to check this case.
			if (result != SerializationResult::Value) {
				return std::nullopt;
			}

			const auto& actual = BitSerializer::Detail::UnwrapNullable(value);
			size_t valueSize;
			if constexpr (isStringLike) {
				valueSize = Convert::ToStringView(actual).size();
			}
			else {
				valueSize = actual.size();
			}

			if (valueSize <= mMaxSize) {
				return std::nullopt;
			}

			if (mErrorMessage) {
				return mErrorMessage;
			}
			return "Size must not exceed " + Convert::ToString(mMaxSize);
		}

	private:
		size_t mMaxSize;
		const char* mErrorMessage;
	};

	/**
	 * @brief Validates that a string contains at least the specified number of Unicode code points.
	 *
	 * `MinSize` measures strings in character units, and containers by element count.
	 * This validator counts Unicode code points instead.
	 * UTF-8 sequences, UTF-16 surrogate pairs and UTF-32 code units are handled according to the string character type.
	 *
	 * The target must be a string-like type.
	 * Registered types (`BITSERIALIZER_DECLARE_STRING_TYPE`) and `std::basic_string_view` values are supported.
	 *
	 * For invalid UTF input, see the heuristic in `Convert::Utf::CountCodePoints`.
	 */
	class MinLength
	{
	public:
		/**
		 * @param minLength Minimum required number of Unicode code points.
		 * @param errorMessage Optional custom error message.
		 */
		constexpr MinLength(const size_t minLength, const char* errorMessage = nullptr) noexcept
			: mMinLength(minLength)
			, mErrorMessage(errorMessage)
		{ }

		template <class TValue>
		std::optional<std::string> operator()(const TValue& value, SerializationResult result) const
		{
			using TActual = BitSerializer::Detail::nullable_value_t<TValue>;
			static_assert(Convert::Detail::is_string_like_v<TActual>,
				"BitSerializer. 'MinLength' validator can only be used for string-like types.");

			// Automatically pass if value is not loaded. "Required" validator should be used to check this case.
			if (result != SerializationResult::Value) {
				return std::nullopt;
			}

			const auto strView = Convert::ToStringView(BitSerializer::Detail::UnwrapNullable(value));
			if (Convert::Utf::CountCodePoints(strView) >= mMinLength) {
				return std::nullopt;
			}

			if (mErrorMessage) {
				return mErrorMessage;
			}
			return "Length must be at least " + Convert::ToString(mMinLength);
		}

	private:
		size_t mMinLength;
		const char* mErrorMessage;
	};

	/**
	 * @brief Validates that a string contains at most the specified number of Unicode code points.
	 *
	 * `MaxSize` measures strings in character units, and containers by element count.
	 * This validator counts Unicode code points instead.
	 * UTF-8 sequences, UTF-16 surrogate pairs and UTF-32 code units are handled according to the string character type.
	 *
	 * The target must be a string-like type.
	 * Registered types (`BITSERIALIZER_DECLARE_STRING_TYPE`) and `std::basic_string_view` values are supported.
	 *
	 * For invalid UTF input, see the heuristic in `Convert::Utf::CountCodePoints`.
	 */
	class MaxLength
	{
	public:
		/**
		 * @param maxLength Maximum allowed number of Unicode code points.
		 * @param errorMessage Optional custom error message.
		 */
		constexpr MaxLength(const size_t maxLength, const char* errorMessage = nullptr) noexcept
			: mMaxLength(maxLength)
			, mErrorMessage(errorMessage)
		{ }

		template <class TValue>
		std::optional<std::string> operator()(const TValue& value, SerializationResult result) const
		{
			using TActual = BitSerializer::Detail::nullable_value_t<TValue>;
			static_assert(Convert::Detail::is_string_like_v<TActual>,
				"BitSerializer. 'MaxLength' validator can only be used for string-like types.");

			// Automatically pass if value is not loaded. "Required" validator should be used to check this case.
			if (result != SerializationResult::Value) {
				return std::nullopt;
			}

			const auto strView = Convert::ToStringView(BitSerializer::Detail::UnwrapNullable(value));
			if (Convert::Utf::CountCodePoints(strView) <= mMaxLength) {
				return std::nullopt;
			}

			if (mErrorMessage) {
				return mErrorMessage;
			}
			return "Length must not exceed " + Convert::ToString(mMaxLength);
		}

	private:
		size_t mMaxLength;
		const char* mErrorMessage;
	};

	/**
	 * @brief Validates that a string contains a valid email address.
	 *
	 * Supports most common formats defined by RFC 5322, excluding quoted strings,
	 * comments, SMTPUTF8 extensions, and IP addresses in the domain part.
	 */
	class Email
	{
	public:
		/**
		 * @param errorMessage Optional custom error message.
		 */
		constexpr explicit Email(const char* errorMessage = "Invalid email format") noexcept
			: mErrorMessage(errorMessage)
		{ }

		template <typename T, std::enable_if_t<Convert::Detail::is_convertible_to_string_view_v<BitSerializer::Detail::nullable_value_t<T>>, int> = 0>
		std::optional<std::string> operator() (const T& value, SerializationResult result) const
		{
			// Automatically pass if value is not loaded. "Required" validator should be used to check this case.
			if (result != SerializationResult::Value) {
				return std::nullopt;
			}

			constexpr int localPartMaxSize = 64;
			constexpr int domainPartMaxSize = 255;
			constexpr int domainPartLabelMaxSize = 63;
			static constexpr uint8_t allowedLocalPartChars[127]{
				0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,33,0,35,36,37,38,39,0,0,42,43,0,45,0,47,48,49,50,51,52,53,54,55,56,57,0,0,0,61,0,63,0,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,0,0,0,94,95,96,97,98,99,100,101,102,103,104,105,106,107,108,109,110,111,112,113,114,115,116,117,118,119,120,121,122,123,124,125,126
			};

			bool isValid = true, isLocalPart = true;
			int currentLabelSize = 0, startDomainPos = 0, lastDotPos = -1;
			const auto str = Convert::ToStringView(BitSerializer::Detail::UnwrapNullable(value));
			const auto strSize = static_cast<int>(str.size());
			using char_type = std::make_unsigned_t<typename decltype(str)::value_type>;
			for (int i = 0; i < strSize && isValid; ++i)
			{
				++currentLabelSize;
				if (const char_type ch = static_cast<char_type>(str[i]); ch == '.')
				{
					// The dot cannot be first, last or appear consecutively
					if (lastDotPos + 1 == i || strSize - 1 == i)
					{
						isValid = false;
					}
					lastDotPos = i;
					currentLabelSize = 0;
				}
				else
				{
					if (isLocalPart)
					{
						if (ch == '@')
						{
							isLocalPart = false;
							startDomainPos = i + 1;
							currentLabelSize = 0;
							// Check max local part size, dot cannot be last
							if (i > localPartMaxSize || lastDotPos + 1 == i)
							{
								isValid = false;
							}
						}
						else if (ch >= sizeof(allowedLocalPartChars) || allowedLocalPartChars[ch] == 0)
						{
							isValid = false;
						}
					}
					else
					{
						if (ch == '-')
						{
							// Label can't start or end with hyphen
							if (currentLabelSize == 1 || i + 1 == strSize || str.substr(static_cast<size_t>(i) + 1, 1).front() == '.')
							{
								isValid = false;
							}
						}
						else if (ch >= '0' && ch <= '9')
						{
							// Label can't start with digit
							if (currentLabelSize == 1)
							{
								isValid = false;
							}
						}
						else if (ch < 'A' || ch > 'z' || (ch > 'Z' && ch < 'a'))
						{
							isValid = false;
						}
						// Check max label size
						if (currentLabelSize > domainPartLabelMaxSize)
						{
							isValid = false;
						}
					}
				}
			}

			// Does not contain @ sign, the domain part is missing, or it is too long
			if (isLocalPart || startDomainPos == strSize || strSize - startDomainPos > domainPartMaxSize)
			{
				isValid = false;
			}

			return isValid ? std::nullopt : std::make_optional(mErrorMessage);
		}

	private:
		const char* mErrorMessage;
	};

	/**
	 * @brief Validates that a string matches a phone number pattern.
	 *
	 * Allows an optional '+' prefix (controlled by `plusRequired`), parentheses, spaces, and dashes.
	 * With the default settings: "+1 (800) 123-45-67", "+44 20 7123 1234".
	 * With `plusRequired = false`: "800 123 4567", "(800)123-4567".
	 */
	class PhoneNumber
	{
	public:
		/**
		 * @param minDigits Minimum number of digits required.
		 * @param maxDigits Maximum number of digits allowed.
		 * @param plusRequired Whether a leading '+' is mandatory.
		 * @param errorMessage Optional custom error message.
		 */
		constexpr PhoneNumber(size_t minDigits = 7, size_t maxDigits = 15, bool plusRequired = true, const char* errorMessage = nullptr) noexcept
			: mMinDigits(minDigits)
			, mMaxDigits(maxDigits)
			, mPlusRequired(plusRequired)
			, mErrorMessage(errorMessage)
		{ }

		template <typename T, std::enable_if_t<Convert::Detail::is_convertible_to_string_view_v<BitSerializer::Detail::nullable_value_t<T>>, int> = 0>
		std::optional<std::string> operator()(const T& value, SerializationResult result) const
		{
			// Automatically pass if value is not loaded. "Required" validator should be used to check this case.
			if (result != SerializationResult::Value) {
				return std::nullopt;
			}

			bool hasPlus = false;
			bool inParenthesis = false;
			bool lastWasDigit = false;
			size_t digitCount = 0;
			const char* error = nullptr;

			const auto str = Convert::ToStringView(BitSerializer::Detail::UnwrapNullable(value));
			const size_t strSize = str.size();

			using char_type = std::make_unsigned_t<typename decltype(str)::value_type>;
			for (size_t i = 0; i < strSize && !error; ++i)
			{
				if (const char_type ch = static_cast<char_type>(str[i]); digitCount == 0 && ch == '+') {
					hasPlus = true;
				}
				else if (ch >= '0' && ch <= '9')
				{
					++digitCount;
					lastWasDigit = true;
				}
				else if (ch != ' ')
				{
					if (ch == '-')
					{
						if (!lastWasDigit || i + 1 == strSize) {
							error = "Dashes must be used to separate number groups";
						}
					}
					else if (ch == '(')
					{
						if (inParenthesis) {
							error = "Phone must not contain nested parentheses";
						}
						inParenthesis = true;
					}
					else if (ch == ')')
					{
						if (inParenthesis && lastWasDigit) {
							inParenthesis = false;
						}
						else {
							error = "Closing parenthesis ')' is in wrong position";
						}
					}
					else {
						error = "Phone contains invalid characters";
					}
					lastWasDigit = false;
				}
			}

			if (mPlusRequired && !hasPlus) {
				error = "Phone number must start with '+'";
			}

			if (inParenthesis) {
				error = "Missing closing parenthesis ')'";
			}

			if (error) {
				return std::make_optional<std::string>(mErrorMessage ? mErrorMessage : error);
			}

			if (digitCount < mMinDigits || digitCount > mMaxDigits)
			{
				if (mMinDigits == mMaxDigits) {
					return mErrorMessage ? mErrorMessage : std::make_optional<std::string>("Phone must contain exactly " + Convert::ToString(mMinDigits) + " digits");
				}
				return mErrorMessage ? mErrorMessage : std::make_optional<std::string>("Phone must contain "
					+ Convert::ToString(mMinDigits) + " to " + Convert::ToString(mMaxDigits) + " digits");
			}
			return std::nullopt;
		}

	private:
		size_t mMinDigits;
		size_t mMaxDigits;
		bool mPlusRequired;
		const char* mErrorMessage;
	};

	/**
	 * @brief Validates the canonical textual form of a UUID (8-4-4-4-12 hex digits with hyphens).
	 *
	 * This checks the RFC 4122/9562 textual layout only. The version and variant bits are not
	 * validated; use a dedicated UUID library if semantic UUID validation is required.
	 */
	class Uuid
	{
	public:
		explicit Uuid(const char* errorMessage = "Invalid UUID format")
			: mErrorMessage(errorMessage)
		{ }

		template <typename TContainer>
		[[nodiscard]] std::optional<std::string> operator()(const TContainer& value, SerializationResult result) const
		{
			if (result != SerializationResult::Value) {
				return std::nullopt;
			}

			const auto& actual = BitSerializer::Detail::UnwrapNullable(value);
			using TActual = std::remove_cv_t<std::remove_reference_t<decltype(actual)>>;
			if constexpr (Convert::Detail::is_convertible_to_string_view_v<TActual>) {
				return ValidateString(Convert::ToStringView(actual));
			}
			else {
				return ValidateString(actual);
			}
		}

	private:
		template <typename TString>
		[[nodiscard]] std::optional<std::string> ValidateString(const TString& str) const
		{
			// UUID must be exactly 36 characters: 8-4-4-4-12 + 4 hyphens
			if (str.size() != 36) {
				return mErrorMessage;
			}

			for (size_t i = 0; i < 36; ++i)
			{
				if (i == 8 || i == 13 || i == 18 || i == 23)
				{
					if (!IsHyphen(str[i])) {
						return mErrorMessage;
					}
				}
				else if (!IsHexDigit(str[i])) {
					return mErrorMessage;
				}
			}
			return std::nullopt;
		}

		template <typename TChar>
		static constexpr bool IsHyphen(TChar c) noexcept {
			return c == static_cast<TChar>('-');
		}

		template <typename TChar>
		static constexpr bool IsHexDigit(TChar c) noexcept
		{
			return (c >= static_cast<TChar>('0') && c <= static_cast<TChar>('9')) ||
				(c >= static_cast<TChar>('a') && c <= static_cast<TChar>('f')) ||
				(c >= static_cast<TChar>('A') && c <= static_cast<TChar>('F'));
		}

		const char* mErrorMessage;
	};

	/**
	 * @brief Validates that all elements of a container are unique.
	 *
	 * Elements are compared with `operator==`; duplicates are reported as a validation error.
	 * The check is O(n^2) and is intended for typically small arrays and containers.
	 */
	class Unique
	{
	public:
		/**
		 * @param errorMessage Optional custom error message.
		 */
		constexpr explicit Unique(const char* errorMessage = Detail::UniqueDefaultErrorMessage) noexcept
			: mErrorMessage(errorMessage)
		{ }

		template <class TValue>
		std::optional<std::string> operator()(const TValue& value, SerializationResult result) const
		{
			using TActual = BitSerializer::Detail::nullable_value_t<TValue>;
			static_assert(is_iterable_v<TActual>,
				"BitSerializer. 'Unique' validator can only be used for iterable container types.");

			// Automatically pass if value is not loaded. "Required" validator should be used to check this case.
			if (result != SerializationResult::Value) {
				return std::nullopt;
			}

			const auto& actual = BitSerializer::Detail::UnwrapNullable(value);
			const auto endIt = std::end(actual);
			for (auto it = std::begin(actual); it != endIt; ++it)
			{
				auto nextIt = it;
				for (++nextIt; nextIt != endIt; ++nextIt)
				{
					if (*it == *nextIt) {
						return mErrorMessage ? mErrorMessage : Detail::UniqueDefaultErrorMessage;
					}
				}
			}
			return std::nullopt;
		}

	private:
		const char* mErrorMessage;
	};
}


// ToDo: remove in the future versions
namespace BitSerializer
{
	template <class TValue>
	class Range : public Validate::Range<TValue>
	{
	public:
		[[deprecated("Moved into sub-namespace `BitSerializer::Validate`")]]
		constexpr Range(const TValue& min, const TValue& max, const char* errorMessage = nullptr)
			: Validate::Range<TValue>(min, max, errorMessage)
		{ }
	};

	[[deprecated("Moved into sub-namespace `BitSerializer::Validate`")]]
	typedef Validate::MinSize MinSize; // NOLINT(modernize-use-using)

	[[deprecated("Moved into sub-namespace `BitSerializer::Validate`")]]
	typedef Validate::MaxSize MaxSize; // NOLINT(modernize-use-using)

	[[deprecated("Moved into sub-namespace `BitSerializer::Validate`")]]
	typedef Validate::Email Email; // NOLINT(modernize-use-using)

	[[deprecated("Moved into sub-namespace `BitSerializer::Validate`")]]
	typedef Validate::PhoneNumber PhoneNumber; // NOLINT(modernize-use-using)
}
