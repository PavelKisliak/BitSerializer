/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include <gtest/gtest.h>
#include <string>
#include <string_view>
#if defined __has_include && __has_include(<version>)
#include <version>
#endif
#if defined(__cpp_lib_memory_resource)
#include <memory_resource>
#endif
#include "testing_tools/string_like_test_types.h"

using namespace BitSerializer;

// NOLINTBEGIN(readability-convert-member-functions-to-static)

/**
 * @brief Test class with internal string conversions methods.
 */
class InternalConversionFixture
{
public:
	[[nodiscard]] std::string ToString() const { return {}; }
	[[nodiscard]] std::u16string ToU16String() const { return {}; }
	[[nodiscard]] std::u32string ToU32String() const { return {}; }

	void FromString(std::string_view) { }
	void FromString(std::wstring_view) { }
};

// NOLINTEND(readability-convert-member-functions-to-static)

/**
 * @brief Test class with external string conversions methods.
 */
class ExternalConversionFixture {};

[[maybe_unused]] static std::string to_string(const ExternalConversionFixture&) { return {}; }
[[maybe_unused]] static std::wstring to_wstring(const ExternalConversionFixture&) { return {}; }

/**
 * @brief Test class without any conversions methods (internal or external).
 */
class NotConvertibleFixture { };

//-----------------------------------------------------------------------------

TEST(ConvertTraits, ShouldDetectClassToStringMethod) {
	constexpr bool convertibleResult = Convert::Detail::has_internal_ToString_v<InternalConversionFixture, std::string>;
	EXPECT_TRUE(convertibleResult);
	constexpr bool notConvertibleResult = Convert::Detail::has_internal_ToString_v<NotConvertibleFixture, std::string>;
	EXPECT_FALSE(notConvertibleResult);
}

TEST(ConvertTraits, ShouldDetectClassToU16StringMethod) {
	constexpr bool convertibleResult = Convert::Detail::has_internal_ToString_v<InternalConversionFixture, std::u16string>;
	EXPECT_TRUE(convertibleResult);
	constexpr bool notConvertibleResult = Convert::Detail::has_internal_ToString_v<NotConvertibleFixture, std::u16string>;
	EXPECT_FALSE(notConvertibleResult);
}

TEST(ConvertTraits, ShouldDetectClassToU32StringMethod) {
	constexpr bool convertibleResult = Convert::Detail::has_internal_ToString_v<InternalConversionFixture, std::u32string>;
	EXPECT_TRUE(convertibleResult);
	constexpr bool notConvertibleResult = Convert::Detail::has_internal_ToString_v<NotConvertibleFixture, std::u32string>;
	EXPECT_FALSE(notConvertibleResult);
}

TEST(ConvertTraits, ShouldDetectClassFromStringMethod) {
	constexpr bool convertibleResult = Convert::Detail::has_internal_FromString_v<InternalConversionFixture, std::string>;
	EXPECT_TRUE(convertibleResult);
	constexpr bool notConvertibleResult = Convert::Detail::has_internal_FromString_v<NotConvertibleFixture, std::string>;
	EXPECT_FALSE(notConvertibleResult);
}

//-----------------------------------------------------------------------------

TEST(ConvertTraits, ShouldDetectGlobalTestToStringFunc) {
	constexpr bool convertibleResult = Convert::Detail::has_global_to_string_v<ExternalConversionFixture, std::string>;
	EXPECT_TRUE(convertibleResult);
	constexpr bool notConvertibleResult = Convert::Detail::has_global_to_string_v<NotConvertibleFixture, std::string>;
	EXPECT_FALSE(notConvertibleResult);
}

TEST(ConvertTraits, ShouldDetectGlobalTestToWStringFunc) {
	constexpr bool convertibleResult = Convert::Detail::has_global_to_string_v<ExternalConversionFixture, std::wstring>;
	EXPECT_TRUE(convertibleResult);
	constexpr bool notConvertibleResult = Convert::Detail::has_global_to_string_v<NotConvertibleFixture, std::wstring>;
	EXPECT_FALSE(notConvertibleResult);
}

//-----------------------------------------------------------------------------

TEST(ConvertTraits, ShouldDetectConversibilityToStringView) {
	EXPECT_TRUE(Convert::Detail::is_convertible_to_string_view_v<const std::string&>);
	EXPECT_TRUE(Convert::Detail::is_convertible_to_string_view_v<std::u16string&>);
	EXPECT_TRUE(Convert::Detail::is_convertible_to_string_view_v<std::u32string&>);
	
	EXPECT_TRUE(Convert::Detail::is_convertible_to_string_view_v<const char*>);
	EXPECT_TRUE(Convert::Detail::is_convertible_to_string_view_v<const char16_t*>);
	EXPECT_TRUE(Convert::Detail::is_convertible_to_string_view_v<const char32_t*>);

	// string_view must not be convertible (for avoid redundant conversion)
	EXPECT_FALSE(Convert::Detail::is_convertible_to_string_view_v<std::string_view>);
	EXPECT_FALSE(Convert::Detail::is_convertible_to_string_view_v<int>);
	EXPECT_FALSE(Convert::Detail::is_convertible_to_string_view_v<NotConvertibleFixture>);
}

//-----------------------------------------------------------------------------
TEST(ConvertTraits, ShouldDetectStringLikeTypesRegisteredViaMacro)
{
	EXPECT_TRUE(Convert::Detail::is_string_type_v<TestStringLikeType>);
	EXPECT_TRUE(Convert::Detail::is_string_type_v<TestStdStringLikeType>);
	EXPECT_TRUE(Convert::Detail::is_string_type_v<TestWStringLikeType>);
	EXPECT_TRUE(Convert::Detail::is_string_type_v<std::string>);
	EXPECT_TRUE(Convert::Detail::is_string_type_v<std::u16string>);
#if defined(__cpp_lib_memory_resource)
	EXPECT_TRUE(Convert::Detail::is_string_type_v<std::pmr::string>);
#endif
	EXPECT_FALSE(Convert::Detail::is_string_type_v<NotConvertibleFixture>);
	EXPECT_FALSE(Convert::Detail::is_string_type_v<int>);
}

TEST(ConvertTraits, ShouldDetectReadOnlyStringLikeTypes)
{
	EXPECT_TRUE(Convert::Detail::is_string_like_v<std::string>);
	EXPECT_TRUE(Convert::Detail::is_string_like_v<std::wstring>);
	EXPECT_TRUE(Convert::Detail::is_string_like_v<TestStringLikeType>);
	EXPECT_TRUE(Convert::Detail::is_string_like_v<TestStdStringLikeType>);
	EXPECT_TRUE(Convert::Detail::is_string_like_v<TestWStringLikeType>);
	EXPECT_TRUE(Convert::Detail::is_string_like_v<const char*>);
	EXPECT_TRUE(Convert::Detail::is_string_like_v<const char16_t*>);
	EXPECT_TRUE(Convert::Detail::is_string_like_v<std::string_view>);
	EXPECT_TRUE(Convert::Detail::is_string_like_v<std::u16string_view>);
	EXPECT_FALSE(Convert::Detail::is_string_like_v<NotConvertibleFixture>);
	EXPECT_FALSE(Convert::Detail::is_string_like_v<int>);
}

TEST(ConvertTraits, ShouldConvertStringLikeTypeToStringView)
{
	EXPECT_TRUE(Convert::Detail::is_convertible_to_string_view_v<TestStringLikeType>);
	EXPECT_TRUE(Convert::Detail::is_convertible_to_string_view_v<TestStdStringLikeType>);
	EXPECT_TRUE(Convert::Detail::is_convertible_to_string_view_v<TestWStringLikeType>);

	const TestStringLikeType value("Hello view");
	EXPECT_EQ(std::string_view("Hello view"), Convert::ToStringView(value));

	const TestStdStringLikeType stdValue("Hello std view");
	EXPECT_EQ(std::string_view("Hello std view"), Convert::ToStringView(stdValue));

	const TestWStringLikeType wValue(L"Hello wide view");
	EXPECT_EQ(std::wstring_view(L"Hello wide view"), Convert::ToStringView(wValue));
}

TEST(ConvertTraits, ShouldConvertStringLikeTypeToString)
{
	EXPECT_EQ("Hello convert", Convert::To<std::string>(TestStringLikeType("Hello convert")));
	EXPECT_EQ("Hello convert", Convert::To<std::string>(TestStdStringLikeType("Hello convert")));
	EXPECT_EQ("Hello convert", Convert::To<std::string>(TestWStringLikeType(L"Hello convert")));
}

//-----------------------------------------------------------------------------
TEST(ConvertTraits, ShouldDetectWhetherConversionIsPossible)
{
	EXPECT_TRUE((Convert::Detail::is_convert_supported_v<int, std::string>));
	EXPECT_TRUE((Convert::Detail::is_convert_supported_v<float, std::u16string>));
	EXPECT_TRUE((Convert::Detail::is_convert_supported_v<double, std::u32string>));

	EXPECT_TRUE((Convert::Detail::is_convert_supported_v<std::string, int>));
	EXPECT_TRUE((Convert::Detail::is_convert_supported_v<std::u16string, float>));
	EXPECT_TRUE((Convert::Detail::is_convert_supported_v<std::u32string, double>));

	EXPECT_TRUE((Convert::Detail::is_convert_supported_v<std::string_view, int>));
	EXPECT_TRUE((Convert::Detail::is_convert_supported_v<std::u16string_view, float>));
	EXPECT_TRUE((Convert::Detail::is_convert_supported_v<std::u32string_view, double>));

	EXPECT_TRUE((Convert::Detail::is_convert_supported_v<const char*, int>));
	EXPECT_TRUE((Convert::Detail::is_convert_supported_v<const char16_t*, float>));
	EXPECT_TRUE((Convert::Detail::is_convert_supported_v<const char32_t*, double>));

	// Test convert with internal string conversion methods (FromString(), ToString())
	EXPECT_TRUE((Convert::Detail::is_convert_supported_v<std::string, InternalConversionFixture>));
	EXPECT_TRUE((Convert::Detail::is_convert_supported_v<const char*, InternalConversionFixture>));
	EXPECT_TRUE((Convert::Detail::is_convert_supported_v<std::string_view, InternalConversionFixture>));
	EXPECT_TRUE((Convert::Detail::is_convert_supported_v<InternalConversionFixture, std::string>));

	// Test convert with externally overloaded conversion methods
	EXPECT_TRUE((Convert::Detail::is_convert_supported_v<ExternalConversionFixture, std::string>));

	EXPECT_TRUE((Convert::Detail::is_convert_supported_v<std::chrono::seconds, Detail::BinTimestamp>));
	EXPECT_TRUE((Convert::Detail::is_convert_supported_v<Detail::BinTimestamp, std::chrono::seconds>));

	// Test non-convertible classes
	EXPECT_FALSE((Convert::Detail::is_convert_supported_v<std::string_view, NotConvertibleFixture>));
	EXPECT_FALSE((Convert::Detail::is_convert_supported_v<NotConvertibleFixture, std::string>));
}
