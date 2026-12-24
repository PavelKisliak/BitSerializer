/*******************************************************************************
* Copyright (C) 2018-2025 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include <gtest/gtest.h>
#include <memory>
#include <optional>
#include "bitserializer/refine.h"
#include "testing_tools/string_like_test_types.h"

#pragma warning(push)
#pragma warning(disable: 4566)

using namespace BitSerializer;

//-----------------------------------------------------------------------------
// Tests for 'Fallback' post-processor
//-----------------------------------------------------------------------------
TEST(RefineFallback, ShouldSetFallbackValueWhenAbsent)
{
	// Arrange
	constexpr auto fallback = Refine::Fallback(1.0f);
	float testValue = 0;

	// Act
	fallback(testValue, SerializationResult::Absent);

	// Assert
	EXPECT_EQ(1.0f, testValue);
}

TEST(RefineFallback, ShouldSetFallbackValueWhenMismatched)
{
	// Arrange
	constexpr auto fallback = Refine::Fallback(1.0f);

	// Act
	float mismatchedValue = 0;
	fallback(mismatchedValue, SerializationResult::Mismatch);

	float overflowValue = 0;
	fallback(overflowValue, SerializationResult::Overflow);

	// Assert
	EXPECT_EQ(1.0f, mismatchedValue);
	EXPECT_EQ(1.0f, overflowValue);
}

TEST(RefineFallback, ShouldPreserveExplicitNull)
{
	// Arrange
	constexpr auto fallback = Refine::Fallback(1);
	std::optional<int> optionalValue;
	int plainValue = 42;

	// Act
	fallback(optionalValue, SerializationResult::Null);
	fallback(plainValue, SerializationResult::Null);

	// Assert
	EXPECT_FALSE(optionalValue.has_value());
	EXPECT_EQ(42, plainValue);
}

TEST(RefineFallback, ShouldDoNothingWhenDeserializedValue)
{
	// Arrange
	constexpr auto fallback = Refine::Fallback(1.0f);
	float testValue = 100.f;

	// Act
	fallback(testValue, SerializationResult::Value);

	// Assert
	EXPECT_EQ(100.f, testValue);
}

TEST(RefineFallback, ShouldSetFallbackValueFromCompatibleType)
{
	// Arrange
	constexpr auto fallback = Refine::Fallback("default");
	std::string testValue = "test";

	// Act
	fallback(testValue, SerializationResult::Absent);

	// Assert
	EXPECT_EQ("default", testValue);
}

TEST(RefineFallback, ShouldConstructFallbackValueFromVarArgs)
{
	// Arrange
	auto fallback = Refine::Fallback<std::string>(3, '-');
	std::string testValue = "test";

	// Act
	fallback(testValue, SerializationResult::Absent);

	// Assert
	EXPECT_EQ("---", testValue);
}

TEST(RefineFallback, ShouldCopyLvalueFallbackValue)
{
	// Arrange
	std::string defaultValue = "fallback";
	auto fallback = Refine::Fallback(defaultValue);
	defaultValue = "changed";
	std::string testValue = "test";

	// Act
	fallback(testValue, SerializationResult::Absent);

	// Assert
	EXPECT_EQ("fallback", testValue);
}

//-----------------------------------------------------------------------------
// Tests for 'TrimWhitespace' refiner
//-----------------------------------------------------------------------------
TEST(RefineTrimWhitespace, ShouldDoNothingWhenNotDeserialized)
{
	// Arrange
	constexpr auto trimWhitespace = Refine::TrimWhitespace();
	std::string testValue = " test ";

	// Act
	trimWhitespace(testValue, SerializationResult::Absent);

	// Assert
	EXPECT_EQ(" test ", testValue);
}

TEST(RefineTrimWhitespace, ShouldDoNothingForNonValueStatuses)
{
	// Arrange
	constexpr auto trimWhitespace = Refine::TrimWhitespace();
	std::string absentValue = " test ";
	std::string nullValue = " test ";
	std::string skippedValue = " test ";
	std::optional<std::string> emptyValue;

	// Act
	trimWhitespace(absentValue, SerializationResult::Absent);
	trimWhitespace(nullValue, SerializationResult::Null);
	trimWhitespace(skippedValue, SerializationResult::Mismatch);
	trimWhitespace(emptyValue, SerializationResult::Null);

	// Assert
	EXPECT_EQ(" test ", absentValue);
	EXPECT_EQ(" test ", nullValue);
	EXPECT_EQ(" test ", skippedValue);
	EXPECT_FALSE(emptyValue.has_value());
}

TEST(RefineTrimWhitespace, ShouldTrimUtf8String)
{
	// Arrange
	constexpr auto trimWhitespace = Refine::TrimWhitespace();
	std::string testValue = "\t test \t\n";

	// Act
	trimWhitespace(testValue, SerializationResult::Value);

	// Assert
	EXPECT_EQ("test", testValue);
}

TEST(RefineTrimWhitespace, ShouldTrimUtf16String)
{
	// Arrange
	constexpr auto trimWhitespace = Refine::TrimWhitespace();
	std::u16string testValue = u"Hello world!\t\n";

	// Act
	trimWhitespace(testValue, SerializationResult::Value);

	// Assert
	EXPECT_EQ(u"Hello world!", testValue);
}

TEST(RefineTrimWhitespace, ShouldTrimUtf32String)
{
	// Arrange
	constexpr auto trimWhitespace = Refine::TrimWhitespace();
	std::u32string testValue = U"\t t \t\n";

	// Act
	trimWhitespace(testValue, SerializationResult::Value);

	// Assert
	EXPECT_EQ(U"t", testValue);
}

TEST(RefineTrimWhitespace, ShouldHandleSingleCharacterString)
{
	// Arrange
	constexpr auto trimWhitespace = Refine::TrimWhitespace();
	std::string testValue = "A";

	// Act
	trimWhitespace(testValue, SerializationResult::Value);

	// Assert
	EXPECT_EQ("A", testValue);
}

TEST(RefineTrimWhitespace, ShouldHandleAllWhitespaceString)
{
	// Arrange
	constexpr auto trimWhitespace = Refine::TrimWhitespace();
	std::string testValue = " \t\n\r ";

	// Act
	trimWhitespace(testValue, SerializationResult::Value);

	// Assert
	EXPECT_EQ("", testValue);
}

TEST(RefineTrimWhitespace, ShouldIgnoreEmptyString)
{
	// Arrange
	constexpr auto trimWhitespace = Refine::TrimWhitespace();
	std::string testValue;

	// Act
	trimWhitespace(testValue, SerializationResult::Value);

	// Assert
	EXPECT_EQ("", testValue);
}

TEST(RefineTrimWhitespace, ShouldSupportOptionalAndSmartPointers)
{
	// Arrange
	constexpr auto trimWhitespace = Refine::TrimWhitespace();
	std::optional<std::string> optionalValue = " test ";
	auto sharedValue = std::make_shared<std::string>(" test ");
	auto uniqueValue = std::make_unique<std::string>(" test ");

	// Act
	trimWhitespace(optionalValue, SerializationResult::Value);
	trimWhitespace(sharedValue, SerializationResult::Value);
	trimWhitespace(uniqueValue, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(optionalValue.has_value());
	EXPECT_EQ("test", *optionalValue);
	EXPECT_EQ("test", *sharedValue);
	EXPECT_EQ("test", *uniqueValue);
}

TEST(RefineTrimWhitespace, ShouldDoNothingForNullableWhenNotDeserialized)
{
	// Arrange
	constexpr auto trimWhitespace = Refine::TrimWhitespace();
	std::optional<std::string> optionalValue = " test ";
	auto sharedValue = std::make_shared<std::string>(" test ");

	// Act
	trimWhitespace(optionalValue, SerializationResult::Absent);
	trimWhitespace(sharedValue, SerializationResult::Absent);

	// Assert
	ASSERT_TRUE(optionalValue.has_value());
	EXPECT_EQ(" test ", *optionalValue);
	EXPECT_EQ(" test ", *sharedValue);
}

//-----------------------------------------------------------------------------
// Tests for 'ToLowerCase' refiner
//-----------------------------------------------------------------------------
TEST(RefineToLowerCase, ShouldDoNothingForNonValueStatuses)
{
	// Arrange
	constexpr auto toLowerCase = Refine::ToLowerCase();
	std::string absentValue = " A B C ";
	std::string nullValue = " A B C ";
	std::string skippedValue = " A B C ";
	std::optional<std::string> emptyValue;

	// Act
	toLowerCase(absentValue, SerializationResult::Absent);
	toLowerCase(nullValue, SerializationResult::Null);
	toLowerCase(skippedValue, SerializationResult::Mismatch);
	toLowerCase(emptyValue, SerializationResult::Null);

	// Assert
	EXPECT_EQ(" A B C ", absentValue);
	EXPECT_EQ(" A B C ", nullValue);
	EXPECT_EQ(" A B C ", skippedValue);
	EXPECT_FALSE(emptyValue.has_value());
}

TEST(RefineToLowerCase, ShouldConvertUtf8String)
{
	// Arrange
	constexpr auto toLowerCase = Refine::ToLowerCase();
	std::string testValue = " A B C D E F G H I J K L M N O P Q R S T U V W X Y Z ";

	// Act
	toLowerCase(testValue, SerializationResult::Value);

	// Assert
	EXPECT_EQ(" a b c d e f g h i j k l m n o p q r s t u v w x y z ", testValue);
}

TEST(RefineToLowerCase, ShouldConvertUtf16String)
{
	// Arrange
	constexpr auto toLowerCase = Refine::ToLowerCase();
	std::u16string testValue = u" A B C D E F G H I J K L M N O P Q R S T U V W X Y Z ";

	// Act
	toLowerCase(testValue, SerializationResult::Value);

	// Assert
	EXPECT_EQ(u" a b c d e f g h i j k l m n o p q r s t u v w x y z ", testValue);
}

TEST(RefineToLowerCase, ShouldConvertUtf32String)
{
	// Arrange
	constexpr auto toLowerCase = Refine::ToLowerCase();
	std::u32string testValue = U" A B C D E F G H I J K L M N O P Q R S T U V W X Y Z ";

	// Act
	toLowerCase(testValue, SerializationResult::Value);

	// Assert
	EXPECT_EQ(U" a b c d e f g h i j k l m n o p q r s t u v w x y z ", testValue);
}

TEST(RefineToLowerCase, ShouldIgnoreUnicodeCharaters)
{
	// Arrange
	constexpr auto toLowerCase = Refine::ToLowerCase();
	std::u32string testValue = U"HELLO WORLD! ПРИВЕТ МИР!";

	// Act
	toLowerCase(testValue, SerializationResult::Value);

	// Assert
	EXPECT_EQ(U"hello world! ПРИВЕТ МИР!", testValue);
}

TEST(RefineToLowerCase, ShouldSupportOptionalAndSmartPointers)
{
	// Arrange
	constexpr auto toLowerCase = Refine::ToLowerCase();
	std::optional<std::string> optionalValue = " A B C ";
	auto sharedValue = std::make_shared<std::string>(" A B C ");
	auto uniqueValue = std::make_unique<std::string>(" A B C ");

	// Act
	toLowerCase(optionalValue, SerializationResult::Value);
	toLowerCase(sharedValue, SerializationResult::Value);
	toLowerCase(uniqueValue, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(optionalValue.has_value());
	EXPECT_EQ(" a b c ", *optionalValue);
	EXPECT_EQ(" a b c ", *sharedValue);
	EXPECT_EQ(" a b c ", *uniqueValue);
}

TEST(RefineToLowerCase, ShouldNotChangeEmptyOptionalWhenNotDeserialized)
{
	// Arrange
	constexpr auto toLowerCase = Refine::ToLowerCase();
	std::optional<std::string> optionalValue;

	// Act
	toLowerCase(optionalValue, SerializationResult::Absent);

	// Assert
	EXPECT_FALSE(optionalValue.has_value());
}

//-----------------------------------------------------------------------------
// Tests for 'ToUpperCase' refiner
//-----------------------------------------------------------------------------
TEST(RefineToUpperCase, ShouldDoNothingForNonValueStatuses)
{
	// Arrange
	constexpr auto toUpperCase = Refine::ToUpperCase();
	std::string absentValue = " a b c ";
	std::string nullValue = " a b c ";
	std::string skippedValue = " a b c ";
	std::optional<std::string> emptyValue;

	// Act
	toUpperCase(absentValue, SerializationResult::Absent);
	toUpperCase(nullValue, SerializationResult::Null);
	toUpperCase(skippedValue, SerializationResult::Mismatch);
	toUpperCase(emptyValue, SerializationResult::Null);

	// Assert
	EXPECT_EQ(" a b c ", absentValue);
	EXPECT_EQ(" a b c ", nullValue);
	EXPECT_EQ(" a b c ", skippedValue);
	EXPECT_FALSE(emptyValue.has_value());
}

TEST(RefineToUpperCase, ShouldConvertUtf8String)
{
	// Arrange
	constexpr auto toUpperCase = Refine::ToUpperCase();
	std::string testValue = " a b c d e f g h i j k l m n o p q r s t u v w x y z ";

	// Act
	toUpperCase(testValue, SerializationResult::Value);

	// Assert
	EXPECT_EQ(" A B C D E F G H I J K L M N O P Q R S T U V W X Y Z ", testValue);
}

TEST(RefineToUpperCase, ShouldConvertUtf16String)
{
	// Arrange
	constexpr auto toUpperCase = Refine::ToUpperCase();
	std::u16string testValue = u" a b c d e f g h i j k l m n o p q r s t u v w x y z ";

	// Act
	toUpperCase(testValue, SerializationResult::Value);

	// Assert
	EXPECT_EQ(u" A B C D E F G H I J K L M N O P Q R S T U V W X Y Z ", testValue);
}

TEST(RefineToUpperCase, ShouldConvertUtf32String)
{
	// Arrange
	constexpr auto toUpperCase = Refine::ToUpperCase();
	std::u32string testValue = U" a b c d e f g h i j k l m n o p q r s t u v w x y z ";

	// Act
	toUpperCase(testValue, SerializationResult::Value);

	// Assert
	EXPECT_EQ(U" A B C D E F G H I J K L M N O P Q R S T U V W X Y Z ", testValue);
}

TEST(RefineToUpperCase, ShouldIgnoreUnicodeCharaters)
{
	// Arrange
	constexpr auto toUpperCase = Refine::ToUpperCase();
	std::u32string testValue = U"hello world! привет мир!";

	// Act
	toUpperCase(testValue, SerializationResult::Value);

	// Assert
	EXPECT_EQ(U"HELLO WORLD! привет мир!", testValue);
}

TEST(RefineToUpperCase, ShouldSupportOptionalAndSmartPointers)
{
	// Arrange
	constexpr auto toUpperCase = Refine::ToUpperCase();
	std::optional<std::string> optionalValue = " a b c ";
	auto sharedValue = std::make_shared<std::string>(" a b c ");
	auto uniqueValue = std::make_unique<std::string>(" a b c ");

	// Act
	toUpperCase(optionalValue, SerializationResult::Value);
	toUpperCase(sharedValue, SerializationResult::Value);
	toUpperCase(uniqueValue, SerializationResult::Value);

	// Assert
	ASSERT_TRUE(optionalValue.has_value());
	EXPECT_EQ(" A B C ", *optionalValue);
	EXPECT_EQ(" A B C ", *sharedValue);
	EXPECT_EQ(" A B C ", *uniqueValue);
}

//-----------------------------------------------------------------------------
// Tests for refiners with custom string-like types (BITSERIALIZER_DECLARE_STRING_TYPE)
//-----------------------------------------------------------------------------
TEST(RefineTrimWhitespace, ShouldTrimStringLikeType)
{
	// Arrange
	constexpr auto trimWhitespace = Refine::TrimWhitespace();
	TestStringLikeType testValue(" \t test \t\n");

	// Act
	trimWhitespace(testValue, SerializationResult::Value);

	// Assert
	EXPECT_EQ("test", testValue.GetValue());
}

TEST(RefineTrimWhitespace, ShouldNotChangeStringLikeTypeWhenNotDeserialized)
{
	// Arrange
	constexpr auto trimWhitespace = Refine::TrimWhitespace();
	TestStringLikeType testValue(" test ");

	// Act
	trimWhitespace(testValue, SerializationResult::Absent);

	// Assert
	EXPECT_EQ(" test ", testValue.GetValue());
}

TEST(RefineToLowerCase, ShouldConvertStringLikeType)
{
	// Arrange
	constexpr auto toLowerCase = Refine::ToLowerCase();
	TestStringLikeType testValue(" A B C ");

	// Act
	toLowerCase(testValue, SerializationResult::Value);

	// Assert
	EXPECT_EQ(" a b c ", testValue.GetValue());
}

TEST(RefineToUpperCase, ShouldConvertStringLikeType)
{
	// Arrange
	constexpr auto toUpperCase = Refine::ToUpperCase();
	TestStringLikeType testValue(" a b c ");

	// Act
	toUpperCase(testValue, SerializationResult::Value);

	// Assert
	EXPECT_EQ(" A B C ", testValue.GetValue());
}

#pragma warning(pop)
