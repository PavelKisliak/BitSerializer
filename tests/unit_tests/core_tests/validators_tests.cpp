/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include <gtest/gtest.h>
#include <array>
#include <limits>
#include <list>
#include <memory>
#include <regex>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#include "bitserializer/validate.h"
#include "bitserializer/validate/std/regex.h"
#include "testing_tools/string_like_test_types.h"

// NOLINTBEGIN(bugprone-unchecked-optional-access)

using namespace BitSerializer;

namespace
{
	struct ThrowingComparable
	{
		int Value;
	};

	bool operator<(const ThrowingComparable&, const ThrowingComparable&)
	{
		throw std::runtime_error("Comparison failed");
	}

	struct ThrowingGreaterComparable
	{
		int Value;
	};

	bool operator>(const ThrowingGreaterComparable&, const ThrowingGreaterComparable&)
	{
		throw std::runtime_error("Comparison failed");
	}

	struct CustomNullableInt
	{
		std::optional<int> value;

		explicit operator bool() const noexcept { return value.has_value(); }
		int& operator*() noexcept { return *value; }
		const int& operator*() const noexcept { return *value; }
	};

	template <typename TValidator, typename TValue>
	void ExpectValidatorSkipsNonValueStatuses(const TValidator& validator, const TValue& value)
	{
		EXPECT_FALSE(validator(value, SerializationResult::Absent).has_value());
		EXPECT_FALSE(validator(value, SerializationResult::Null).has_value());
		EXPECT_FALSE(validator(value, SerializationResult::Mismatch).has_value());
		EXPECT_FALSE(validator(value, SerializationResult::Overflow).has_value());
	}
}

//-----------------------------------------------------------------------------
// Tests for 'Required' validator
//-----------------------------------------------------------------------------
TEST(ValidatorRequired, ShouldNotReturnErrorIfValueIsLoaded)
{
	// Arrange
	const auto validator = Validate::Required();

	// Act
	const auto result = validator(10, SerializationResult::Value);

	// Assert
	EXPECT_FALSE(result.has_value());
}

TEST(ValidatorRequired, ShouldReturnErrorIfValueIsAbsent)
{
	// Arrange
	const auto validator = Validate::Required();

	// Act
	const auto result = validator(0, SerializationResult::Absent);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Value is required", result.value());
}

TEST(ValidatorRequired, ShouldReturnErrorIfValueIsMismatched)
{
	// Arrange
	const auto validator = Validate::Required();

	// Act
	const auto result = validator(0, SerializationResult::Mismatch);
	const auto overflowResult = validator(0, SerializationResult::Overflow);

	// Assert
	ASSERT_TRUE(result.has_value());
	ASSERT_TRUE(overflowResult.has_value());
	EXPECT_EQ("Value is required", result.value());
}

TEST(ValidatorRequired, ShouldReturnCustomErrorMessage)
{
	// Arrange
	const auto validator = Validate::Required("Custom error message");

	// Act
	const auto result = validator(0, SerializationResult::Absent);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Custom error message", result.value());
}

TEST(ValidatorRequired, ShouldCheckSerializationStatusForOptional)
{
	// Arrange
	const auto validator = Validate::Required();
	const std::optional<int> emptyValue;

	// Act / Assert
	EXPECT_TRUE(validator(emptyValue, SerializationResult::Absent).has_value());
	EXPECT_TRUE(validator(emptyValue, SerializationResult::Mismatch).has_value());
	EXPECT_TRUE(validator(emptyValue, SerializationResult::Overflow).has_value());
	EXPECT_FALSE(validator(emptyValue, SerializationResult::Null).has_value());
	EXPECT_FALSE(validator(emptyValue, SerializationResult::Value).has_value());
}

TEST(ValidatorRequired, ShouldAcceptNullForNullableTypes)
{
	// Arrange
	const auto validator = Validate::Required();
	const std::optional<int> optionalValue;
	const std::shared_ptr<int> sharedValue;
	const std::unique_ptr<int> uniqueValue;
	const CustomNullableInt customValue;

	// Act / Assert
	EXPECT_FALSE(validator(optionalValue, SerializationResult::Null).has_value());
	EXPECT_FALSE(validator(sharedValue, SerializationResult::Null).has_value());
	EXPECT_FALSE(validator(uniqueValue, SerializationResult::Null).has_value());
	EXPECT_FALSE(validator(customValue, SerializationResult::Null).has_value());
}

TEST(ValidatorRequired, ShouldRejectNullForNonNullableTypes)
{
	// Arrange
	const auto validator = Validate::Required();

	// Act / Assert
	EXPECT_TRUE(validator(0, SerializationResult::Null).has_value());
	EXPECT_TRUE(validator(std::string(), SerializationResult::Null).has_value());
}

//-----------------------------------------------------------------------------
// Tests for 'NotNull' validator
//-----------------------------------------------------------------------------
TEST(ValidatorNotNull, ShouldNotReturnErrorForValue)
{
	// Arrange
	const auto validator = Validate::NotNull();

	// Act / Assert
	EXPECT_FALSE(validator(10, SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::optional<int>(10), SerializationResult::Value).has_value());
}

TEST(ValidatorNotNull, ShouldNotReturnErrorForAbsentAndNonValueStatuses)
{
	// Arrange
	const auto validator = Validate::NotNull();

	// Act / Assert
	EXPECT_FALSE(validator(0, SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::optional<int>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(0, SerializationResult::Mismatch).has_value());
	EXPECT_FALSE(validator(std::optional<int>(), SerializationResult::Mismatch).has_value());
	EXPECT_FALSE(validator(0, SerializationResult::Overflow).has_value());
	EXPECT_FALSE(validator(std::optional<int>(), SerializationResult::Overflow).has_value());
}

TEST(ValidatorNotNull, ShouldReturnErrorForNull)
{
	// Arrange
	const auto validator = Validate::NotNull();

	// Act / Assert
	EXPECT_TRUE(validator(0, SerializationResult::Null).has_value());
	EXPECT_TRUE(validator(std::optional<int>(), SerializationResult::Null).has_value());
	EXPECT_TRUE(validator(std::shared_ptr<int>(), SerializationResult::Null).has_value());
	EXPECT_TRUE(validator(std::unique_ptr<int>(), SerializationResult::Null).has_value());
	EXPECT_TRUE(validator(CustomNullableInt(), SerializationResult::Null).has_value());
}

TEST(ValidatorNotNull, ShouldReturnCustomErrorMessage)
{
	// Arrange
	const auto validator = Validate::NotNull("Custom error message");

	// Act
	const auto result = validator(0, SerializationResult::Null);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Custom error message", result.value());
}

//-----------------------------------------------------------------------------
// Tests for 'GreaterThan' validator
//-----------------------------------------------------------------------------
TEST(ValidatorGreaterThan, ShouldAlwaysPassIfValueIsNotLoaded)
{
	// Arrange
	const auto validator = Validate::GreaterThan(10);

	// Act
	const auto result = validator(0, SerializationResult::Absent);

	// Assert
	EXPECT_FALSE(result.has_value());
}

TEST(ValidatorGreaterThan, ShouldPassWhenValueIsGreater)
{
	// Arrange
	const auto validator = Validate::GreaterThan(1.0f);

	// Act
	const auto result = validator(1.1f, SerializationResult::Value);

	// Assert
	EXPECT_FALSE(result.has_value());
}

TEST(ValidatorGreaterThan, ShouldNotTruncateMixedTypeValue)
{
	// Arrange
	const auto validator = Validate::GreaterThan(10);

	// Act
	const auto errorResult = validator(9.5, SerializationResult::Value);

	// Assert
	EXPECT_FALSE(validator(10.5, SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::optional<double>(10.5), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::make_shared<float>(10.5f), SerializationResult::Value).has_value());

	ASSERT_TRUE(errorResult.has_value());
	EXPECT_EQ("Value must be greater than 10", errorResult.value());
}

TEST(ValidatorGreaterThan, ShouldCompareMixedChronoDurationsWithoutTruncation)
{
	// Arrange
	const auto validator = Validate::GreaterThan(std::chrono::seconds(1));

	// Act / Assert
	EXPECT_FALSE(validator(std::chrono::milliseconds(1500), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::chrono::milliseconds(500), SerializationResult::Value).has_value());
}

TEST(ValidatorGreaterThan, ShouldCompareMixedSignednessWithoutWraparound)
{
	// Arrange
	const auto negativeThreshold = Validate::GreaterThan(-1);
	const auto positiveThreshold = Validate::GreaterThan(0u);

	// Act / Assert
	EXPECT_FALSE(negativeThreshold(0u, SerializationResult::Value).has_value());
	EXPECT_FALSE(negativeThreshold(std::numeric_limits<unsigned>::max(), SerializationResult::Value).has_value());

	EXPECT_TRUE(positiveThreshold(-1, SerializationResult::Value).has_value());
	EXPECT_FALSE(positiveThreshold(1, SerializationResult::Value).has_value());
}

TEST(ValidatorGreaterThan, ShouldSupportNonArithmeticTypes)
{
	// Arrange
	const auto validator = Validate::GreaterThan(std::string("b"));

	// Act / Assert
	EXPECT_FALSE(validator(std::string("c"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::string("a"), SerializationResult::Value).has_value());
}

TEST(ValidatorGreaterThan, ShouldRejectNaN)
{
	// Arrange
	const auto validator = Validate::GreaterThan(1.0);

	// Act / Assert
	EXPECT_TRUE(validator(std::numeric_limits<double>::quiet_NaN(), SerializationResult::Value).has_value());
}

TEST(ValidatorGreaterThan, ShouldReturnErrorWhenValueIsEqual)
{
	// Arrange
	const auto validator = Validate::GreaterThan(100);

	// Act
	const auto result = validator(100, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Value must be greater than 100", result.value());
}

TEST(ValidatorGreaterThan, ShouldReturnCustomErrorMessage)
{
	// Arrange
	const auto validator = Validate::GreaterThan(11, "Custom error message");

	// Act
	const auto result = validator(10, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Custom error message", result.value());
}

TEST(ValidatorGreaterThan, ShouldSupportOptionalAndSmartPointers)
{
	// Arrange
	const auto validator = Validate::GreaterThan(10);

	// Act / Assert
	EXPECT_FALSE(validator(std::optional<int>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::optional<int>(11), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::optional<int>(10), SerializationResult::Value).has_value());

	EXPECT_FALSE(validator(std::shared_ptr<int>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::make_shared<int>(11), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::make_shared<int>(10), SerializationResult::Value).has_value());
}

//-----------------------------------------------------------------------------
// Tests for 'GreaterThanOrEqual' validator
//-----------------------------------------------------------------------------
TEST(ValidatorGreaterThanOrEqual, ShouldAlwaysPassIfValueIsNotLoaded)
{
	// Arrange
	const auto validator = Validate::GreaterThanOrEqual(10);

	// Act
	const auto result = validator(0, SerializationResult::Absent);

	// Assert
	EXPECT_FALSE(result.has_value());
}

TEST(ValidatorGreaterThanOrEqual, ShouldPassWhenValueIsGreater)
{
	// Arrange
	const auto validator = Validate::GreaterThanOrEqual(1.0f);

	// Act
	const auto result = validator(1.1f, SerializationResult::Value);

	// Assert
	EXPECT_FALSE(result.has_value());
}

TEST(ValidatorGreaterThanOrEqual, ShouldPassWhenValueIsEqual)
{
	// Arrange
	const auto validator = Validate::GreaterThanOrEqual(std::chrono::seconds(500));

	// Act
	const auto result = validator(std::chrono::seconds(500), SerializationResult::Value);

	// Assert
	EXPECT_FALSE(result.has_value());
}

TEST(ValidatorGreaterThanOrEqual, ShouldCompareMixedSignednessWithoutWraparound)
{
	// Arrange
	const auto validator = Validate::GreaterThanOrEqual(-1);

	// Act / Assert
	EXPECT_FALSE(validator(0u, SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::numeric_limits<unsigned>::max(), SerializationResult::Value).has_value());
}

TEST(ValidatorGreaterThanOrEqual, ShouldRejectNaN)
{
	// Arrange
	const auto validator = Validate::GreaterThanOrEqual(1.0);

	// Act / Assert
	EXPECT_TRUE(validator(std::numeric_limits<double>::quiet_NaN(), SerializationResult::Value).has_value());
}

TEST(ValidatorGreaterThanOrEqual, ShouldReturnErrorWhenValueIsLess)
{
	// Arrange
	const auto validator = Validate::GreaterThanOrEqual(100);

	// Act
	const auto result = validator(99, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Value must be greater than or equal to 100", result.value());
}

TEST(ValidatorGreaterThanOrEqual, ShouldReturnCustomErrorMessage)
{
	// Arrange
	const auto validator = Validate::GreaterThanOrEqual(11, "Custom error message");

	// Act
	const auto result = validator(10, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Custom error message", result.value());
}

//-----------------------------------------------------------------------------
// Tests for 'LessThan' validator
//-----------------------------------------------------------------------------
TEST(ValidatorLessThan, ShouldAlwaysPassIfValueIsNotLoaded)
{
	// Arrange
	const auto validator = Validate::LessThan(10);

	// Act
	const auto result = validator(0, SerializationResult::Absent);

	// Assert
	EXPECT_FALSE(result.has_value());
}

TEST(ValidatorLessThan, ShouldPassWhenValueIsLess)
{
	// Arrange
	const auto validator = Validate::LessThan(1.0f);

	// Act
	const auto result = validator(0.9f, SerializationResult::Value);

	// Assert
	EXPECT_FALSE(result.has_value());
}

TEST(ValidatorLessThan, ShouldCompareMixedSignednessWithoutWraparound)
{
	// Arrange
	const auto validator = Validate::LessThan(-1);

	// Act / Assert
	EXPECT_TRUE(validator(0u, SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::numeric_limits<unsigned>::max(), SerializationResult::Value).has_value());
}

TEST(ValidatorLessThan, ShouldRejectNaN)
{
	// Arrange
	const auto validator = Validate::LessThan(1.0);

	// Act / Assert
	EXPECT_TRUE(validator(std::numeric_limits<double>::quiet_NaN(), SerializationResult::Value).has_value());
}

TEST(ValidatorLessThan, ShouldReturnErrorWhenValueIsEqual)
{
	// Arrange
	const auto validator = Validate::LessThan(100);

	// Act
	const auto result = validator(100, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Value must be less than 100", result.value());
}

TEST(ValidatorLessThan, ShouldReturnCustomErrorMessage)
{
	// Arrange
	const auto validator = Validate::LessThan(9, "Custom error message");

	// Act
	const auto result = validator(10, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Custom error message", result.value());
}

//-----------------------------------------------------------------------------
// Tests for 'LessThanOrEqual' validator
//-----------------------------------------------------------------------------
TEST(ValidatorLessThanOrEqual, ShouldAlwaysPassIfValueIsNotLoaded)
{
	// Arrange
	const auto validator = Validate::LessThanOrEqual(10);

	// Act
	const auto result = validator(0, SerializationResult::Absent);

	// Assert
	EXPECT_FALSE(result.has_value());
}

TEST(ValidatorLessThanOrEqual, ShouldPassWhenValueIsLess)
{
	// Arrange
	const auto validator = Validate::LessThanOrEqual(1.0f);

	// Act
	const auto result = validator(0.9f, SerializationResult::Value);

	// Assert
	EXPECT_FALSE(result.has_value());
}

TEST(ValidatorLessThanOrEqual, ShouldPassWhenValueIsEqual)
{
	// Arrange
	const auto validator = Validate::LessThanOrEqual(std::chrono::nanoseconds(500));

	// Act
	const auto result = validator(std::chrono::nanoseconds(500), SerializationResult::Value);

	// Assert
	EXPECT_FALSE(result.has_value());
}

TEST(ValidatorLessThanOrEqual, ShouldNotTruncateMixedTypeValue)
{
	// Arrange
	const auto validator = Validate::LessThanOrEqual(10);

	// Act
	const auto errorResult = validator(10.5, SerializationResult::Value);

	// Assert
	EXPECT_FALSE(validator(9.5, SerializationResult::Value).has_value());

	ASSERT_TRUE(errorResult.has_value());
	EXPECT_EQ("Value must be less than or equal to 10", errorResult.value());
}

TEST(ValidatorLessThanOrEqual, ShouldCompareMixedChronoDurationsWithoutTruncation)
{
	// Arrange
	const auto validator = Validate::LessThanOrEqual(std::chrono::seconds(1));

	// Act / Assert
	EXPECT_TRUE(validator(std::chrono::milliseconds(1500), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::chrono::milliseconds(500), SerializationResult::Value).has_value());
}

TEST(ValidatorLessThanOrEqual, ShouldCompareMixedSignednessWithoutWraparound)
{
	// Arrange
	const auto validator = Validate::LessThanOrEqual(-1);

	// Act / Assert
	EXPECT_TRUE(validator(0u, SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::numeric_limits<unsigned>::max(), SerializationResult::Value).has_value());
}

TEST(ValidatorLessThanOrEqual, ShouldRejectNaN)
{
	// Arrange
	const auto validator = Validate::LessThanOrEqual(1.0);

	// Act / Assert
	EXPECT_TRUE(validator(std::numeric_limits<double>::quiet_NaN(), SerializationResult::Value).has_value());
}

TEST(ValidatorLessThanOrEqual, ShouldReturnErrorWhenValueIsGreater)
{
	// Arrange
	const auto validator = Validate::LessThanOrEqual(100);

	// Act
	const auto result = validator(101, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Value must be less than or equal to 100", result.value());
}

TEST(ValidatorLessThanOrEqual, ShouldReturnCustomErrorMessage)
{
	// Arrange
	const auto validator = Validate::LessThanOrEqual(9, "Custom error message");

	// Act
	const auto result = validator(10, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Custom error message", result.value());
}

TEST(ValidatorLessThanOrEqual, ShouldSupportOptionalAndSmartPointers)
{
	// Arrange
	const auto validator = Validate::LessThanOrEqual(10);

	// Act / Assert
	EXPECT_FALSE(validator(std::optional<int>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::optional<int>(10), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::optional<int>(11), SerializationResult::Value).has_value());

	EXPECT_FALSE(validator(std::shared_ptr<int>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::make_shared<int>(10), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::make_shared<int>(11), SerializationResult::Value).has_value());
}

//-----------------------------------------------------------------------------
// Tests for 'Range' validator
//-----------------------------------------------------------------------------
TEST(ValidatorRange, ShouldAlwaysPassIfValueIsNotLoaded)
{
	// Arrange
	const auto validator = Validate::Range(10, 20);

	// Act
	const auto result = validator(0, SerializationResult::Absent);

	// Assert
	EXPECT_FALSE(result.has_value());
}

TEST(ValidatorRange, ShouldNotReturnErrorIfValueIsInRangeLoaded)
{
	// Arrange
	const auto validator = Validate::Range(1, 1);

	// Act
	const auto result = validator(1, SerializationResult::Value);

	// Assert
	EXPECT_FALSE(result.has_value());
}

TEST(ValidatorRange, ShouldNotTruncateMixedTypeValue)
{
	// Arrange
	const auto validator = Validate::Range(1, 2);

	// Act / Assert
	EXPECT_FALSE(validator(1.5f, SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(2.5f, SerializationResult::Value).has_value());
}

TEST(ValidatorRange, ShouldCompareMixedChronoDurationsWithoutTruncation)
{
	// Arrange
	const auto validator = Validate::Range(std::chrono::seconds(1), std::chrono::seconds(2));

	// Act / Assert
	EXPECT_FALSE(validator(std::chrono::milliseconds(1500), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::chrono::milliseconds(2500), SerializationResult::Value).has_value());
}

TEST(ValidatorRange, ShouldCompareMixedSignednessWithoutWraparound)
{
	// Arrange
	const auto signedRange = Validate::Range(-1, 10);
	const auto unsignedRange = Validate::Range(0u, 10u);

	// Act / Assert
	EXPECT_FALSE(signedRange(0u, SerializationResult::Value).has_value());
	EXPECT_TRUE(signedRange(std::numeric_limits<unsigned>::max(), SerializationResult::Value).has_value());

	EXPECT_TRUE(unsignedRange(-1, SerializationResult::Value).has_value());
	EXPECT_FALSE(unsignedRange(1, SerializationResult::Value).has_value());
}

TEST(ValidatorRange, ShouldReturnErrorIfValueIsLessThanMin)
{
	// Arrange
	const auto validator = Validate::Range(10, 20);

	// Act
	const auto result = validator(9, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_FALSE(result->empty());
}

TEST(ValidatorRange, ShouldReturnErrorIfValueIsGreaterThanMax)
{
	// Arrange
	const auto validator = Validate::Range(10, 20);

	// Act
	const auto result = validator(21, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_FALSE(result->empty());
}

TEST(ValidatorRange, ShouldReturnCustomErrorMessage)
{
	// Arrange
	const auto validator = Validate::Range(1, 2, "Custom error message");

	// Act
	const auto result = validator(3, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Custom error message", result.value());
}

TEST(ValidatorRange, ShouldSupportOptionalAndSmartPointers)
{
	// Arrange
	const auto validator = Validate::Range(10, 20);

	// Act / Assert
	EXPECT_FALSE(validator(std::optional<int>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::optional<int>(10), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::optional<int>(20), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::optional<int>(9), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::optional<int>(21), SerializationResult::Value).has_value());

	EXPECT_FALSE(validator(std::shared_ptr<int>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::make_shared<int>(15), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::make_shared<int>(21), SerializationResult::Value).has_value());
}

//-----------------------------------------------------------------------------
// Tests for 'MultipleOf' validator
//-----------------------------------------------------------------------------
TEST(ValidatorMultipleOf, ShouldAlwaysPassIfValueIsNotLoaded)
{
	// Arrange
	const auto validator = Validate::MultipleOf(10);

	// Act / Assert
	EXPECT_FALSE(validator(0, SerializationResult::Absent));
}

TEST(ValidatorMultipleOf, ShouldValidateIntegerValues)
{
	// Arrange
	const auto validator = Validate::MultipleOf(100ULL);

	// Act / Assert
	EXPECT_FALSE(validator(100ULL, SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(1000ULL, SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(18446744073709551600ULL, SerializationResult::Value).has_value());

	EXPECT_TRUE(validator(1ULL, SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(99ULL, SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(101ULL, SerializationResult::Value).has_value());
}

TEST(ValidatorMultipleOf, ShouldValidateFloatValues)
{
	// Arrange
	const auto validator = Validate::MultipleOf(0.1f);

	// Act / Assert
	EXPECT_FALSE(validator(0.3f, SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(0.6f, SerializationResult::Value).has_value());

	EXPECT_TRUE(validator(0.35f, SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(0.67f, SerializationResult::Value).has_value());
}

TEST(ValidatorMultipleOf, ShouldValidateDoubleValues)
{
	// Arrange
	const auto validator = Validate::MultipleOf(0.01);

	// Act / Assert
	EXPECT_FALSE(validator(1.00, SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(1.99, SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(0.01, SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(1234.56, SerializationResult::Value).has_value());

	EXPECT_TRUE(validator(1.995, SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(0.001, SerializationResult::Value).has_value());
}

TEST(ValidatorMultipleOf, ShouldValidateWithNegativeDivisor)
{
	auto validator = Validate::MultipleOf(-5);

	// Act / Assert
	EXPECT_FALSE(validator(10, SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(-10, SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(0, SerializationResult::Value).has_value());

	EXPECT_TRUE(validator(7, SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(-7, SerializationResult::Value).has_value());
}

TEST(ValidatorMultipleOf, ShouldValidateWithNegativeFloatDivisor)
{
	const auto validator = Validate::MultipleOf(-0.5);

	EXPECT_FALSE(validator(1.0, SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(-1.5, SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(0.75, SerializationResult::Value).has_value());
}

TEST(ValidatorMultipleOf, ShouldThrowsExceptionWhenZeroDivisor)
{
	EXPECT_THROW(Validate::MultipleOf(0), std::invalid_argument);
	EXPECT_THROW(Validate::MultipleOf(0U), std::invalid_argument);
}

TEST(ValidatorMultipleOf, ShouldThrowsExceptionWhenSmallDivisor)
{
	EXPECT_THROW(Validate::MultipleOf(std::numeric_limits<float>::epsilon() / 2.0f), std::invalid_argument);
	EXPECT_THROW(Validate::MultipleOf(std::numeric_limits<double>::epsilon() / 2.0), std::invalid_argument);
}

TEST(ValidatorMultipleOf, ShouldReturnCustomErrorMessage)
{
	// Arrange
	const auto validator = Validate::MultipleOf(5, "Value must be multiple of 5 cents");

	// Act
	auto result2 = validator(7, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result2.has_value());
	EXPECT_EQ(result2.value(), "Value must be multiple of 5 cents");
}

TEST(ValidatorMultipleOf, ShouldSupportMixedTypes)
{
	// A fractional divisor with an integer value
	const auto fractional = Validate::MultipleOf(0.5);
	EXPECT_FALSE(fractional(3, SerializationResult::Value).has_value());
	EXPECT_FALSE(fractional(7, SerializationResult::Value).has_value());
	EXPECT_FALSE(fractional(std::optional<int>(7), SerializationResult::Value).has_value());
	EXPECT_TRUE(fractional(3.25f, SerializationResult::Value).has_value());

	// A narrow value with a wider divisor
	const auto wide = Validate::MultipleOf(300);
	EXPECT_TRUE(wide(static_cast<int8_t>(44), SerializationResult::Value).has_value());
	EXPECT_TRUE(wide(std::optional<int8_t>(44), SerializationResult::Value).has_value());
	EXPECT_FALSE(wide(static_cast<int8_t>(0), SerializationResult::Value).has_value());

	// A negative divisor with an unsigned value
	const auto negative = Validate::MultipleOf(-2);
	EXPECT_FALSE(negative(4u, SerializationResult::Value).has_value());
	EXPECT_TRUE(negative(5u, SerializationResult::Value).has_value());
}

TEST(ValidatorMultipleOf, ShouldValidateMixedSignednessCorrectly)
{
	// Arrange
	const auto unsignedDivisor = Validate::MultipleOf(3u);
	const auto signedDivisor = Validate::MultipleOf(3);
	const auto negativeDivisor = Validate::MultipleOf(-3);

	// Act / Assert
	EXPECT_FALSE(unsignedDivisor(-3, SerializationResult::Value).has_value());
	EXPECT_TRUE(unsignedDivisor(-4, SerializationResult::Value).has_value());

	EXPECT_FALSE(signedDivisor(std::numeric_limits<unsigned>::max(), SerializationResult::Value).has_value());
	EXPECT_TRUE(signedDivisor(4u, SerializationResult::Value).has_value());

	EXPECT_FALSE(negativeDivisor(6u, SerializationResult::Value).has_value());
	EXPECT_TRUE(negativeDivisor(5u, SerializationResult::Value).has_value());
}

TEST(ValidatorMultipleOf, ShouldHandleExtremeIntegralValues)
{
	// Arrange
	const auto intMin = std::numeric_limits<int>::min();
	const auto int64Min = std::numeric_limits<long long>::min();

	const auto minDivisor = Validate::MultipleOf(intMin);
	const auto int64MinDivisor = Validate::MultipleOf(int64Min);
	const auto two = Validate::MultipleOf(2);
	const auto three = Validate::MultipleOf(3);

	// Act / Assert
	EXPECT_FALSE(minDivisor(intMin, SerializationResult::Value).has_value());
	EXPECT_FALSE(minDivisor(0, SerializationResult::Value).has_value());
	EXPECT_TRUE(minDivisor(intMin + 1, SerializationResult::Value).has_value());

	EXPECT_FALSE(int64MinDivisor(int64Min, SerializationResult::Value).has_value());
	EXPECT_FALSE(int64MinDivisor(0, SerializationResult::Value).has_value());
	EXPECT_TRUE(int64MinDivisor(int64Min + 1, SerializationResult::Value).has_value());

	EXPECT_FALSE(two(intMin, SerializationResult::Value).has_value());
	EXPECT_FALSE(two(int64Min, SerializationResult::Value).has_value());

	EXPECT_TRUE(three(intMin, SerializationResult::Value).has_value());
	EXPECT_TRUE(three(int64Min, SerializationResult::Value).has_value());
}

TEST(ValidatorMultipleOf, ShouldNotTruncateFloatingPointValueWithIntegerDivisor)
{
	// Arrange
	const auto validator = Validate::MultipleOf(5);

	// Act / Assert
	EXPECT_FALSE(validator(10.0, SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::optional<double>(10.0), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(10.5, SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::optional<double>(10.5), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::make_shared<float>(10.5f), SerializationResult::Value).has_value());

	const auto negative = Validate::MultipleOf(-5);
	EXPECT_FALSE(negative(-10.0, SerializationResult::Value).has_value());
	EXPECT_TRUE(negative(10.5, SerializationResult::Value).has_value());
}

TEST(ValidatorMultipleOf, ShouldSupportOptionalAndSmartPointers)
{
	// Arrange
	const auto validator = Validate::MultipleOf(5);

	// Act / Assert
	EXPECT_FALSE(validator(std::optional<int>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::optional<int>(15), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::optional<int>(16), SerializationResult::Value).has_value());

	EXPECT_FALSE(validator(std::shared_ptr<int>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::make_shared<int>(15), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::make_shared<int>(16), SerializationResult::Value).has_value());
}

//-----------------------------------------------------------------------------
// Tests for 'MinSize' validator
//-----------------------------------------------------------------------------
TEST(ValidatorMinSize, ShouldAlwaysPassIfValueIsNotLoaded)
{
	// Arrange
	const auto validator = Validate::MinSize(10);
	const std::string testValue(9, '#');

	// Act
	const auto result = validator(testValue, SerializationResult::Absent);

	// Assert
	EXPECT_FALSE(result.has_value());
}

TEST(ValidatorMinSize, ShouldNotReturnErrorIfSizeIsEqual)
{
	// Arrange
	const auto validator = Validate::MinSize(10);
	const std::string testValue(10, '#');

	// Act
	const auto result = validator(testValue, SerializationResult::Value);

	// Assert
	EXPECT_FALSE(result.has_value());
}

TEST(ValidatorMinSize, ShouldNotReturnErrorIfSizeIsGreater)
{
	// Arrange
	const auto validator = Validate::MinSize(10);
	const std::string testValue(11, '#');

	// Act
	const auto result = validator(testValue, SerializationResult::Value);

	// Assert
	EXPECT_FALSE(result.has_value());
}

TEST(ValidatorMinSize, ShouldReturnErrorIfSizeIsLess)
{
	// Arrange
	const auto validator = Validate::MinSize(10);
	const std::string testValue(9, '#');

	// Act
	const auto result = validator(testValue, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Size must be at least 10", result.value());
}

TEST(ValidatorMinSize, ShouldReturnCustomErrorMessage)
{
	// Arrange
	const auto validator = Validate::MinSize(10, "Custom error message");
	const std::string testValue(9, '#');

	// Act
	const auto result = validator(testValue, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Custom error message", result.value());
}

TEST(ValidatorMinSize, ShouldSupportStringLikeTypes)
{
	// Arrange
	const auto validator = Validate::MinSize(10);

	// Act / Assert
	EXPECT_FALSE(validator(TestStringLikeType(std::string(10, '#')), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(TestStringLikeType(std::string(9, '#')), SerializationResult::Value).has_value());

	EXPECT_FALSE(validator(TestStdStringLikeType(std::string(10, '#')), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(TestStdStringLikeType(std::string(9, '#')), SerializationResult::Value).has_value());
}

TEST(ValidatorMinSize, ShouldSupportOptionalAndSmartPointers)
{
	// Arrange
	const auto validator = Validate::MinSize(5);

	// Act / Assert
	EXPECT_FALSE(validator(std::optional<std::string>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::optional<std::string>("12345"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::optional<std::string>("1234"), SerializationResult::Value).has_value());

	EXPECT_FALSE(validator(std::shared_ptr<std::string>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::make_shared<std::string>("12345"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::make_shared<std::string>("1234"), SerializationResult::Value).has_value());

	EXPECT_FALSE(validator(std::optional<std::vector<int>>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::optional<std::vector<int>>(std::vector<int>(5, 0)), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::optional<std::vector<int>>(std::vector<int>(4, 0)), SerializationResult::Value).has_value());
}

//-----------------------------------------------------------------------------
// Tests for 'MaxSize' validator
//-----------------------------------------------------------------------------
TEST(ValidatorMaxSize, ShouldAlwaysPassIfValueIsNotLoaded)
{
	// Arrange
	const auto validator = Validate::MaxSize(10);
	const std::string testValue(11, '#');

	// Act
	const auto result = validator(testValue, SerializationResult::Absent);

	// Assert
	EXPECT_FALSE(result.has_value());
}

TEST(ValidatorMaxSize, ShouldNotReturnErrorIfSizeIsEqual)
{
	// Arrange
	const auto validator = Validate::MaxSize(10);
	const std::string testValue(10, '#');

	// Act
	const auto result = validator(testValue, SerializationResult::Value);

	// Assert
	EXPECT_FALSE(result.has_value());
}

TEST(ValidatorMaxSize, ShouldNotReturnErrorIfSizeIsLess)
{
	// Arrange
	const auto validator = Validate::MaxSize(10);
	const std::string testValue(9, '#');

	// Act
	const auto result = validator(testValue, SerializationResult::Value);

	// Assert
	EXPECT_FALSE(result.has_value());
}

TEST(ValidatorMaxSize, ShouldReturnErrorIfSizeIsGreater)
{
	// Arrange
	const auto validator = Validate::MaxSize(10);
	const std::string testValue(11, '#');

	// Act
	const auto result = validator(testValue, SerializationResult::Value);

	// Assert
	EXPECT_TRUE(result.has_value());
}

TEST(ValidatorMaxSize, ShouldReturnCustomErrorMessage)
{
	// Arrange
	const auto validator = Validate::MaxSize(10, "Custom error message");
	const std::string testValue(11, '#');

	// Act
	const auto result = validator(testValue, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Custom error message", result.value());
}

TEST(ValidatorMaxSize, ShouldSupportStringLikeTypes)
{
	// Arrange
	const auto validator = Validate::MaxSize(10);

	// Act / Assert
	EXPECT_FALSE(validator(TestStringLikeType(std::string(10, '#')), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(TestStringLikeType(std::string(11, '#')), SerializationResult::Value).has_value());

	EXPECT_FALSE(validator(TestStdStringLikeType(std::string(10, '#')), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(TestStdStringLikeType(std::string(11, '#')), SerializationResult::Value).has_value());
}

TEST(ValidatorMaxSize, ShouldSupportOptionalAndSmartPointers)
{
	// Arrange
	const auto validator = Validate::MaxSize(5);

	// Act / Assert
	EXPECT_FALSE(validator(std::optional<std::string>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::optional<std::string>("12345"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::optional<std::string>("123456"), SerializationResult::Value).has_value());

	EXPECT_FALSE(validator(std::shared_ptr<std::string>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::make_shared<std::string>("12345"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::make_shared<std::string>("123456"), SerializationResult::Value).has_value());

	EXPECT_FALSE(validator(std::optional<std::vector<int>>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::optional<std::vector<int>>(std::vector<int>(5, 0)), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::optional<std::vector<int>>(std::vector<int>(6, 0)), SerializationResult::Value).has_value());
}

//-----------------------------------------------------------------------------
// Tests for 'MinLength' validator
//-----------------------------------------------------------------------------
TEST(ValidatorMinLength, ShouldCountAsciiCharacters)
{
	// Arrange
	const auto validator = Validate::MinLength(3);

	// Act / Assert
	EXPECT_FALSE(validator(std::string("abc"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::string("ab"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::string(), SerializationResult::Value).has_value());
}

TEST(ValidatorMinLength, ShouldCountUtf8CodePoints)
{
	// Arrange
	const auto validator = Validate::MinLength(2);
	const std::string twoCodePoints = "a\xC3\xA9"; // "a" + U+00E9, 3 bytes
	const std::string emoji = "\xF0\x9F\x98\x80"; // U+1F600, 4 bytes

	// Act / Assert
	EXPECT_FALSE(validator(twoCodePoints, SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::string("a"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(emoji, SerializationResult::Value).has_value());
	EXPECT_FALSE(Validate::MinLength(1)(emoji, SerializationResult::Value).has_value());
}

TEST(ValidatorMinLength, ShouldCountUtf16SurrogatePairsAsOneCodePoint)
{
	// Arrange
	std::u16string emoji(1, static_cast<char16_t>(0xD83D));
	emoji.push_back(static_cast<char16_t>(0xDE00));
	const std::u16string bmp = u"\u00E9";

	// Act / Assert
	EXPECT_FALSE(Validate::MinLength(1)(emoji, SerializationResult::Value).has_value());
	EXPECT_TRUE(Validate::MinLength(2)(emoji, SerializationResult::Value).has_value());
	EXPECT_FALSE(Validate::MinLength(1)(bmp, SerializationResult::Value).has_value());
	EXPECT_TRUE(Validate::MinLength(2)(bmp, SerializationResult::Value).has_value());
}

TEST(ValidatorMinLength, ShouldCountUtf32CodePoints)
{
	// Arrange
	const std::u32string emoji = U"\U0001F600";

	// Act / Assert
	EXPECT_FALSE(Validate::MinLength(1)(emoji, SerializationResult::Value).has_value());
	EXPECT_TRUE(Validate::MinLength(2)(emoji, SerializationResult::Value).has_value());
}

TEST(ValidatorMinLength, ShouldSupportWideAndStringLikeTypes)
{
	// Arrange
	const auto validator = Validate::MinLength(2);

	// Act / Assert
	EXPECT_FALSE(validator(std::wstring(L"abc"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::wstring(L"a"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(TestStringLikeType("abc"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(TestStringLikeType("a"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(TestStdStringLikeType("abc"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(TestStdStringLikeType("a"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(TestWStringLikeType(L"abc"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(TestWStringLikeType(L"a"), SerializationResult::Value).has_value());
}

TEST(ValidatorMinLength, ShouldSupportStringViews)
{
	// Arrange
	const auto validator = Validate::MinLength(2);

	// Act / Assert
	EXPECT_FALSE(validator(std::string_view("ab"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::string_view("a"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::u16string_view(u"ab"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::u16string_view(u"a"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::u32string_view(U"ab"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::u32string_view(U"a"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::wstring_view(L"ab"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::wstring_view(L"a"), SerializationResult::Value).has_value());
}

TEST(ValidatorMinLength, ShouldUseDocumentedHeuristicForInvalidUtf)
{
	// Arrange
	const std::string truncated = "\xC3";
	const std::string strayContinuation = "\x80";
	const std::u16string loneHighSurrogate(1, static_cast<char16_t>(0xD83D));

	// Act / Assert
	EXPECT_FALSE(Validate::MinLength(1)(truncated, SerializationResult::Value).has_value());
	EXPECT_TRUE(Validate::MinLength(2)(truncated, SerializationResult::Value).has_value());
	EXPECT_TRUE(Validate::MinLength(1)(strayContinuation, SerializationResult::Value).has_value());
	EXPECT_FALSE(Validate::MaxLength(0)(strayContinuation, SerializationResult::Value).has_value());
	EXPECT_FALSE(Validate::MinLength(1)(loneHighSurrogate, SerializationResult::Value).has_value());
	EXPECT_TRUE(Validate::MinLength(2)(loneHighSurrogate, SerializationResult::Value).has_value());
}

TEST(ValidatorMinLength, ShouldReturnCustomErrorMessage)
{
	// Arrange
	const auto validator = Validate::MinLength(3, "Custom error message");

	// Act
	const auto result = validator(std::string("ab"), SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Custom error message", result.value());
}

TEST(ValidatorMinLength, ShouldReturnDefaultErrorMessage)
{
	// Arrange
	const auto validator = Validate::MinLength(3);

	// Act
	const auto result = validator(std::string("ab"), SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Length must be at least 3", result.value());
}

TEST(ValidatorMinLength, ShouldSupportOptionalAndSmartPointers)
{
	// Arrange
	const auto validator = Validate::MinLength(2);

	// Act / Assert
	EXPECT_FALSE(validator(std::optional<std::string>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::optional<std::string>("ab"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::optional<std::string>("a"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::make_shared<std::string>("ab"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::make_shared<std::string>("a"), SerializationResult::Value).has_value());
}

//-----------------------------------------------------------------------------
// Tests for 'MaxLength' validator
//-----------------------------------------------------------------------------
TEST(ValidatorMaxLength, ShouldCountAsciiCharacters)
{
	// Arrange
	const auto validator = Validate::MaxLength(2);

	// Act / Assert
	EXPECT_FALSE(validator(std::string("ab"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::string("a"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::string(), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::string("abc"), SerializationResult::Value).has_value());
}

TEST(ValidatorMaxLength, ShouldCountUtf8CodePoints)
{
	// Arrange
	const auto validator = Validate::MaxLength(1);
	const std::string emoji = "\xF0\x9F\x98\x80"; // U+1F600, 4 bytes

	// Act / Assert
	EXPECT_FALSE(validator(emoji, SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::string("a\xC3\xA9"), SerializationResult::Value).has_value());
	EXPECT_FALSE(Validate::MaxLength(2)(std::string("a\xC3\xA9"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::string("ab"), SerializationResult::Value).has_value());
}

TEST(ValidatorMaxLength, ShouldCountUtf16SurrogatePairsAsOneCodePoint)
{
	// Arrange
	std::u16string emoji(1, static_cast<char16_t>(0xD83D));
	emoji.push_back(static_cast<char16_t>(0xDE00));

	// Act / Assert
	EXPECT_FALSE(Validate::MaxLength(1)(emoji, SerializationResult::Value).has_value());
	EXPECT_TRUE(Validate::MaxLength(1)(std::u16string(u"ab"), SerializationResult::Value).has_value());
}

TEST(ValidatorMaxLength, ShouldSupportWideAndStringLikeTypes)
{
	// Arrange
	const auto validator = Validate::MaxLength(2);

	// Act / Assert
	EXPECT_FALSE(validator(std::wstring(L"ab"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::wstring(L"abc"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(TestStringLikeType("ab"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(TestStringLikeType("abc"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(TestStdStringLikeType("ab"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(TestStdStringLikeType("abc"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(TestWStringLikeType(L"ab"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(TestWStringLikeType(L"abc"), SerializationResult::Value).has_value());
}

TEST(ValidatorMaxLength, ShouldSupportStringViews)
{
	// Arrange
	const auto validator = Validate::MaxLength(2);

	// Act / Assert
	EXPECT_FALSE(validator(std::string_view("ab"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::string_view("abc"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::u16string_view(u"ab"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::u16string_view(u"abc"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::u32string_view(U"ab"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::u32string_view(U"abc"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::wstring_view(L"ab"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::wstring_view(L"abc"), SerializationResult::Value).has_value());
}

TEST(ValidatorMaxLength, ShouldReturnCustomErrorMessage)
{
	// Arrange
	const auto validator = Validate::MaxLength(2, "Custom error message");

	// Act
	const auto result = validator(std::string("abc"), SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Custom error message", result.value());
}

TEST(ValidatorMaxLength, ShouldReturnDefaultErrorMessage)
{
	// Arrange
	const auto validator = Validate::MaxLength(2);

	// Act
	const auto result = validator(std::string("abc"), SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Length must not exceed 2", result.value());
}

TEST(ValidatorMaxLength, ShouldSupportOptionalAndSmartPointers)
{
	// Arrange
	const auto validator = Validate::MaxLength(2);

	// Act / Assert
	EXPECT_FALSE(validator(std::optional<std::string>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::optional<std::string>("ab"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::optional<std::string>("abc"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::make_shared<std::string>("ab"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::make_shared<std::string>("abc"), SerializationResult::Value).has_value());
}

//-----------------------------------------------------------------------------
// Tests for 'Regex' validator
//-----------------------------------------------------------------------------
TEST(ValidatorRegex, ShouldThrowOnInvalidPattern)
{
	EXPECT_THROW(Validate::Regex("("), std::regex_error);
}

TEST(ValidatorRegex, ShouldSearchAnywhereByDefault)
{
	// Arrange
	const auto validator = Validate::Regex("[0-9]+");

	// Act / Assert
	EXPECT_FALSE(validator(std::string("abc123def"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::string("abcdef"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::string(), SerializationResult::Value).has_value());
}

TEST(ValidatorRegex, ShouldSupportAnchors)
{
	// Arrange
	const auto validator = Validate::Regex("^[a-z]{2,4}$");

	// Act / Assert
	EXPECT_FALSE(validator(std::string("abc"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::string("abcdef"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::string("1abc"), SerializationResult::Value).has_value());
}

TEST(ValidatorRegex, ShouldSupportDifferentStringTypes)
{
	// Arrange
	const auto validator = Validate::Regex("^[0-9]+$");

	// Act / Assert
	EXPECT_FALSE(validator("123", SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::string("123"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::u16string(u"123"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::u32string(U"123"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::wstring(L"123"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(TestStringLikeType("123"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(TestStdStringLikeType("123"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(TestWStringLikeType(L"123"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::string("12a"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::u16string(u"12a"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::wstring(L"12a"), SerializationResult::Value).has_value());
}

TEST(ValidatorRegex, ShouldSupportStringViews)
{
	// Arrange
	const auto validator = Validate::Regex("^[0-9]+$");

	// Act / Assert
	EXPECT_FALSE(validator(std::string_view("123"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::string_view("12a"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::u16string_view(u"123"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::u16string_view(u"12a"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::u32string_view(U"123"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::u32string_view(U"12a"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::wstring_view(L"123"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::wstring_view(L"12a"), SerializationResult::Value).has_value());
}

TEST(ValidatorRegex, ShouldMatchUtf8PatternsForWideStrings)
{
	// Arrange
	const auto validator = Validate::Regex("\xC3\xA9");

	// Act / Assert
	EXPECT_FALSE(validator(std::string("caf\xC3\xA9"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::u16string(u"caf\u00E9"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::string("cafe"), SerializationResult::Value).has_value());
}

TEST(ValidatorRegex, ShouldReturnCustomErrorMessage)
{
	// Arrange
	const auto validator = Validate::Regex("^[a-z]+$", "Custom error message");

	// Act
	const auto result = validator(std::string("123"), SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Custom error message", result.value());
}

TEST(ValidatorRegex, ShouldReturnDefaultErrorMessage)
{
	// Arrange
	const auto validator = Validate::Regex("^[a-z]+$");

	// Act
	const auto result = validator(std::string("123"), SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Value does not match pattern", result.value());
}

TEST(ValidatorRegex, ShouldSupportNullable)
{
	// Arrange
	const auto validator = Validate::Regex("^[a-z]+$");

	// Act / Assert
	EXPECT_FALSE(validator(std::optional<std::string>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::optional<std::string>("abc"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::optional<std::string>("123"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::make_shared<std::string>("abc"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::make_shared<std::string>("123"), SerializationResult::Value).has_value());
}

TEST(ValidatorRegex, ShouldFallbackToDefaultMessageWhenCustomMessageIsNull)
{
	// Arrange
	const auto validator = Validate::Regex("^[a-z]+$", nullptr);

	// Act
	const auto result = validator(std::string("123"), SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Value does not match pattern", result.value());
}

TEST(ValidatorRegex, ShouldReplaceInvalidUtf16SurrogateWithReplacementCharacter)
{
	// Arrange
	const std::u16string loneLowSurrogate(1, static_cast<char16_t>(0xDE00));
	const std::u16string loneHighSurrogate(1, static_cast<char16_t>(0xD83D));

	// Act / Assert
	EXPECT_FALSE(Validate::Regex("\xEF\xBF\xBD")(loneLowSurrogate, SerializationResult::Value).has_value());
	EXPECT_FALSE(Validate::Regex("^$")(loneHighSurrogate, SerializationResult::Value).has_value());
}

//-----------------------------------------------------------------------------
// Tests for 'Unique' validator
//-----------------------------------------------------------------------------
TEST(ValidatorUnique, ShouldPassForEmptyAndSingleElementContainers)
{
	// Arrange
	const auto validator = Validate::Unique();

	// Act / Assert
	EXPECT_FALSE(validator(std::vector<int>(), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::vector<int>{ 1 }, SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::list<int>(), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::array<int, 1>{ 1 }, SerializationResult::Value).has_value());
}

TEST(ValidatorUnique, ShouldDetectDuplicates)
{
	// Arrange
	const auto validator = Validate::Unique();

	// Act / Assert
	EXPECT_FALSE(validator(std::vector<int>{ 1, 2, 3 }, SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::vector<int>{ 1, 2, 1 }, SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::list<std::string>{ "a", "b", "a" }, SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::list<std::string>{ "a", "b", "c" }, SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::vector<std::optional<int>>{ std::nullopt, std::nullopt }, SerializationResult::Value).has_value());
}

TEST(ValidatorUnique, ShouldReturnCustomErrorMessage)
{
	// Arrange
	const auto validator = Validate::Unique("Custom error message");

	// Act
	const auto result = validator(std::vector<int>{ 1, 1 }, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Custom error message", result.value());
}

TEST(ValidatorUnique, ShouldReturnDefaultErrorMessage)
{
	// Arrange
	const auto validator = Validate::Unique();

	// Act
	const auto result = validator(std::vector<int>{ 1, 1 }, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Items must be unique", result.value());
}

TEST(ValidatorUnique, ShouldFallbackToDefaultMessageWhenCustomMessageIsNull)
{
	// Arrange
	const auto validator = Validate::Unique(nullptr);

	// Act
	const auto result = validator(std::vector<int>{ 1, 1 }, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Items must be unique", result.value());
}

TEST(ValidatorUnique, ShouldSupportOptionalAndSmartPointers)
{
	// Arrange
	const auto validator = Validate::Unique();

	// Act / Assert
	EXPECT_FALSE(validator(std::optional<std::vector<int>>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::optional<std::vector<int>>(std::vector<int>{ 1, 2 }), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::optional<std::vector<int>>(std::vector<int>{ 1, 2, 1 }), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::make_shared<std::vector<int>>(std::vector<int>{ 1, 2 }), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::make_shared<std::vector<int>>(std::vector<int>{ 1, 2, 1 }), SerializationResult::Value).has_value());
}

//-----------------------------------------------------------------------------
// Tests for 'Email' validator
//-----------------------------------------------------------------------------
TEST(ValidatorEmail, TestDifferentStringTypes)
{
	// Arrange
	const auto validator = Validate::Email();

	// Act / Assert
	EXPECT_FALSE(validator("simple@example.com", SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::string("simple@example.com"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::u16string(u"simple@example.com"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::u32string(U"simple@example.com"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::wstring(L"simple@example.com"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(TestStringLikeType("simple@example.com"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(TestStringLikeType("invalid@"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(TestStdStringLikeType("simple@example.com"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(TestWStringLikeType(L"simple@example.com"), SerializationResult::Value).has_value());
}

TEST(ValidatorEmail, TestValidEmails)
{
	// Arrange
	const auto validator = Validate::Email();

	// Test local part
	EXPECT_FALSE(validator("simple@example.com", SerializationResult::Value).has_value());
	EXPECT_FALSE(validator("very.common@example.com", SerializationResult::Value).has_value());
	EXPECT_FALSE(validator("ABCDEFGHIJKLMNOPQRSTUVWXYZ.abcdefghijklmnopqrstuvwxyz@ABCDEFGHIJKLMNOPQRSTUVWXYZ.abcdefghijklmnopqrstuvwxyz", SerializationResult::Value).has_value());
	EXPECT_FALSE(validator("0123456789@example.com", SerializationResult::Value).has_value()) << "Digits are allowed in the local part";
	EXPECT_FALSE(validator("x@example.com", SerializationResult::Value).has_value()) << "One-letter local-part";
	EXPECT_FALSE(validator("!#$%&'*+-/=?{|}~@example.com", SerializationResult::Value).has_value()) << "Test allowed printable symbols in the local part";
	EXPECT_FALSE(validator(std::string(64, 'a') + "@example.com", SerializationResult::Value).has_value()) << "Local part is allowed up to 64 characters";

	// Test domain part
	EXPECT_FALSE(validator("admin@example", SerializationResult::Value).has_value()) << "Local domain name with no TLD";
	EXPECT_FALSE(validator("admin@example10.com", SerializationResult::Value).has_value()) << "Domain name with digits";
	EXPECT_FALSE(validator("admin@best-example.com", SerializationResult::Value).has_value()) << "Domain name with hyphen";
	EXPECT_FALSE(validator("admin@very.long.long.long.long.long.long.long.long.long.long.long.subdomains.example.com", SerializationResult::Value).has_value()) << "Multiple sub-domain parts";
	EXPECT_FALSE(validator("admin@" + std::string(63, 'a') + ".com", SerializationResult::Value).has_value()) << "Label in the domain part is allowed up to 63 characters";
	EXPECT_FALSE(validator("admin@long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long"
		".long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long"
		".long.long.long.long.domain.com", SerializationResult::Value).has_value()) << "Domain part is allowed up to 255 characters";
}

TEST(ValidatorEmail, TestInvalidEmails)
{
	// Arrange
	const auto validator = Validate::Email();

	// Test local part
	EXPECT_TRUE(validator("", SerializationResult::Value).has_value()) << "Empty string";
	EXPECT_TRUE(validator(" ", SerializationResult::Value).has_value()) << "Space";
	EXPECT_TRUE(validator("@", SerializationResult::Value).has_value()) << "Only @ sign";
	EXPECT_TRUE(validator("abc.example.com", SerializationResult::Value).has_value()) << "No @ character";
	EXPECT_TRUE(validator("a@b@example.com", SerializationResult::Value).has_value()) << "Only one @ is allowed";
	EXPECT_TRUE(validator("first last@example.com", SerializationResult::Value).has_value()) << "Space in the local part is not allowed";
	EXPECT_TRUE(validator("first\tlast@example.com", SerializationResult::Value).has_value()) << "Tab in the local part is not allowed";
	EXPECT_TRUE(validator("\"john..doe\"@example.org)", SerializationResult::Value).has_value()) << "Quotes are allowed by RFC but not supported";
	EXPECT_TRUE(validator("john(doe)@example.org)", SerializationResult::Value).has_value()) << "Round brackets are not allowed";
	EXPECT_TRUE(validator("john,doe@example.org)", SerializationResult::Value).has_value()) << "Comma is not allowed";
	EXPECT_TRUE(validator("john:doe;@example.org)", SerializationResult::Value).has_value()) << "Colon and semicolon are not allowed";
	EXPECT_TRUE(validator("john<doe>@example.org)", SerializationResult::Value).has_value()) << "Less than and greater than signs are not allowed";
	EXPECT_TRUE(validator("john\x07F@example.org)", SerializationResult::Value).has_value()) << "Del code is not allowed";

	EXPECT_TRUE(validator(".name@example.com", SerializationResult::Value).has_value()) << "First dot in the local part is not allowed";
	EXPECT_TRUE(validator("name.@example.com", SerializationResult::Value).has_value()) << "Last dot in the local part is not allowed";
	EXPECT_TRUE(validator("first..last@example.com", SerializationResult::Value).has_value()) << "Consecutive dots in the local part are not allowed";

	EXPECT_TRUE(validator(std::string(65, 'a') + "@example.com", SerializationResult::Value).has_value()) << "Local - part is longer than 64 characters";

	// Test domain part
	EXPECT_TRUE(validator("john_doe@", SerializationResult::Value).has_value()) << "Empty domain part";
	EXPECT_TRUE(validator("john_doe@-example.com", SerializationResult::Value).has_value()) << "Hyphen cannot be first";
	EXPECT_TRUE(validator("john_doe@example.com-", SerializationResult::Value).has_value()) << "Hyphen cannot be last";
	EXPECT_TRUE(validator("john_doe@10example.com", SerializationResult::Value).has_value()) << "Domain part can't start with digits";
	EXPECT_TRUE(validator("john_doe@example com", SerializationResult::Value).has_value()) << "Domain part can't contain spaces";
	EXPECT_TRUE(validator("john_doe@example_com", SerializationResult::Value).has_value()) << "Domain part can't contain underscore";
	EXPECT_TRUE(validator("john_doe@example+com", SerializationResult::Value).has_value()) << "Domain part can't contain plus";
	EXPECT_TRUE(validator("john_doe@example/com", SerializationResult::Value).has_value()) << "Domain part can't contain slashes";
	EXPECT_TRUE(validator("john_doe@example*com", SerializationResult::Value).has_value()) << "Domain part can't contain asterisk";

	EXPECT_TRUE(validator("i.like.underscores@but_they_are_not_allowed_in_this_part", SerializationResult::Value).has_value()) << "Underscore is not allowed in domain part";
	EXPECT_TRUE(validator("john_doe@" + std::string(64, 'a') + ".com", SerializationResult::Value).has_value()) << "Too long label in the domain part";
	EXPECT_TRUE(validator("john_doe@too.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long"
		".long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long.long"
		".long.long.long.long.domain.csnet", SerializationResult::Value).has_value()) << "Too long domain part";
}

TEST(ValidatorEmail, ShouldReturnCustomErrorMessage)
{
	// Arrange
	const auto validator = Validate::Email("Custom error message");

	// Act
	const auto result = validator("abc.example.com", SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Custom error message", result.value());
}

TEST(ValidatorEmail, ShouldSupportOptionalAndSmartPointers)
{
	// Arrange
	const auto validator = Validate::Email();

	// Act / Assert
	EXPECT_FALSE(validator(std::optional<std::string>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::optional<std::string>("simple@example.com"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::optional<std::string>("invalid@"), SerializationResult::Value).has_value());

	EXPECT_FALSE(validator(std::shared_ptr<std::string>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::make_shared<std::string>("simple@example.com"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::make_shared<std::string>("invalid@"), SerializationResult::Value).has_value());

	EXPECT_FALSE(validator(std::unique_ptr<std::string>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::make_unique<std::string>("simple@example.com"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::make_unique<std::string>("invalid@"), SerializationResult::Value).has_value());
}

//-----------------------------------------------------------------------------
// Tests for 'PhoneNumber' validator
//-----------------------------------------------------------------------------
TEST(ValidatorPhoneNumber, TestDifferentStringTypes)
{
	// Arrange
	const auto validator = Validate::PhoneNumber();

	// Act / Assert
	EXPECT_FALSE(validator("+123 (555) 555-55-55", SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::string("+123 (555) 555-55-55"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::u16string(u"+123 (555) 555-55-55"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::u32string(U"+123 (555) 555-55-55"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::wstring(L"+123 (555) 555-55-55"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(TestStringLikeType("+123 (555) 555-55-55"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(TestStringLikeType("not a phone"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(TestStdStringLikeType("+123 (555) 555-55-55"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(TestWStringLikeType(L"+123 (555) 555-55-55"), SerializationResult::Value).has_value());
}

TEST(ValidatorPhoneNumber, TestValidPhones)
{
	const auto validator = Validate::PhoneNumber();

	EXPECT_FALSE(validator("+1 (555) 555-55-55", SerializationResult::Value).has_value());

	EXPECT_FALSE(validator("+44 20 7123 1234", SerializationResult::Value).has_value());
	EXPECT_FALSE(validator("+91-22-27782183", SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(" +91 - 22 - 27782183 ", SerializationResult::Value).has_value());
}

TEST(ValidatorPhoneNumber, TestValidPhonesWithoutPlus)
{
	const auto validator = Validate::PhoneNumber(7, 15, false);

	EXPECT_FALSE(validator("(555) 555-55-55", SerializationResult::Value).has_value());
	EXPECT_FALSE(validator("44 20 7123 1234", SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(" (55) 555-5555 ", SerializationResult::Value).has_value());
}

TEST(ValidatorPhoneNumber, ShouldRequirePlusByDefault)
{
	const auto validator = Validate::PhoneNumber();

	const auto result = validator("800 123 4567", SerializationResult::Value);

	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Phone number must start with '+'", result.value());
}

TEST(ValidatorPhoneNumber, ShouldReportExactDigitsWhenMinEqualsMax)
{
	const auto validator = Validate::PhoneNumber(10, 10);

	const auto result = validator("+123456789", SerializationResult::Value);

	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Phone must contain exactly 10 digits", result.value());
}

TEST(ValidatorPhoneNumber, TestPhonesWithInvalidNumberOfDigits)
{
	const auto validator = Validate::PhoneNumber(6, 12);

	EXPECT_TRUE(validator("+12345", SerializationResult::Value).has_value()) << "Should contain at least 6 digits";
	EXPECT_TRUE(validator("+1234567890123", SerializationResult::Value).has_value()) << "Should contain maximum 12 digits";
}

TEST(ValidatorPhoneNumber, TestPhonesWithInvalidParenthesis)
{
	const auto validator = Validate::PhoneNumber(6, 12);

	EXPECT_TRUE(validator("+1 ((555)) 555-55-55", SerializationResult::Value).has_value()) << "Nested parenthesis are not allowed";
	EXPECT_TRUE(validator("+1 (555 555-55-55", SerializationResult::Value).has_value()) << "Missing closing parenthesis";
	EXPECT_TRUE(validator("+1 (555) )555-55-55", SerializationResult::Value).has_value()) << "Invalid closing parenthesis";
	EXPECT_TRUE(validator("+1 () 555-55-55", SerializationResult::Value).has_value()) << "Invalid closing parenthesis";
	EXPECT_TRUE(validator("+1 555 555-55-55 )", SerializationResult::Value).has_value()) << "Invalid closing parenthesis";
	EXPECT_TRUE(validator("+1 555 555-55-55 ()", SerializationResult::Value).has_value()) << "Invalid parenthesis";
}

TEST(ValidatorPhoneNumber, TestPhonesWithInvalidDashes)
{
	const auto validator = Validate::PhoneNumber(6, 12);

	EXPECT_TRUE(validator("-1 (555) 555-5555", SerializationResult::Value).has_value()) << "The leading dash is not allowed";
	EXPECT_TRUE(validator("-(555) 555-5555", SerializationResult::Value).has_value()) << "The leading dash is not allowed";
	EXPECT_TRUE(validator("+1 (555) 555--5555", SerializationResult::Value).has_value()) << "The sequence of dashes is not allowed";
	EXPECT_TRUE(validator("+1 (555) 555-5555-", SerializationResult::Value).has_value()) << "The dash at the end is not allowed";
	EXPECT_TRUE(validator("+1 (555) -555-55-55", SerializationResult::Value).has_value()) << "Invalid dash after parenthesis";
	EXPECT_TRUE(validator("+1 (-555) 555-55-55", SerializationResult::Value).has_value()) << "Invalid dash in the parenthesis";
	EXPECT_TRUE(validator("+1 (555-) 555-55-55", SerializationResult::Value).has_value()) << "Invalid dash in the parenthesis";
}

TEST(ValidatorPhoneNumber, TestPhonesWithInvalidCharacters)
{
	const auto validator = Validate::PhoneNumber(6, 12);

	EXPECT_TRUE(validator("*1 (555) 555-55-55", SerializationResult::Value).has_value());
	EXPECT_TRUE(validator("1 (555) 555-55-55$", SerializationResult::Value).has_value());
	EXPECT_TRUE(validator("1 (555) 555-55=55", SerializationResult::Value).has_value());
}

TEST(ValidatorPhoneNumber, ShouldSupportOptionalString)
{
	// Arrange
	const auto validator = Validate::PhoneNumber();

	// Act / Assert
	EXPECT_FALSE(validator(std::optional<std::string>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::optional<std::string>("+1 (555) 555-55-55"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::optional<std::string>("not a phone"), SerializationResult::Value).has_value());
}

//-----------------------------------------------------------------------------
// Tests for 'Uuid' validator
//-----------------------------------------------------------------------------
TEST(ValidatorUuid, TestValidUuids)
{
	// Arrange
	auto validator = Validate::Uuid();

	// Act / Assert
	EXPECT_FALSE(validator(std::u16string(u"550e8400-e29b-41d4-a716-446655440000"), SerializationResult::Value).has_value());	// Lowercase variant
	EXPECT_FALSE(validator(std::u32string(U"550E8400-E29B-41D4-A716-446655440000"), SerializationResult::Value).has_value());	// Uppercase variant

	EXPECT_FALSE(validator(std::string("550e8400-e29b-11d4-a716-446655440000"), SerializationResult::Value).has_value());		// UUID v1 (time-based)
	EXPECT_FALSE(validator(std::string("550e8400-e29b-21d4-a716-446655440000"), SerializationResult::Value).has_value());		// UUID v2 (DCE security)
	EXPECT_FALSE(validator(std::string("550e8400-e29b-31d4-a716-446655440000"), SerializationResult::Value).has_value());		// UUID v3 (MD5 hash)
	EXPECT_FALSE(validator(std::string("550e8400-e29b-41d4-a716-446655440000"), SerializationResult::Value).has_value());		// UUID v4 (random)
	EXPECT_FALSE(validator(std::string("550e8400-e29b-51d4-a716-446655440000"), SerializationResult::Value).has_value());		// UUID v5 (SHA-1 hash)
	EXPECT_FALSE(validator(std::string("1ec9414c-22a8-6f5f-b432-2f8e3a5f9a6d"), SerializationResult::Value).has_value());		// UUID v6 (reordered time-based)
	EXPECT_FALSE(validator(std::string("01889360-5c47-7b7c-a3d1-9f8b6c5d4e3a"), SerializationResult::Value).has_value());		// UUID v7 (Unix Epoch time + random)
	EXPECT_FALSE(validator(std::string("550e8400-e29b-81d4-a716-446655440000"), SerializationResult::Value).has_value());		// UUID v8 (custom)
}

TEST(ValidatorUuid, TestInvalidUuids)
{
	// Arrange
	auto validator = Validate::Uuid();

	// Empty string
	EXPECT_TRUE(validator("", SerializationResult::Value).has_value());

	// Wrong length
	EXPECT_TRUE(validator("550e8400-e29b-41d4-a716-44665544000", SerializationResult::Value).has_value());							// 35 chars
	EXPECT_TRUE(validator("550e8400-e29b-41d4-a716-4466554400000", SerializationResult::Value).has_value());							// 37 chars

	// Missing hyphens
	EXPECT_TRUE(validator(std::u16string(u"550e8400e29b-41d4-a716-446655440000"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::u32string(U"550e8400-e29b41d4-a716-446655440000"), SerializationResult::Value).has_value());

	// Wrong hyphen positions
	EXPECT_TRUE(validator(std::string_view("550e840-e29b-41d4-a716-446655440000"), SerializationResult::Value).has_value());	// hyphen at pos 7
	EXPECT_TRUE(validator(std::string_view("550e8400e-29b-41d4-a716-446655440000"), SerializationResult::Value).has_value());	// hyphen at pos 9

	// Non-hex characters
	EXPECT_TRUE(validator(std::string_view("550e8400-e29b-41d4-a71g-446655440000"), SerializationResult::Value).has_value());	// 'g' is not hex
	EXPECT_TRUE(validator(std::string_view("550e8400-e29b-41d4-a716-44665544000-"), SerializationResult::Value).has_value());	// trailing hyphen

	// Whitespace
	EXPECT_TRUE(validator(std::string_view(" 550e8400-e29b-41d4-a716-446655440000"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::string_view("550e8400-e29b-41d4-a716-446655440000 "), SerializationResult::Value).has_value());

	// Too long
	const auto result = validator(std::string_view("12345678-1234-1234-1234-1234567890123"), SerializationResult::Value);
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("Invalid UUID format", result.value());
}

TEST(ValidatorUuid, ShouldReturnCustomErrorMessage)
{
	// Arrange
	const auto validator = Validate::Uuid("ID must be a valid UUID v4");

	// Act
	const auto result = validator(std::string_view("550e8400-e29b-"), SerializationResult::Value);

	// Assert
	ASSERT_TRUE(result.has_value());
	EXPECT_EQ("ID must be a valid UUID v4", result.value());
}

TEST(ValidatorUuid, TestDifferentStringTypes)
{
	// Arrange
	const auto validator = Validate::Uuid();

	// Act / Assert
	EXPECT_FALSE(validator("550e8400-e29b-41d4-a716-446655440000", SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::string("550e8400-e29b-41d4-a716-446655440000"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::string_view("550e8400-e29b-41d4-a716-446655440000"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::u16string(u"550e8400-e29b-41d4-a716-446655440000"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::u32string(U"550e8400-e29b-41d4-a716-446655440000"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(std::wstring(L"550e8400-e29b-41d4-a716-446655440000"), SerializationResult::Value).has_value());
}

TEST(ValidatorUuid, ShouldSupportStringLikeTypes)
{
	// Arrange
	const auto validator = Validate::Uuid();

	// Act / Assert
	EXPECT_FALSE(validator(TestStringLikeType("550e8400-e29b-41d4-a716-446655440000"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(TestStringLikeType("550e8400-e29b-41d4-a716-44665544000-"), SerializationResult::Value).has_value());

	EXPECT_FALSE(validator(TestStdStringLikeType("550e8400-e29b-41d4-a716-446655440000"), SerializationResult::Value).has_value());
	EXPECT_FALSE(validator(TestWStringLikeType(L"550e8400-e29b-41d4-a716-446655440000"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(TestWStringLikeType(L"550e8400-e29b-41d4-a716-44665544000-"), SerializationResult::Value).has_value());
}

TEST(ValidatorUuid, ShouldSupportOptionalString)
{
	// Arrange
	const auto validator = Validate::Uuid();

	// Act / Assert
	EXPECT_FALSE(validator(std::optional<std::string>(), SerializationResult::Absent).has_value());
	EXPECT_FALSE(validator(std::optional<std::string>("550e8400-e29b-41d4-a716-446655440000"), SerializationResult::Value).has_value());
	EXPECT_TRUE(validator(std::optional<std::string>("550e8400-e29b-41d4-a716"), SerializationResult::Value).has_value());
}

//-----------------------------------------------------------------------------
// Tests for validators with non-Value serialization statuses
//-----------------------------------------------------------------------------
TEST(ValidatorStatuses, ShouldSkipNonValueStatusesForBuiltInValidators)
{
	ExpectValidatorSkipsNonValueStatuses(Validate::GreaterThan(10), 0);
	ExpectValidatorSkipsNonValueStatuses(Validate::GreaterThanOrEqual(10), 0);
	ExpectValidatorSkipsNonValueStatuses(Validate::LessThan(10), 20);
	ExpectValidatorSkipsNonValueStatuses(Validate::LessThanOrEqual(10), 20);
	ExpectValidatorSkipsNonValueStatuses(Validate::Range(10, 20), 0);
	ExpectValidatorSkipsNonValueStatuses(Validate::MultipleOf(5), 7);
	ExpectValidatorSkipsNonValueStatuses(Validate::MinSize(5), std::string("1"));
	ExpectValidatorSkipsNonValueStatuses(Validate::MaxSize(5), std::string("123456"));
	ExpectValidatorSkipsNonValueStatuses(Validate::MinLength(5), std::string("1"));
	ExpectValidatorSkipsNonValueStatuses(Validate::MaxLength(1), std::string("123456"));
	ExpectValidatorSkipsNonValueStatuses(Validate::Regex("^[0-9]+$"), std::string("abc"));
	ExpectValidatorSkipsNonValueStatuses(Validate::Unique(), std::vector<int>{ 1, 1 });
	ExpectValidatorSkipsNonValueStatuses(Validate::Email(), std::string("invalid"));
	ExpectValidatorSkipsNonValueStatuses(Validate::PhoneNumber(), std::string("invalid"));
	ExpectValidatorSkipsNonValueStatuses(Validate::Uuid(), std::string("invalid"));
}

TEST(ValidatorStatuses, ShouldSkipEmptyNullableForNullStatus)
{
	const auto nullStatus = SerializationResult::Null;
	EXPECT_FALSE(Validate::GreaterThan(10)(std::optional<int>(), nullStatus).has_value());
	EXPECT_FALSE(Validate::GreaterThanOrEqual(10)(std::optional<int>(), nullStatus).has_value());
	EXPECT_FALSE(Validate::LessThan(10)(std::optional<int>(), nullStatus).has_value());
	EXPECT_FALSE(Validate::LessThanOrEqual(10)(std::optional<int>(), nullStatus).has_value());
	EXPECT_FALSE(Validate::Range(10, 20)(std::optional<int>(), nullStatus).has_value());
	EXPECT_FALSE(Validate::MultipleOf(5)(std::optional<int>(), nullStatus).has_value());
	EXPECT_FALSE(Validate::MinSize(5)(std::optional<std::string>(), nullStatus).has_value());
	EXPECT_FALSE(Validate::MaxSize(5)(std::optional<std::string>(), nullStatus).has_value());
	EXPECT_FALSE(Validate::MinLength(5)(std::optional<std::string>(), nullStatus).has_value());
	EXPECT_FALSE(Validate::MaxLength(5)(std::optional<std::string>(), nullStatus).has_value());
	EXPECT_FALSE(Validate::Regex("^[a-z]+$")(std::optional<std::string>(), nullStatus).has_value());
	EXPECT_FALSE(Validate::Unique()(std::optional<std::vector<int>>(), nullStatus).has_value());
	EXPECT_FALSE(Validate::Email()(std::optional<std::string>(), nullStatus).has_value());
	EXPECT_FALSE(Validate::PhoneNumber()(std::optional<std::string>(), nullStatus).has_value());
	EXPECT_FALSE(Validate::Uuid()(std::optional<std::string>(), nullStatus).has_value());
}

//-----------------------------------------------------------------------------
// Tests for safe comparisons
//-----------------------------------------------------------------------------
TEST(ValidatorSafeComparison, ShouldPropagateExceptionFromCustomComparison)
{
	// Arrange
	const ThrowingComparable lhs{ 1 };
	const ThrowingComparable rhs{ 2 };

	// Act / Assert
	EXPECT_THROW(static_cast<void>(Validate::Detail::SafeLess(lhs, rhs)), std::runtime_error);
}

TEST(ValidatorSafeComparison, ShouldPropagateExceptionFromCustomGreaterComparison)
{
	// Arrange
	const ThrowingGreaterComparable lhs{ 2 };
	const ThrowingGreaterComparable rhs{ 1 };

	// Act / Assert
	EXPECT_THROW(static_cast<void>(Validate::Detail::SafeGreater(lhs, rhs)), std::runtime_error);
}

// NOLINTEND(bugprone-unchecked-optional-access)
