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
TEST(RefineFallback, ShouldSetFallbackValueWhenNotDeserialized)
{
	// Arrange
	constexpr auto fallback = Refine::Fallback(1.0f);
	float testValue = 0;

	// Act
	fallback(testValue, false);

	// Assert
	EXPECT_EQ(1.0f, testValue);
}

TEST(RefineFallback, ShouldDoNothingWhenDeserializedValue)
{
	// Arrange
	constexpr auto fallback = Refine::Fallback(1.0f);
	float testValue = 100.f;

	// Act
	fallback(testValue, true);

	// Assert
	EXPECT_EQ(100.f, testValue);
}

TEST(RefineFallback, ShouldSetFallbackValueFromCompatibleType)
{
	// Arrange
	constexpr auto fallback = Refine::Fallback("default");
	std::string testValue = "test";

	// Act
	fallback(testValue, false);

	// Assert
	EXPECT_EQ("default", testValue);
}

TEST(RefineFallback, ShouldConstructFallbackValueFromVarArgs)
{
	// Arrange
	auto fallback = Refine::Fallback<std::string>(3, '-');
	std::string testValue = "test";

	// Act
	fallback(testValue, false);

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
	fallback(testValue, false);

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
	trimWhitespace(testValue, false);

	// Assert
	EXPECT_EQ(" test ", testValue);
}

TEST(RefineTrimWhitespace, ShouldTrimUtf8String)
{
	// Arrange
	constexpr auto trimWhitespace = Refine::TrimWhitespace();
	std::string testValue = "\t test \t\n";

	// Act
	trimWhitespace(testValue, true);

	// Assert
	EXPECT_EQ("test", testValue);
}

TEST(RefineTrimWhitespace, ShouldTrimUtf16String)
{
	// Arrange
	constexpr auto trimWhitespace = Refine::TrimWhitespace();
	std::u16string testValue = u"Hello world!\t\n";

	// Act
	trimWhitespace(testValue, true);

	// Assert
	EXPECT_EQ(u"Hello world!", testValue);
}

TEST(RefineTrimWhitespace, ShouldTrimUtf32String)
{
	// Arrange
	constexpr auto trimWhitespace = Refine::TrimWhitespace();
	std::u32string testValue = U"\t t \t\n";

	// Act
	trimWhitespace(testValue, true);

	// Assert
	EXPECT_EQ(U"t", testValue);
}

TEST(RefineTrimWhitespace, ShouldHandleSingleCharacterString)
{
	// Arrange
	constexpr auto trimWhitespace = Refine::TrimWhitespace();
	std::string testValue = "A";

	// Act
	trimWhitespace(testValue, true);

	// Assert
	EXPECT_EQ("A", testValue);
}

TEST(RefineTrimWhitespace, ShouldHandleAllWhitespaceString)
{
	// Arrange
	constexpr auto trimWhitespace = Refine::TrimWhitespace();
	std::string testValue = " \t\n\r ";

	// Act
	trimWhitespace(testValue, true);

	// Assert
	EXPECT_EQ("", testValue);
}

TEST(RefineTrimWhitespace, ShouldIgnoreEmptyString)
{
	// Arrange
	constexpr auto trimWhitespace = Refine::TrimWhitespace();
	std::string testValue;

	// Act
	trimWhitespace(testValue, true);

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
	trimWhitespace(optionalValue, true);
	trimWhitespace(sharedValue, true);
	trimWhitespace(uniqueValue, true);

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
	trimWhitespace(optionalValue, false);
	trimWhitespace(sharedValue, false);

	// Assert
	ASSERT_TRUE(optionalValue.has_value());
	EXPECT_EQ(" test ", *optionalValue);
	EXPECT_EQ(" test ", *sharedValue);
}

//-----------------------------------------------------------------------------
// Tests for 'ToLowerCase' refiner
//-----------------------------------------------------------------------------
TEST(RefineToLowerCase, ShouldConvertUtf8String)
{
	// Arrange
	constexpr auto toLowerCase = Refine::ToLowerCase();
	std::string testValue = " A B C D E F G H I J K L M N O P Q R S T U V W X Y Z ";

	// Act
	toLowerCase(testValue, true);

	// Assert
	EXPECT_EQ(" a b c d e f g h i j k l m n o p q r s t u v w x y z ", testValue);
}

TEST(RefineToLowerCase, ShouldConvertUtf16String)
{
	// Arrange
	constexpr auto toLowerCase = Refine::ToLowerCase();
	std::u16string testValue = u" A B C D E F G H I J K L M N O P Q R S T U V W X Y Z ";

	// Act
	toLowerCase(testValue, true);

	// Assert
	EXPECT_EQ(u" a b c d e f g h i j k l m n o p q r s t u v w x y z ", testValue);
}

TEST(RefineToLowerCase, ShouldConvertUtf32String)
{
	// Arrange
	constexpr auto toLowerCase = Refine::ToLowerCase();
	std::u32string testValue = U" A B C D E F G H I J K L M N O P Q R S T U V W X Y Z ";

	// Act
	toLowerCase(testValue, true);

	// Assert
	EXPECT_EQ(U" a b c d e f g h i j k l m n o p q r s t u v w x y z ", testValue);
}

TEST(RefineToLowerCase, ShouldIgnoreUnicodeCharaters)
{
	// Arrange
	constexpr auto toLowerCase = Refine::ToLowerCase();
	std::u32string testValue = U"HELLO WORLD! ПРИВЕТ МИР!";

	// Act
	toLowerCase(testValue, true);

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
	toLowerCase(optionalValue, true);
	toLowerCase(sharedValue, true);
	toLowerCase(uniqueValue, true);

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
	toLowerCase(optionalValue, false);

	// Assert
	EXPECT_FALSE(optionalValue.has_value());
}

//-----------------------------------------------------------------------------
// Tests for 'ToUpperCase' refiner
//-----------------------------------------------------------------------------
TEST(RefineToUpperCase, ShouldConvertUtf8String)
{
	// Arrange
	constexpr auto toUpperCase = Refine::ToUpperCase();
	std::string testValue = " a b c d e f g h i j k l m n o p q r s t u v w x y z ";

	// Act
	toUpperCase(testValue, true);

	// Assert
	EXPECT_EQ(" A B C D E F G H I J K L M N O P Q R S T U V W X Y Z ", testValue);
}

TEST(RefineToUpperCase, ShouldConvertUtf16String)
{
	// Arrange
	constexpr auto toUpperCase = Refine::ToUpperCase();
	std::u16string testValue = u" a b c d e f g h i j k l m n o p q r s t u v w x y z ";

	// Act
	toUpperCase(testValue, true);

	// Assert
	EXPECT_EQ(u" A B C D E F G H I J K L M N O P Q R S T U V W X Y Z ", testValue);
}

TEST(RefineToUpperCase, ShouldConvertUtf32String)
{
	// Arrange
	constexpr auto toUpperCase = Refine::ToUpperCase();
	std::u32string testValue = U" a b c d e f g h i j k l m n o p q r s t u v w x y z ";

	// Act
	toUpperCase(testValue, true);

	// Assert
	EXPECT_EQ(U" A B C D E F G H I J K L M N O P Q R S T U V W X Y Z ", testValue);
}

TEST(RefineToUpperCase, ShouldIgnoreUnicodeCharaters)
{
	// Arrange
	constexpr auto toUpperCase = Refine::ToUpperCase();
	std::u32string testValue = U"hello world! привет мир!";

	// Act
	toUpperCase(testValue, true);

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
	toUpperCase(optionalValue, true);
	toUpperCase(sharedValue, true);
	toUpperCase(uniqueValue, true);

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
	trimWhitespace(testValue, true);

	// Assert
	EXPECT_EQ("test", testValue.GetValue());
}

TEST(RefineTrimWhitespace, ShouldNotChangeStringLikeTypeWhenNotDeserialized)
{
	// Arrange
	constexpr auto trimWhitespace = Refine::TrimWhitespace();
	TestStringLikeType testValue(" test ");

	// Act
	trimWhitespace(testValue, false);

	// Assert
	EXPECT_EQ(" test ", testValue.GetValue());
}

TEST(RefineToLowerCase, ShouldConvertStringLikeType)
{
	// Arrange
	constexpr auto toLowerCase = Refine::ToLowerCase();
	TestStringLikeType testValue(" A B C ");

	// Act
	toLowerCase(testValue, true);

	// Assert
	EXPECT_EQ(" a b c ", testValue.GetValue());
}

TEST(RefineToUpperCase, ShouldConvertStringLikeType)
{
	// Arrange
	constexpr auto toUpperCase = Refine::ToUpperCase();
	TestStringLikeType testValue(" a b c ");

	// Act
	toUpperCase(testValue, true);

	// Assert
	EXPECT_EQ(" A B C ", testValue.GetValue());
}

#pragma warning(pop)
