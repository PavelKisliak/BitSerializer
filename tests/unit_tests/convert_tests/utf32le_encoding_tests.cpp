/*******************************************************************************
* Copyright (C) 2018-2024 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include <gtest/gtest.h>
#include "bitserializer/convert.h"
#include "testing_tools/string_utils.h"

using namespace BitSerializer;

#pragma warning(push)
#pragma warning(disable: 4566)
//-----------------------------------------------------------------------------
// UTF-32 LE: Tests for encoding string
//-----------------------------------------------------------------------------
TEST(Utf32LeEncodeTest, ShouldEncodeUtf32FromAnsi)
{
	// Arrange
	std::u32string outString;
	const std::string source = "Hello world!";

	// Act
	const auto result = Convert::Utf::Utf32Le::Encode(std::begin(source), std::end(source), outString);

	// Assert
	EXPECT_TRUE(result);
	EXPECT_EQ(NativeStringToLittleEndian(U"Hello world!"), outString);
	EXPECT_EQ(static_cast<ptrdiff_t>(source.size()), std::distance(std::begin(source), result.iterator));
	EXPECT_EQ(0U, result.invalidSequencesCount);
}

TEST(Utf32LeEncodeTest, ShouldEncodeUtf32FromUtf8)
{
	// Arrange
	std::u32string outString;
	const std::string source = UTF8("Привет мир!");

	// Act
	const auto result = Convert::Utf::Utf32Le::Encode(std::begin(source), std::end(source), outString);

	// Assert
	EXPECT_TRUE(result);
	EXPECT_EQ(NativeStringToLittleEndian(U"Привет мир!"), outString);
	EXPECT_EQ(static_cast<ptrdiff_t>(source.size()), std::distance(std::begin(source), result.iterator));
	EXPECT_EQ(0U, result.invalidSequencesCount);
}

TEST(Utf32LeEncodeTest, ShouldEncodeUtf32FromUtf16)
{
	// Arrange
	std::u32string outString;
	const std::u16string source = u"Привет мир!";

	// Act
	const auto result = Convert::Utf::Utf32Le::Encode(std::begin(source), std::end(source), outString);

	// Assert
	EXPECT_TRUE(result);
	EXPECT_EQ(NativeStringToLittleEndian(U"Привет мир!"), outString);
	EXPECT_EQ(static_cast<ptrdiff_t>(source.size()), std::distance(std::begin(source), result.iterator));
	EXPECT_EQ(0U, result.invalidSequencesCount);
}

TEST(Utf32LeEncodeTest, ShouldEncodeUtf32FromUtf16Surrogates)
{
	// Arrange
	std::u32string outString;
	const std::u16string source = u"😀😎🙋";

	// Act
	const auto result = Convert::Utf::Utf32Le::Encode(std::begin(source), std::end(source), outString);

	// Assert
	EXPECT_TRUE(result);
	EXPECT_EQ(NativeStringToLittleEndian(U"😀😎🙋"), outString);
	EXPECT_EQ(static_cast<ptrdiff_t>(source.size()), std::distance(std::begin(source), result.iterator));
	EXPECT_EQ(0U, result.invalidSequencesCount);
}

TEST(Utf32LeEncodeTest, ShouldEncodeUtf32FromUtf32AsIs)
{
	// Arrange
	std::u32string outString;
	const std::u32string source = U"世界，您好！";

	// Act
	const auto result = Convert::Utf::Utf32Le::Encode(std::begin(source), std::end(source), outString);

	// Assert
	EXPECT_TRUE(result);
	EXPECT_EQ(NativeStringToLittleEndian(U"世界，您好！"), outString);
	EXPECT_EQ(static_cast<ptrdiff_t>(source.size()), std::distance(std::begin(source), result.iterator));
	EXPECT_EQ(0U, result.invalidSequencesCount);
}

TEST(Utf32LeEncodeTest, ShouldWriteErrorMarkWhenSurrogateStartsWithWrongCode)
{
	// Arrange
	std::u32string outString;
	const std::u16string wrongStartCodes{ Convert::Utf::UnicodeTraits::LowSurrogatesStart };
	const std::u16string source = wrongStartCodes + u"test" + wrongStartCodes;

	// Act
	const auto result = Convert::Utf::Utf32Le::Encode(std::begin(source), std::end(source), outString, Convert::Utf::UtfEncodingErrorPolicy::Skip);

	// Assert
	EXPECT_TRUE(result);
	EXPECT_EQ(NativeStringToLittleEndian(U"�test�"), outString);
	EXPECT_EQ(static_cast<ptrdiff_t>(source.size()), std::distance(std::begin(source), result.iterator));
	EXPECT_EQ(2U, result.invalidSequencesCount);
}

TEST(Utf32LeEncodeTest, ShouldWriteErrorMarkWhenNoSecondCodeInSurrogate)
{
	// Arrange
	std::u32string outString;
	const std::u16string notFullSurrogatePair{ Convert::Utf::UnicodeTraits::HighSurrogatesStart };
	const std::u16string source = notFullSurrogatePair + u"test";

	// Act
	const auto result = Convert::Utf::Utf32Le::Encode(std::begin(source), std::end(source), outString, Convert::Utf::UtfEncodingErrorPolicy::Skip);

	// Assert
	EXPECT_TRUE(result);
	EXPECT_EQ(NativeStringToLittleEndian(U"�test"), outString);
	EXPECT_EQ(static_cast<ptrdiff_t>(source.size()), std::distance(std::begin(source), result.iterator));
	EXPECT_EQ(1U, result.invalidSequencesCount);
}

TEST(Utf32LeEncodeTest, ShouldSkipWrongSequenceWhenErrorMarkIsEmpty)
{
	// Arrange
	std::u32string outString;
	const std::u16string notFullSurrogatePair{ Convert::Utf::UnicodeTraits::HighSurrogatesStart };
	const std::u16string source = u"test" + notFullSurrogatePair + u"123";

	// Act
	const auto result = Convert::Utf::Utf32Le::Encode(std::begin(source), std::end(source), outString, Convert::Utf::UtfEncodingErrorPolicy::Skip, U"");

	// Assert
	EXPECT_TRUE(result);
	EXPECT_EQ(NativeStringToLittleEndian(U"test123"), outString);
	EXPECT_EQ(static_cast<ptrdiff_t>(source.size()), std::distance(std::begin(source), result.iterator));
	EXPECT_EQ(1U, result.invalidSequencesCount);
}

TEST(Utf32LeEncodeTest, ShouldHandlePolicyThrowError)
{
	// Arrange
	std::u32string outString;
	const std::u16string notFullSurrogatePair{ Convert::Utf::UnicodeTraits::HighSurrogatesStart };
	const std::u16string source = u"test" + notFullSurrogatePair + u"test";

	// Act
	const auto result = Convert::Utf::Utf32Le::Encode(std::begin(source), std::end(source), outString, Convert::Utf::UtfEncodingErrorPolicy::ThrowError);

	// Assert
	EXPECT_FALSE(result);
	EXPECT_EQ(NativeStringToLittleEndian(U"test"), outString);
	EXPECT_EQ(4, std::distance(std::begin(source), result.iterator));
	EXPECT_EQ(1U, result.invalidSequencesCount);
}

//-----------------------------------------------------------------------------
// UTF-32 LE: Tests decoding string
//-----------------------------------------------------------------------------
TEST(Utf32LeDecodeTest, ShouldDecodeUtf32ToAnsi)
{
	// Arrange
	std::string outString;
	const std::u32string source = NativeStringToLittleEndian(U"Hello world!");

	// Act
	const auto result = Convert::Utf::Utf32Le::Decode(std::begin(source), std::end(source), outString);

	// Assert
	EXPECT_TRUE(result);
	EXPECT_EQ("Hello world!", outString);
	EXPECT_EQ(static_cast<ptrdiff_t>(source.size()), std::distance(std::begin(source), result.iterator));
	EXPECT_EQ(0U, result.invalidSequencesCount);
}

TEST(Utf32LeDecodeTest, ShouldDecodeUtf32ToUtf8)
{
	// Arrange
	std::string outString;
	const std::u32string source = NativeStringToLittleEndian(U"Привет мир!");

	// Act
	const auto result = Convert::Utf::Utf32Le::Decode(std::begin(source), std::end(source), outString);

	// Assert
	EXPECT_TRUE(result);
	EXPECT_EQ(UTF8("Привет мир!"), outString);
	EXPECT_EQ(static_cast<ptrdiff_t>(source.size()), std::distance(std::begin(source), result.iterator));
	EXPECT_EQ(0U, result.invalidSequencesCount);
}

TEST(Utf32LeDecodeTest, ShouldDecodeUtf32ToUtf16)
{
	// Arrange
	std::u16string outString;
	const std::u32string source = NativeStringToLittleEndian(U"世界，您好！");

	// Act
	const auto result = Convert::Utf::Utf32Le::Decode(std::begin(source), std::end(source), outString);

	// Assert
	EXPECT_TRUE(result);
	EXPECT_EQ(u"世界，您好！", outString);
	EXPECT_EQ(static_cast<ptrdiff_t>(source.size()), std::distance(std::begin(source), result.iterator));
	EXPECT_EQ(0U, result.invalidSequencesCount);
}

TEST(Utf32LeDecodeTest, ShouldDecodeUtf32ToUtf16WithSurrogates)
{
	// Arrange
	std::u16string outString;
	const std::u32string source = NativeStringToLittleEndian(U"😀😎🙋");

	// Act
	const auto result = Convert::Utf::Utf32Le::Decode(std::begin(source), std::end(source), outString);

	// Assert
	EXPECT_TRUE(result);
	EXPECT_EQ(u"😀😎🙋", outString);
	EXPECT_EQ(static_cast<ptrdiff_t>(source.size()), std::distance(std::begin(source), result.iterator));
	EXPECT_EQ(0U, result.invalidSequencesCount);
}

TEST(Utf32LeDecodeTest, ShouldDecodeUtf32ToUtf32AsIs)
{
	// Arrange
	std::u32string outString;
	const std::u32string source = NativeStringToLittleEndian(U"世界，您好！");

	// Act
	const auto result = Convert::Utf::Utf32Le::Decode(std::begin(source), std::end(source), outString);

	// Assert
	EXPECT_TRUE(result);
	EXPECT_EQ(U"世界，您好！", outString);
	EXPECT_EQ(static_cast<ptrdiff_t>(source.size()), std::distance(std::begin(source), result.iterator));
	EXPECT_EQ(0U, result.invalidSequencesCount);
}

TEST(Utf32LeDecodeTest, ShouldReplaceInvalidCodePointsWithErrorMarkWhenDecodingToUtf8)
{
	// Arrange
	std::string outString;
	std::u32string source;
	source.push_back(static_cast<char32_t>(0xD800));
	source.push_back(static_cast<char32_t>(0xDFFF));
	source.push_back(static_cast<char32_t>(0x110000));
	source += U"test";
	source.push_back(static_cast<char32_t>(0x10FFFF));
	const std::u32string encodedSource = NativeStringToLittleEndian(source);

	// Act
	const auto result = Convert::Utf::Utf32Le::Decode(std::begin(encodedSource), std::end(encodedSource), outString, Convert::Utf::UtfEncodingErrorPolicy::Skip);

	// Assert
	EXPECT_TRUE(result);
	EXPECT_EQ(std::string("\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBDtest\xF4\x8F\xBF\xBF"), outString);
	EXPECT_EQ(static_cast<ptrdiff_t>(encodedSource.size()), std::distance(std::begin(encodedSource), result.iterator));
	EXPECT_EQ(3U, result.invalidSequencesCount);
}

TEST(Utf32LeDecodeTest, ShouldReplaceInvalidCodePointsWithErrorMarkWhenDecodingToUtf16)
{
	// Arrange
	std::u16string outString;
	std::u32string source;
	source.push_back(static_cast<char32_t>(0xD800));
	source.push_back(static_cast<char32_t>(0xDFFF));
	source.push_back(static_cast<char32_t>(0x110000));
	source += U"test";
	const std::u32string encodedSource = NativeStringToLittleEndian(source);
	std::u16string expected(3, static_cast<char16_t>(0xFFFD));
	expected += u"test";

	// Act
	const auto result = Convert::Utf::Utf32Le::Decode(std::begin(encodedSource), std::end(encodedSource), outString, Convert::Utf::UtfEncodingErrorPolicy::Skip);

	// Assert
	EXPECT_TRUE(result);
	EXPECT_EQ(expected, outString);
	EXPECT_EQ(static_cast<ptrdiff_t>(encodedSource.size()), std::distance(std::begin(encodedSource), result.iterator));
	EXPECT_EQ(3U, result.invalidSequencesCount);
}

TEST(Utf32LeDecodeTest, ShouldReplaceInvalidCodePointsWithErrorMarkWhenDecodingToUtf32)
{
	// Arrange
	std::u32string outString;
	std::u32string source;
	source.push_back(static_cast<char32_t>(0xD800));
	source.push_back(static_cast<char32_t>(0xDFFF));
	source.push_back(static_cast<char32_t>(0x110000));
	source += U"test";
	const std::u32string encodedSource = NativeStringToLittleEndian(source);
	std::u32string expected(3, static_cast<char32_t>(0xFFFD));
	expected += U"test";

	// Act
	const auto result = Convert::Utf::Utf32Le::Decode(std::begin(encodedSource), std::end(encodedSource), outString, Convert::Utf::UtfEncodingErrorPolicy::Skip);

	// Assert
	EXPECT_TRUE(result);
	EXPECT_EQ(expected, outString);
	EXPECT_EQ(static_cast<ptrdiff_t>(encodedSource.size()), std::distance(std::begin(encodedSource), result.iterator));
	EXPECT_EQ(3U, result.invalidSequencesCount);
}

TEST(Utf32LeDecodeTest, ShouldApplyCustomAndEmptyErrorMarkForInvalidCodePointWhenDecodingToUtf32)
{
	// Arrange
	std::u32string source;
	source.push_back(static_cast<char32_t>(0xD800));
	source += U"A";
	const std::u32string encodedSource = NativeStringToLittleEndian(source);

	// Act
	std::u32string outString;
	const auto customResult = Convert::Utf::Utf32Le::Decode(std::begin(encodedSource), std::end(encodedSource), outString, Convert::Utf::UtfEncodingErrorPolicy::Skip, U"<ERR>");

	// Assert
	EXPECT_TRUE(customResult);
	EXPECT_EQ(U"<ERR>A", outString);
	EXPECT_EQ(static_cast<ptrdiff_t>(encodedSource.size()), std::distance(std::begin(encodedSource), customResult.iterator));
	EXPECT_EQ(1U, customResult.invalidSequencesCount);

	const char32_t* const emptyErrorMarks[] = { U"", nullptr };
	for (const char32_t* errorMark : emptyErrorMarks)
	{
		// Act
		outString.clear();
		const auto result = Convert::Utf::Utf32Le::Decode(std::begin(encodedSource), std::end(encodedSource), outString, Convert::Utf::UtfEncodingErrorPolicy::Skip, errorMark);

		// Assert
		EXPECT_TRUE(result);
		EXPECT_EQ(U"A", outString);
		EXPECT_EQ(static_cast<ptrdiff_t>(encodedSource.size()), std::distance(std::begin(encodedSource), result.iterator));
		EXPECT_EQ(1U, result.invalidSequencesCount);
	}
}

TEST(Utf32LeDecodeTest, ShouldReturnInvalidSequenceWhenDecodingInvalidCodePointWithThrowError)
{
	// Arrange
	std::u32string outString;
	const std::u32string encodedSource = NativeStringToLittleEndian(std::u32string(1, static_cast<char32_t>(0x110000)) + U"test");

	// Act
	const auto result = Convert::Utf::Utf32Le::Decode(std::begin(encodedSource), std::end(encodedSource), outString, Convert::Utf::UtfEncodingErrorPolicy::ThrowError);

	// Assert
	EXPECT_FALSE(result);
	EXPECT_EQ(Convert::Utf::UtfEncodingErrorCode::InvalidSequence, result.errorCode);
	EXPECT_TRUE(outString.empty());
	EXPECT_EQ(0, std::distance(std::begin(encodedSource), result.iterator));
	EXPECT_EQ(1U, result.invalidSequencesCount);
}

#pragma warning(pop)
