/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include <gtest/gtest.h>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include "bitserializer/nullable.h"
#include "bitserializer/serialization_detail/validation_traits.h"
#include "bitserializer/refine.h"
#include "bitserializer/validate.h"

using namespace BitSerializer;

class TestValidatorClass
{
public:
	template <class TValue>
	std::optional<std::string> operator() (const TValue&, const SerializationResult) const noexcept {
		return std::nullopt;
	}
};

class TestRefinerClass
{
public:
	template <class TValue>
	void operator() (const TValue&, const SerializationResult) const noexcept {}
};

class TestLegacyValidatorClass
{
public:
	template <class TValue>
	std::optional<std::string> operator() (const TValue&, const bool) const noexcept {
		return std::nullopt;
	}
};

class TestLegacyRefinerClass
{
public:
	template <class TValue>
	void operator() (const TValue&, const bool) const noexcept {}
};

class TestNotSerializableClass { };

//-----------------------------------------------------------------------------
// Tests for validator/refiner detection traits
//-----------------------------------------------------------------------------
TEST(ValidationTraits, ShouldCheckThatIsValidator)
{
	const bool testResult1 = Detail::is_validator_v<TestValidatorClass, int>;
	EXPECT_TRUE(testResult1);
	const bool testResult2 = Detail::is_validator_v<TestRefinerClass, int>;
	EXPECT_FALSE(testResult2);
	const bool testResult3 = Detail::is_validator_v<TestNotSerializableClass, int>;
	EXPECT_FALSE(testResult3);
	const bool testResult4 = Detail::is_validator_v<TestLegacyValidatorClass, int>;
	EXPECT_FALSE(testResult4);
}

TEST(ValidationTraits, ShouldCheckThatIsRefiner)
{
	const bool testResult1 = Detail::is_refiner_v<TestRefinerClass, int>;
	EXPECT_TRUE(testResult1);
	const bool testResult2 = Detail::is_refiner_v<TestValidatorClass, int>;
	EXPECT_FALSE(testResult2);
	const bool testResult3 = Detail::is_refiner_v<TestNotSerializableClass, int>;
	EXPECT_FALSE(testResult3);
	const bool testResult4 = Detail::is_refiner_v<TestLegacyRefinerClass, int>;
	EXPECT_FALSE(testResult4);
}

TEST(ValidationTraits, ShouldDetectBuiltInValidatorsAndRefinersForNullableValues)
{
	EXPECT_TRUE((Detail::is_validator_v<Validate::Required, std::optional<std::string>>));
	EXPECT_TRUE((Detail::is_validator_v<Validate::NotNull, std::optional<std::string>>));
	EXPECT_TRUE((Detail::is_validator_v<Validate::Email, std::optional<std::string>>));
	EXPECT_TRUE((Detail::is_validator_v<Validate::MinSize, std::shared_ptr<std::string>>));
	EXPECT_FALSE((Detail::is_validator_v<Validate::Email, int>));

	EXPECT_TRUE((Detail::is_refiner_v<Refine::TrimWhitespace, std::optional<std::string>>));
	EXPECT_TRUE((Detail::is_refiner_v<Refine::Fallback<int>, std::optional<int>>));
}

//-----------------------------------------------------------------------------
// Tests for validation value/target traits
//-----------------------------------------------------------------------------
TEST(ValidationTraits, ShouldResolveValidationValue)
{
	static_assert(std::is_same_v<Detail::validation_value<OmitIfNull<std::optional<int>>>::type, std::optional<int>>);
	static_assert(std::is_same_v<Detail::validation_value<std::optional<int>>::type, std::optional<int>>);
	static_assert(std::is_same_v<Detail::validation_value<int>::type, int>);
}

TEST(ValidationTraits, ShouldDetectValidationTarget)
{
	EXPECT_TRUE((Detail::has_validation_target_v<OmitIfNull<std::optional<int>>>));
	EXPECT_TRUE((Detail::has_validation_target_v<OmitIfNull<std::shared_ptr<int>>>));
	EXPECT_FALSE((Detail::has_validation_target_v<std::optional<int>>));
	EXPECT_FALSE((Detail::has_validation_target_v<int>));
	EXPECT_FALSE((Detail::has_validation_target_v<TestNotSerializableClass>));
}

TEST(ValidationTraits, ShouldReturnWrappedValueAsValidationTarget)
{
	// Arrange
	std::optional<int> optionalValue = 5;
	auto wrapper = OmitIfNull(optionalValue);
	int plainValue = 6;

	// Act / Assert
	EXPECT_EQ(&optionalValue, &Detail::GetValidationTarget(wrapper));
	EXPECT_EQ(&plainValue, &Detail::GetValidationTarget(plainValue));
}
