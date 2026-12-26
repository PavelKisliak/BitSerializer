/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include <gtest/gtest.h>
#include <iterator>
#include <string>
#include <string_view>
#include "bitserializer/convert.h"

using namespace BitSerializer;

TEST(UtfCodePoints, ShouldCountUtf8CodePoints)
{
	const std::string twoCodePoints = "a\xC3\xA9";
	const std::string emoji = "\xF0\x9F\x98\x80";

	EXPECT_EQ(0u, Convert::Utf::CountCodePoints(std::string_view()));
	EXPECT_EQ(3u, Convert::Utf::CountCodePoints(std::string_view("abc")));
	EXPECT_EQ(2u, Convert::Utf::CountCodePoints(std::string_view(twoCodePoints)));
	EXPECT_EQ(2u, Convert::Utf::Utf8::CountCodePoints(twoCodePoints.cbegin(), twoCodePoints.cend()));
	EXPECT_EQ(1u, Convert::Utf::CountCodePoints(std::string_view(emoji)));
}

TEST(UtfCodePoints, ShouldUseDocumentedHeuristicForInvalidUtf8)
{
	const std::string truncated = "\xC3";
	const std::string strayContinuation = "\x80";

	EXPECT_EQ(1u, Convert::Utf::CountCodePoints(std::string_view(truncated)));
	EXPECT_EQ(0u, Convert::Utf::CountCodePoints(std::string_view(strayContinuation)));
}

TEST(UtfCodePoints, ShouldCountUtf16CodePoints)
{
	std::u16string emoji(1, static_cast<char16_t>(0xD83D));
	emoji.push_back(static_cast<char16_t>(0xDE00));
	const std::u16string loneHigh(1, static_cast<char16_t>(0xD83D));
	const std::u16string loneLow(1, static_cast<char16_t>(0xDE00));

	EXPECT_EQ(0u, Convert::Utf::CountCodePoints(std::u16string_view()));
	EXPECT_EQ(2u, Convert::Utf::CountCodePoints(std::u16string_view(u"ab")));
	EXPECT_EQ(1u, Convert::Utf::CountCodePoints(std::u16string_view(emoji)));
	EXPECT_EQ(1u, Convert::Utf::Utf16::CountCodePoints(emoji.cbegin(), emoji.cend()));
	EXPECT_EQ(1u, Convert::Utf::CountCodePoints(std::u16string_view(loneHigh)));
	EXPECT_EQ(1u, Convert::Utf::CountCodePoints(std::u16string_view(loneLow)));
}

TEST(UtfCodePoints, ShouldCountUtf32CodePoints)
{
	const std::u32string emoji = U"\U0001F600";

	EXPECT_EQ(0u, Convert::Utf::CountCodePoints(std::u32string_view()));
	EXPECT_EQ(2u, Convert::Utf::CountCodePoints(std::u32string_view(U"ab")));
	EXPECT_EQ(1u, Convert::Utf::CountCodePoints(std::u32string_view(emoji)));
	EXPECT_EQ(1u, Convert::Utf::Utf32::CountCodePoints(emoji.cbegin(), emoji.cend()));
}

TEST(UtfCodePoints, ShouldDispatchByCharacterWidth)
{
	EXPECT_EQ(2u, Convert::Utf::CountCodePoints(std::string_view("ab")));
	EXPECT_EQ(2u, Convert::Utf::CountCodePoints(std::u16string_view(u"ab")));
	EXPECT_EQ(2u, Convert::Utf::CountCodePoints(std::u32string_view(U"ab")));
	EXPECT_EQ(2u, Convert::Utf::CountCodePoints(std::wstring_view(L"ab")));
}
