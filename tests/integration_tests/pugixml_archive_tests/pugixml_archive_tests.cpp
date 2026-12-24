/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include <cstdlib>
#include "testing_tools/common_test_methods.h"
#include "testing_tools/string_like_test_types.h"
#include "testing_tools/common_xml_test_methods.h"
#include "bitserializer/pugixml_archive.h"

// STD types
#include "bitserializer/types/std/atomic.h"
#include "bitserializer/types/std/chrono.h"
#include "bitserializer/types/std/ctime.h"
#include "bitserializer/types/std/optional.h"
#include "bitserializer/types/std/pair.h"
#include "bitserializer/types/std/tuple.h"
#include "bitserializer/types/std/variant.h"
#include "bitserializer/types/std/memory.h"
#include "bitserializer/types/std/filesystem.h"

// STD types (test fixtures)
#include "testing_tools/auto_fixture/std/array.h"
#include "testing_tools/auto_fixture/std/atomic.h"
#include "testing_tools/auto_fixture/std/chrono.h"
#include "testing_tools/auto_fixture/std/filesystem.h"
#include "testing_tools/auto_fixture/std/memory.h"
#include "testing_tools/auto_fixture/std/optional.h"
#include "testing_tools/auto_fixture/std/pair.h"
#include "testing_tools/auto_fixture/std/tuple.h"
#include "testing_tools/auto_fixture/std/variant.h"
#include "testing_tools/auto_fixture/std/vector.h"

using BitSerializer::Xml::PugiXml::XmlArchive;

//-----------------------------------------------------------------------------
// Tests of serialization for c-arrays (at root scope of archive)
//-----------------------------------------------------------------------------
TEST(PugiXmlArchive, SerializeArrayWithKeyOnRootLevel) {
	TestSerializeArray<XmlArchive, int16_t>();
}

TEST(PugiXmlArchive, SerializeArrayOfBooleans) {
	TestSerializeArray<XmlArchive, bool>();
}

TEST(PugiXmlArchive, SerializeArrayOfChars) {
	TestSerializeArray<XmlArchive, char>();
	TestSerializeArray<XmlArchive, unsigned char>();
}

TEST(PugiXmlArchive, SerializeArrayOfIntegers) {
	TestSerializeArray<XmlArchive, uint16_t>();
	TestSerializeArray<XmlArchive, int64_t>();

	// Test serialize platform dependent types
	TestSerializeArray<XmlArchive, long>();
	TestSerializeArray<XmlArchive, size_t>();
}

TEST(PugiXmlArchive, SerializeArrayOfFloats) {
	TestSerializeArray<XmlArchive, float>();
	TestSerializeArray<XmlArchive, double>();
}

TEST(PugiXmlArchive, SerializeArrayWithSpecialNumbersToStream)
{
	if constexpr (std::numeric_limits<double>::has_infinity)
	{
		TestClassWithSubTypes<float> testArray1[3] = { 1.0f, std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity() };
		TestSerializeArrayToStream<XmlArchive>(testArray1);

		TestClassWithSubTypes<double> testArray2[3] = { 1.0, std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity() };
		TestSerializeArrayToStream<XmlArchive>(testArray2);
	}

	if constexpr (std::numeric_limits<double>::has_quiet_NaN)
	{
		TestClassWithSubTypes<float> testArray1[3] = { 1.0f, std::numeric_limits<float>::quiet_NaN(), 2.0f };
		TestSerializeArrayToStream<XmlArchive>(testArray1);

		TestClassWithSubTypes<double> testArray2[3] = { 1.0, std::numeric_limits<double>::quiet_NaN(), 2.0 };
		TestSerializeArrayToStream<XmlArchive>(testArray2);
	}
}

TEST(PugiXmlArchive, SerializeArrayOfNullptrs) {
	TestSerializeArray<XmlArchive, std::nullptr_t>();
}

TEST(PugiXmlArchive, SerializeArrayOfStrings) {
	TestSerializeArray<XmlArchive, std::string>();
}

TEST(PugiXmlArchive, SerializeArrayOfUnicodeStrings) {
	TestSerializeArray<XmlArchive, std::wstring>();
	TestSerializeArray<XmlArchive, std::u16string>();
	TestSerializeArray<XmlArchive, std::u32string>();
}

TEST(PugiXmlArchive, SerializeArrayOfClasses) {
	TestSerializeArray<XmlArchive, TestPointClass>();
}

TEST(PugiXmlArchive, SerializeTwoDimensionalArray) {
	TestSerializeTwoDimensionalArray<XmlArchive, int32_t>();
}

TEST(PugiXmlArchive, ShouldThrowWhenOpeningScopeAfterArrayEnd) {
	// Arrange
	pugi::xml_document doc;
	auto arrayNode = doc.append_child("root").append_child("items");
	arrayNode.append_child("item").text().set("1");
	BitSerializer::SerializationContext context(BitSerializer::DefaultOptions);
	BitSerializer::Xml::PugiXml::Detail::PugiXmlArrayScope<BitSerializer::SerializeMode::Load> arrayScope(arrayNode, context);
	int value = 0;

	// Act / Assert
	ASSERT_EQ(BitSerializer::SerializationResult::Value, arrayScope.SerializeValue(value));
	ASSERT_TRUE(arrayScope.IsEnd());
	EXPECT_THROW(arrayScope.OpenObjectScope(1), BitSerializer::SerializationException);
}

//-----------------------------------------------------------------------------
// Tests of serialization for classes
//-----------------------------------------------------------------------------
TEST(PugiXmlArchive, SerializeClassWithKeyOnRootLevel) {
	TestClassWithSubTypes<int16_t> testValue;
	TestSerializeType<XmlArchive>(BitSerializer::KeyValue("Root", testValue));
}

TEST(PugiXmlArchive, SerializeConstClassWithKeyOnRootLevel) {
	const auto expected = BuildFixture<TestPointClass>();
	std::string outputArchive;
	BitSerializer::SaveObject<XmlArchive>(BitSerializer::KeyValue("Point", expected), outputArchive);
	TestPointClass actual;
	BitSerializer::LoadObject<XmlArchive>(BitSerializer::KeyValue("Point", actual), outputArchive);
	EXPECT_EQ(expected, actual);
}

TEST(PugiXmlArchive, SerializeClassWithMemberBoolean) {
	TestSerializeType<XmlArchive>(TestClassWithSubTypes<bool>(false));
	TestSerializeType<XmlArchive>(TestClassWithSubTypes<bool>(true));
}

TEST(PugiXmlArchive, SerializeClassWithMemberInteger) {
	TestSerializeType<XmlArchive>(BuildFixture<TestClassWithSubTypes<int8_t, uint8_t, int64_t, uint64_t, size_t>>());
	TestSerializeType<XmlArchive>(TestClassWithSubTypes(std::numeric_limits<int64_t>::min(), std::numeric_limits<uint64_t>::max()));
}

TEST(PugiXmlArchive, SerializeClassWithMemberFloat) {
	TestSerializeType<XmlArchive>(TestClassWithSubTypes(std::numeric_limits<float>::min(), 0.0f, std::numeric_limits<float>::max()));
}

TEST(PugiXmlArchive, SerializeClassWithMemberDouble) {
	TestSerializeType<XmlArchive>(TestClassWithSubTypes(std::numeric_limits<double>::min(), 0.0, std::numeric_limits<double>::max()));
}

TEST(PugiXmlArchive, SerializeClassWithSpecialNumbers)
{
	if constexpr (std::numeric_limits<double>::has_infinity)
	{
		TestSerializeType<XmlArchive>(TestClassWithSubType(std::numeric_limits<float>::infinity()));
		TestSerializeType<XmlArchive>(TestClassWithSubType(-std::numeric_limits<float>::infinity()));

		TestSerializeType<XmlArchive>(TestClassWithSubType(std::numeric_limits<double>::infinity()));
		TestSerializeType<XmlArchive>(TestClassWithSubType(-std::numeric_limits<double>::infinity()));
	}

	if constexpr (std::numeric_limits<double>::has_quiet_NaN)
	{
		TestSerializeType<XmlArchive>(TestClassWithSubType(-std::numeric_limits<float>::quiet_NaN()));
		TestSerializeType<XmlArchive>(TestClassWithSubType(-std::numeric_limits<double>::quiet_NaN()));
	}
}

TEST(PugiXmlArchive, SerializeClassWithMemberNullptr) {
	TestSerializeType<XmlArchive>(BuildFixture<TestClassWithSubTypes<std::nullptr_t>>());
}

TEST(PugiXmlArchive, SerializeClassWithMemberString) {
	TestSerializeType<XmlArchive>(BuildFixture<TestClassWithSubTypes<std::string, std::wstring, std::u16string, std::u32string>>());
}

TEST(PugiXmlArchive, SerializeClassWithExternalSerializeFunction) {
	TestSerializeType<XmlArchive, TestClassWithExternalSerialization>();
}

TEST(PugiXmlArchive, SerializeClassHierarchy) {
	TestSerializeType<XmlArchive, TestClassWithInheritance<TestPointClass>>();
	TestSerializeType<XmlArchive, TestClassWithInheritance<TestClassWithExternalSerialization>>();
}

TEST(PugiXmlArchive, SerializeClassWithSubClass) {
	using TestClassType = TestClassWithSubTypes<TestClassWithSubTypes<int64_t>>;
	TestSerializeType<XmlArchive>(BuildFixture<TestClassType>());
}

TEST(PugiXmlArchive, SerializeClassWithSubArray) {
	TestSerializeType<XmlArchive>(BuildFixture<TestClassWithSubArray<int64_t>>());
}

TEST(PugiXmlArchive, SerializeClassWithSubArrayOfClasses) {
	TestSerializeType<XmlArchive>(BuildFixture<TestClassWithSubArray<TestPointClass>>());
}

TEST(PugiXmlArchive, SerializeClassWithSubTwoDimArray) {
	TestSerializeType<XmlArchive>(BuildFixture<TestClassWithSubTwoDimArray<int32_t>>());
}

TEST(PugiXmlArchive, ShouldAllowToLoadBooleanFromInteger)
{
	TestClassWithSubType<bool> actual(false);
	BitSerializer::LoadObject<XmlArchive>(actual, "<root><TestValue>1</TestValue></root>");
	EXPECT_EQ(true, actual.GetValue());
}

TEST(PugiXmlArchive, ShouldAllowToLoadFloatFromInteger)
{
	TestClassWithSubType<float> actual(0);
	BitSerializer::LoadObject<XmlArchive>(actual, "<root><TestValue>100</TestValue></root>");
	EXPECT_EQ(100, actual.GetValue());
}

TEST(PugiXmlArchive, ShouldVisitKeysInObjectScopeWhenReadValues)
{
	TestVisitKeysInObjectScope<XmlArchive>();
}

TEST(PugiXmlArchive, ShouldVisitKeysInObjectScopeWhenSkipValues)
{
	TestVisitKeysInObjectScope<XmlArchive>(true);
}

TEST(PugiXmlArchive, SerializeClassInReverseOrder)
{
	auto fixture = BuildFixture<TestClassWithReverseLoad<int, bool, float, std::string>>();
	TestSerializeType<XmlArchive>(fixture);
}

TEST(PugiXmlArchive, SerializeClassInReverseOrderWithSubArray)
{
	auto fixture = BuildFixture<TestClassWithReverseLoad<int, bool, std::array<uint64_t, 5>, std::string>>();
	TestSerializeType<XmlArchive>(fixture);
}

TEST(PugiXmlArchive, SerializeClassInReverseOrderWithSubObject)
{
	auto fixture = BuildFixture<TestClassWithReverseLoad<int, bool, TestPointClass, std::string>>();
	TestSerializeType<XmlArchive>(fixture);
}

TEST(PugiXmlArchive, SerializeClassWithSkippingFields)
{
	TestClassWithVersioning arrayOfObjects[3];
	BuildFixture(arrayOfObjects);
	TestSerializeType<XmlArchive>(arrayOfObjects);
}

//-----------------------------------------------------------------------------
// Tests of serialization for attributes
//-----------------------------------------------------------------------------
TEST(PugiXmlArchive, SerializeAttributesWithBoolean) {
	TestSerializeType<XmlArchive>(BuildFixture<TestClassWithAttributes<bool>>());
}

TEST(PugiXmlArchive, SerializeAttributesWithIntegers) {
	TestSerializeType<XmlArchive>(BuildFixture<TestClassWithAttributes<int8_t, uint8_t, int64_t, uint64_t>>());
}

TEST(PugiXmlArchive, SerializeAttributesWithFloats) {
	TestSerializeType<XmlArchive>(BuildFixture<TestClassWithAttributes<float, double>>());
}

TEST(PugiXmlArchive, SerializeAttributesWithNullptr) {
	TestSerializeType<XmlArchive>(BuildFixture<TestClassWithAttributes<std::nullptr_t>>());
}

TEST(PugiXmlArchive, SerializeAttributesWithString) {
	TestSerializeType<XmlArchive>(BuildFixture<TestClassWithAttributes<std::string, std::wstring>>());
}

TEST(PugiXmlArchive, ShouldKeepValueWhenAttributeIsMissing) {
	TestClassWithAttributes<int> intValue(42);
	BitSerializer::LoadObject<XmlArchive>(intValue, "<root/>");
	EXPECT_EQ(42, std::get<0>(intValue));

	TestClassWithAttributes<std::string> stringValue("initial");
	BitSerializer::LoadObject<XmlArchive>(stringValue, "<root/>");
	EXPECT_EQ("initial", std::get<0>(stringValue));

	TestClassWithAttributes<std::nullptr_t> nullValue(nullptr);
	EXPECT_NO_THROW(BitSerializer::LoadObject<XmlArchive>(nullValue, "<root/>"));
}

//-----------------------------------------------------------------------------
// Tests format output XML
//-----------------------------------------------------------------------------
TEST(PugiXmlArchive, SaveWithFormatting) {
	TestSaveFormattedXml<XmlArchive>();
}

#ifdef PUGIXML_HAS_STRING_VIEW
//-----------------------------------------------------------------------------
// Native `std::string_view` keys (passed through without conversion to key_type)
//-----------------------------------------------------------------------------
TEST(PugiXmlArchive, SerializeWithStringViewKey)
{
	using string_view_type = XmlArchive::string_view_type;
	constexpr string_view_type key = PUGIXML_TEXT("TestValue");
	static_assert(std::is_same_v<decltype(BitSerializer::Detail::ToArchiveKey<XmlArchive>(key)), const string_view_type&>);

	TestSerializeType<XmlArchive, TestClassWithStringViewKey<int>>();
	TestSerializeType<XmlArchive, TestClassWithStringViewKey<std::string>>();
}
#endif

//-----------------------------------------------------------------------------
// Tests streams / files
//-----------------------------------------------------------------------------
TEST(PugiXmlArchive, SerializeClassToStream) {
	TestSerializeClassToStream<XmlArchive>(BuildFixture<TestPointClass>());
}

TEST(PugiXmlArchive, SaveObjectWithExplicitOutputStreamType) {
	TestSaveObjectWithExplicitOutputStream<XmlArchive>(BuildFixture<TestPointClass>());
}

TEST(PugiXmlArchive, SerializeArrayOfClassesToStream)
{
	TestClassWithSubTypes<short, int, long, size_t, double, std::string> testArray[3];
	BuildFixture(testArray);
	TestSerializeArrayToStream<XmlArchive>(testArray);
}

TEST(PugiXmlArchive, SerializeUnicodeToUtf8Stream) {
	TestClassWithSubType<std::wstring> TestValue(L"Привет мир!");
	TestSerializeClassToStream<XmlArchive>(TestValue);
}

TEST(PugiXmlArchive, LoadFromUtf8Stream) {
	TestLoadXmlFromEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf8>(false);
}
TEST(PugiXmlArchive, LoadFromUtf8StreamWithBom) {
	TestLoadXmlFromEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf8>(true);
}

TEST(PugiXmlArchive, LoadFromUtf16LeStream) {
	TestLoadXmlFromEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf16Le>(false);
}
TEST(PugiXmlArchive, LoadFromUtf16LeStreamWithBom) {
	TestLoadXmlFromEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf16Le>(true);
}

TEST(PugiXmlArchive, LoadFromUtf16BeStream) {
	TestLoadXmlFromEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf16Be>(false);
}
TEST(PugiXmlArchive, LoadFromUtf16BeStreamWithBom) {
	TestLoadXmlFromEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf16Be>(true);
}

TEST(PugiXmlArchive, LoadFromUtf32LeStream) {
	TestLoadXmlFromEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf32Le>(false);
}
TEST(PugiXmlArchive, LoadFromUtf32LeStreamWithBom) {
	TestLoadXmlFromEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf32Le>(true);
}

TEST(PugiXmlArchive, LoadFromUtf32BeStream) {
	TestLoadXmlFromEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf32Be>(false);
}
TEST(PugiXmlArchive, LoadFromUtf32BeStreamWithBom) {
	TestLoadXmlFromEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf32Be>(true);
}

TEST(PugiXmlArchive, SaveToUtf8Stream) {
	TestSaveXmlToEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf8>(false);
}
TEST(PugiXmlArchive, SaveToUtf8StreamWithBom) {
	TestSaveXmlToEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf8>(true);
}

TEST(PugiXmlArchive, SaveToUtf16LeStream) {
	TestSaveXmlToEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf16Le>(false);
}
TEST(PugiXmlArchive, SaveToUtf16LeStreamWithBom) {
	TestSaveXmlToEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf16Le>(true);
}

TEST(PugiXmlArchive, SaveToUtf16BeStream) {
	TestSaveXmlToEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf16Be>(false);
}
TEST(PugiXmlArchive, SaveToUtf16BeStreamWithBom) {
	TestSaveXmlToEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf16Be>(true);
}

TEST(PugiXmlArchive, SaveToUtf32LeStream) {
	TestSaveXmlToEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf32Le>(false);
}
TEST(PugiXmlArchive, SaveToUtf32LeStreamWithBom) {
	TestSaveXmlToEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf32Le>(true);
}

TEST(PugiXmlArchive, SaveToUtf32BeStream) {
	TestSaveXmlToEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf32Be>(false);
}
TEST(PugiXmlArchive, SaveToUtf32BeStreamWithBom) {
	TestSaveXmlToEncodedStream<XmlArchive, BitSerializer::Convert::Utf::Utf32Be>(true);
}

TEST(PugiXmlArchive, ThrowExceptionWhenUnsupportedStreamEncoding)
{
	BitSerializer::SerializationOptions serializationOptions;
	serializationOptions.streamOptions.encoding = static_cast<BitSerializer::Convert::Utf::UtfType>(-1);  // NOLINT(clang-analyzer-optin.core.EnumCastOutOfRange)
	std::stringstream outputStream;
	auto testObj = BuildFixture<TestClassWithSubTypes<std::string>>();
	EXPECT_THROW(BitSerializer::SaveObject<XmlArchive>(testObj, outputStream, serializationOptions), BitSerializer::SerializationException);
}

TEST(PugiXmlArchive, SerializeToFile) {
	TestSerializeArrayToFile<XmlArchive>();
	TestSerializeArrayToFile<XmlArchive>(true);
}

TEST(PugiXmlArchive, SerializeToFileThrowExceptionWhenAlreadyExists) {
	TestThrowExceptionWhenFileAlreadyExists<XmlArchive>();
}

//-----------------------------------------------------------------------------
// Tests of errors handling
//-----------------------------------------------------------------------------
TEST(PugiXmlArchive, ThrowExceptionWhenBadSyntaxInSource) {
	auto fixture = BuildFixture<TestClassWithSubTypes<std::string>>();
	EXPECT_THROW(BitSerializer::LoadObject<XmlArchive>(fixture, "<root>Hello"), BitSerializer::ParsingException);
}

TEST(PugiXmlArchive, ThrowParsingExceptionWhenBadSyntaxInInputStream) {
	auto fixture = BuildFixture<TestClassWithSubTypes<std::string>>();
	std::istringstream inputStream("<root>Hello");
	EXPECT_THROW(BitSerializer::LoadObject<XmlArchive>(fixture, inputStream), BitSerializer::ParsingException);
}

TEST(PugiXmlArchive, ThrowParsingExceptionWithCorrectPosition)
{
	const std::string testJson = R"(<root>
	<object>
		<x>10</x>
		<y>20</y>
	<object>
		<x>10</x>
		y>20</y>
	<object>
</root>)";
	TestPointClass testList[2];
	try
	{
		BitSerializer::LoadObject<XmlArchive>(testList, testJson);
		EXPECT_FALSE(true);
	}
	catch (const BitSerializer::ParsingException& ex)
	{
		EXPECT_TRUE(ex.offset > 63 && ex.offset < testJson.size());
	}
	catch (const std::exception&)
	{
		EXPECT_FALSE(true);
	}
}

//-----------------------------------------------------------------------------
TEST(PugiXmlArchive, ThrowValidationExceptionWhenMissedRequiredValue) {
	TestValidationForNamedValues<XmlArchive, TestClassForCheckValidation<bool>>();
	TestValidationForNamedValues<XmlArchive, TestClassForCheckValidation<int>>();
	TestValidationForNamedValues<XmlArchive, TestClassForCheckValidation<double>>();
	TestValidationForNamedValues<XmlArchive, TestClassForCheckValidation<std::string>>();
	TestValidationForNamedValues<XmlArchive, TestClassForCheckValidation<TestPointClass>>();
	TestValidationForNamedValues<XmlArchive, TestClassForCheckValidation<int[3]>>();
}

TEST(PugiXmlArchive, ValidateMissingField)
{
	TestValidationStatusesOnMissingField<XmlArchive>();
}

TEST(PugiXmlArchive, ValidateNullValue)
{
	TestValidationStatusesOnNull<XmlArchive>();
}

TEST(PugiXmlArchive, FallbackOnSkippedValue)
{
	TestFallbackOnSkippedValue<XmlArchive>();
}

//-----------------------------------------------------------------------------
// Test MismatchedTypesPolicy::ThrowError
//-----------------------------------------------------------------------------
TEST(PugiXmlArchive, ThrowMismatchedTypesExceptionWhenLoadIntToBoolean) {
	TestMismatchedFieldPolicy<XmlArchive, int, bool>(BitSerializer::MismatchedTypesPolicy::ThrowError);
	TestMismatchedFieldPolicy<XmlArchive, uint32_t, bool>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}
TEST(PugiXmlArchive, ThrowMismatchedTypesExceptionWhenLoadStringToBoolean) {
	TestMismatchedFieldPolicy<XmlArchive, std::string, bool>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}
TEST(PugiXmlArchive, ThrowMismatchedTypesExceptionWhenLoadStringToInteger) {
	TestMismatchedFieldPolicy<XmlArchive, std::string, int32_t>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}
TEST(PugiXmlArchive, ThrowMismatchedTypesExceptionWhenLoadStringToFloat) {
	TestMismatchedFieldPolicy<XmlArchive, std::string, float>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}
TEST(PugiXmlArchive, ThrowMismatchedTypesExceptionWhenLoadSignedToUnsigned) {
	TestMismatchedFieldPolicy<XmlArchive, int32_t, bool>(BitSerializer::MismatchedTypesPolicy::ThrowError);
	TestMismatchedFieldPolicy<XmlArchive, int32_t, uint32_t>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

TEST(PugiXmlArchive, ThrowSerializationExceptionWhenLoadFloatToInteger) {
	TestMismatchedFieldPolicy<XmlArchive, float, uint32_t>(BitSerializer::MismatchedTypesPolicy::ThrowError);
	TestMismatchedFieldPolicy<XmlArchive, double, uint32_t>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

TEST(PugiXmlArchive, ThrowMismatchedTypesExceptionWhenLoadIntegerToArray) {
	TestMismatchedFieldPolicy<XmlArchive, int32_t, int32_t[3]>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}
TEST(PugiXmlArchive, ThrowMismatchedTypesExceptionWhenLoadIntegerToObject) {
	TestMismatchedFieldPolicy<XmlArchive, int32_t, TestPointClass>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

TEST(PugiXmlArchive, ThrowMismatchedTypesExceptionWhenLoadArrayOfArrays) {
	TestRootMismatchPolicy<XmlArchive, int[2], int[2][3]>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

//-----------------------------------------------------------------------------
// Test MismatchedTypesPolicy::Skip
//-----------------------------------------------------------------------------
TEST(PugiXmlArchive, ThrowValidationExceptionWhenLoadIntToBoolean) {
	TestMismatchedFieldPolicy<XmlArchive, int, bool>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestMismatchedFieldPolicy<XmlArchive, uint32_t, bool>(BitSerializer::MismatchedTypesPolicy::Skip);
}
TEST(PugiXmlArchive, ThrowValidationExceptionWhenLoadStringToBoolean) {
	TestMismatchedFieldPolicy<XmlArchive, std::string, bool>(BitSerializer::MismatchedTypesPolicy::Skip);
}
TEST(PugiXmlArchive, ThrowValidationExceptionWhenLoadStringToInteger) {
	TestMismatchedFieldPolicy<XmlArchive, std::string, int32_t>(BitSerializer::MismatchedTypesPolicy::Skip);
}
TEST(PugiXmlArchive, ThrowValidationExceptionWhenLoadStringToFloat) {
	TestMismatchedFieldPolicy<XmlArchive, std::string, float>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestMismatchedFieldPolicy<XmlArchive, std::string, double>(BitSerializer::MismatchedTypesPolicy::Skip);
}

TEST(PugiXmlArchive, ThrowValidationExceptionWhenLoadFloatToInteger) {
	TestMismatchedFieldPolicy<XmlArchive, float, uint32_t>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestMismatchedFieldPolicy<XmlArchive, double, uint32_t>(BitSerializer::MismatchedTypesPolicy::Skip);
}
TEST(PugiXmlArchive, ThrowValidationExceptionWhenLoadNullToAnyType) {
	// It doesn't matter what kind of MismatchedTypesPolicy is used, should throw only validation exception
	TestMismatchedFieldPolicy<XmlArchive, std::nullptr_t, bool>(BitSerializer::MismatchedTypesPolicy::ThrowError);
	TestMismatchedFieldPolicy<XmlArchive, std::nullptr_t, uint32_t>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestMismatchedFieldPolicy<XmlArchive, std::nullptr_t, double>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

TEST(PugiXmlArchive, ThrowValidationExceptionWhenLoadIntegerToArray) {
	TestMismatchedFieldPolicy<XmlArchive, int32_t, int32_t[3]>(BitSerializer::MismatchedTypesPolicy::Skip);
}
TEST(PugiXmlArchive, ThrowValidationExceptionWhenLoadIntegerToObject) {
	TestMismatchedFieldPolicy<XmlArchive, int32_t, TestPointClass>(BitSerializer::MismatchedTypesPolicy::Skip);
}

TEST(PugiXmlArchive, SkipValueWhenLoadArrayOfArrays)
{
	TestRootMismatchPolicy<XmlArchive, int[2], int[2][3]>(BitSerializer::MismatchedTypesPolicy::Skip, [](const auto& target) {
		const int expected[2][3]{};
		GTestExpectEq(expected, target);
	});
}

//-----------------------------------------------------------------------------
// Tests of skipped array values
//-----------------------------------------------------------------------------
TEST(PugiXmlArchive, ShouldConsumeArraySlotForSkippedValue)
{
	TestSkippedArrayValues<XmlArchive>();
}

TEST(PugiXmlArchive, ShouldConsumeArraySlotForMismatchedValue)
{
	const std::vector<std::string> source{ "not a number", "5" };
	std::string input;
	BitSerializer::SaveObject<XmlArchive>(source, input);
	TestMismatchedArrayValue<XmlArchive>(input);
}

TEST(PugiXmlArchive, ShouldSkipMismatchedObjectInArrayWhenPolicyIsSkip)
{
	TestMismatchedObjectArrayValue<XmlArchive>();
}

//-----------------------------------------------------------------------------
// Test OverflowNumberPolicy::ThrowError
//-----------------------------------------------------------------------------
TEST(PugiXmlArchive, ThrowSerializationExceptionWhenOverflowInt8) {
	TestOverflowNumberPolicy<XmlArchive, int16_t, int8_t>(BitSerializer::OverflowNumberPolicy::ThrowError);
	TestOverflowNumberPolicy<XmlArchive, uint16_t, uint8_t>(BitSerializer::OverflowNumberPolicy::ThrowError);
}
TEST(PugiXmlArchive, ThrowSerializationExceptionWhenOverflowInt16) {
	TestOverflowNumberPolicy<XmlArchive, int32_t, int16_t>(BitSerializer::OverflowNumberPolicy::ThrowError);
	TestOverflowNumberPolicy<XmlArchive, uint32_t, uint16_t>(BitSerializer::OverflowNumberPolicy::ThrowError);
}
TEST(PugiXmlArchive, ThrowSerializationExceptionWhenOverflowInt32) {
	TestOverflowNumberPolicy<XmlArchive, int64_t, int32_t>(BitSerializer::OverflowNumberPolicy::ThrowError);
	TestOverflowNumberPolicy<XmlArchive, uint64_t, uint32_t>(BitSerializer::OverflowNumberPolicy::ThrowError);
}
TEST(PugiXmlArchive, ThrowSerializationExceptionWhenOverflowFloat) {
	TestOverflowNumberPolicy<XmlArchive, double, float>(BitSerializer::OverflowNumberPolicy::ThrowError);
}

//-----------------------------------------------------------------------------
// Test OverflowNumberPolicy::Skip
//-----------------------------------------------------------------------------
TEST(PugiXmlArchive, ThrowValidationExceptionWhenNumberOverflowInt8) {
	TestOverflowNumberPolicy<XmlArchive, int16_t, int8_t>(BitSerializer::OverflowNumberPolicy::Skip);
	TestOverflowNumberPolicy<XmlArchive, uint16_t, uint8_t>(BitSerializer::OverflowNumberPolicy::Skip);
}
TEST(PugiXmlArchive, ThrowValidationExceptionWhenNumberOverflowInt16) {
	TestOverflowNumberPolicy<XmlArchive, int32_t, int16_t>(BitSerializer::OverflowNumberPolicy::Skip);
	TestOverflowNumberPolicy<XmlArchive, uint32_t, uint16_t>(BitSerializer::OverflowNumberPolicy::Skip);
}
TEST(PugiXmlArchive, ThrowValidationExceptionWhenNumberOverflowInt32) {
	TestOverflowNumberPolicy<XmlArchive, int64_t, int32_t>(BitSerializer::OverflowNumberPolicy::Skip);
	TestOverflowNumberPolicy<XmlArchive, uint64_t, uint32_t>(BitSerializer::OverflowNumberPolicy::Skip);
}
TEST(PugiXmlArchive, ThrowValidationExceptionWhenNumberOverflowFloat) {
	TestOverflowNumberPolicy<XmlArchive, double, float>(BitSerializer::OverflowNumberPolicy::Skip);
}

//-----------------------------------------------------------------------------
// Test UtfEncodingErrorPolicy
//-----------------------------------------------------------------------------
TEST(PugiXmlArchive, ThrowSerializationExceptionWhenEncodingError) {
	TestEncodingPolicy<XmlArchive>(BitSerializer::Convert::Utf::UtfEncodingErrorPolicy::ThrowError);
}

TEST(PugiXmlArchive, ShouldSkipInvalidUtfWhenPolicyIsSkip) {
	TestEncodingPolicy<XmlArchive>(BitSerializer::Convert::Utf::UtfEncodingErrorPolicy::Skip);
}

//-----------------------------------------------------------------------------
// Tests of `std::optional` (additional coverage of MismatchedTypesPolicy handling)
//-----------------------------------------------------------------------------
TEST(PugiXmlArchive, SerializeStdOptionalAsObjectMember)
{
	// Simple types as members of object
	TestSerializeType<XmlArchive, TestClassWithSubType<std::optional<bool>>>();
	TestSerializeType<XmlArchive, TestClassWithSubType<std::optional<bool>>>(TestClassWithSubType(std::optional<bool>(std::nullopt)));

	TestSerializeType<XmlArchive, TestClassWithSubType<std::optional<int>>>();
	TestSerializeType<XmlArchive, TestClassWithSubType<std::optional<int>>>(TestClassWithSubType(std::optional<int>(std::nullopt)));

	TestSerializeType<XmlArchive, TestClassWithSubType<std::optional<float>>>();
	TestSerializeType<XmlArchive, TestClassWithSubType<std::optional<float>>>(TestClassWithSubType(std::optional<float>(std::nullopt)));

	TestSerializeType<XmlArchive, TestClassWithSubType<std::optional<std::string>>>();
	TestSerializeType<XmlArchive, TestClassWithSubType<std::optional<std::string>>>(TestClassWithSubType(std::optional<std::string>(std::nullopt)));

	// Object as member of object
	TestSerializeType<XmlArchive, TestClassWithSubType<std::optional<TestPointClass>>>();
	TestSerializeType<XmlArchive, TestClassWithSubType<std::optional<TestPointClass>>>(TestClassWithSubType(std::optional<TestPointClass>(std::nullopt)));

	// Array as member of object
	TestSerializeType<XmlArchive, TestClassWithSubType<std::optional<std::vector<int>>>>();
	TestSerializeType<XmlArchive, TestClassWithSubType<std::optional<std::vector<int>>>>(TestClassWithSubType(std::optional<std::vector<int>>(std::nullopt)));
}

//-----------------------------------------------------------------------------
// Tests of nullable fields with `OmitIfNull`
//-----------------------------------------------------------------------------
TEST(PugiXmlArchive, SerializeOmitIfNullShouldSkipEmptyElements)
{
	// Empty values are omitted
	TestClassWithNullableValues source[1];
	const auto emptyOutput = BitSerializer::SaveObject<XmlArchive>(source);
	EXPECT_EQ(std::string::npos, emptyOutput.find("optionalInt"));
	EXPECT_EQ(std::string::npos, emptyOutput.find("sharedInt"));
	EXPECT_EQ(std::string::npos, emptyOutput.find("uniqueInt"));

	// Non-empty values are written
	source[0].optionalInt = 7;
	source[0].sharedInt = std::make_shared<int>(8);
	source[0].uniqueInt = std::make_unique<int>(9);
	const auto output = BitSerializer::SaveObject<XmlArchive>(source);
	EXPECT_NE(std::string::npos, output.find("optionalInt"));
	EXPECT_NE(std::string::npos, output.find("sharedInt"));
	EXPECT_NE(std::string::npos, output.find("uniqueInt"));
}

TEST(PugiXmlArchive, SerializeOmitIfNullShouldSkipEmptyAttributesAndProperties)
{
	// Empty values are omitted, including `PropertyValue` which defaults to an attribute
	TestClassWithNullableXmlFields source;
	const auto emptyOutput = BitSerializer::SaveObject<XmlArchive>(source);
	EXPECT_EQ(std::string::npos, emptyOutput.find("attributeText"));
	EXPECT_EQ(std::string::npos, emptyOutput.find("propertyText"));
	EXPECT_EQ(std::string::npos, emptyOutput.find("attributeNumber"));

	// Non-empty values are written as attributes
	source.attributeText = "text";
	source.propertyText = "property";
	source.attributeNumber = std::make_shared<int>(5);
	const auto output = BitSerializer::SaveObject<XmlArchive>(source);
	EXPECT_NE(std::string::npos, output.find("attributeText=\"text\""));
	EXPECT_NE(std::string::npos, output.find("propertyText=\"property\""));
	EXPECT_NE(std::string::npos, output.find("attributeNumber=\"5\""));

	// Load back the saved attributes
	TestClassWithNullableXmlFields target;
	BitSerializer::LoadObject<XmlArchive>(target, output);
	ASSERT_TRUE(target.attributeText.has_value());
	EXPECT_EQ("text", target.attributeText.value()); // NOLINT(bugprone-unchecked-optional-access) - The test checks has_value() above.
	ASSERT_TRUE(target.propertyText.has_value());
	EXPECT_EQ("property", target.propertyText.value()); // NOLINT(bugprone-unchecked-optional-access) - The test checks has_value() above.
	ASSERT_FALSE(!target.attributeNumber);
	EXPECT_EQ(5, *target.attributeNumber);
}

TEST(PugiXmlArchive, PropertyValueShouldResolvePlainNullableTypes)
{
	// Arrange
	TestClassWithNullableProperties source;
	source.text = "text";
	source.number = 5;

	// Act
	const auto output = BitSerializer::SaveObject<XmlArchive>(source);

	// Assert: plain nullable values are also resolved to their underlying types
	EXPECT_NE(std::string::npos, output.find("text=\"text\""));
	EXPECT_NE(std::string::npos, output.find("number=\"5\""));
}

TEST(PugiXmlArchive, SerializeNullableFieldsRoundTrip)
{
	TestOmitIfNullRoundTrip<XmlArchive>();
}

TEST(PugiXmlArchive, ValidateNullableFields)
{
	TestOmitIfNullWithNumberValidator<XmlArchive>();
	TestOmitIfNullWithStringValidator<XmlArchive>();
}

TEST(PugiXmlArchive, ShouldNotOmitNullableArrayElements)
{
	TestOptionalArrayElementsAreNotNullOmitted<XmlArchive>();
}

//-----------------------------------------------------------------------------
// Tests of serialization statuses and empty/null XML elements
//-----------------------------------------------------------------------------
TEST(PugiXmlArchive, ShouldReturnSerializationStatuses)
{
	using BitSerializer::SerializationResult;

	const std::string xml = R"(<root>
		<empty/>
		<emptyLong></emptyLong>
		<space> </space>
		<text>5</text>
		<str>hello</str>
		<textInvalid>abc</textInvalid>
		<nested><y/></nested>
		<nullField/>
	</root>)";

	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;
	BitSerializer::SerializationContext context(options);
	XmlArchive::input_archive_type archive(xml, context);
	auto rootScope = archive.OpenObjectScope(0);
	ASSERT_EQ(SerializationResult::Value, rootScope.GetResult());

	int intValue = 7;
	EXPECT_EQ(SerializationResult::Absent, rootScope.SerializeValue("missing", intValue));
	EXPECT_EQ(SerializationResult::Null, rootScope.SerializeValue("empty", intValue));
	EXPECT_EQ(7, intValue);
	EXPECT_EQ(SerializationResult::Null, rootScope.SerializeValue("emptyLong", intValue));
	EXPECT_EQ(SerializationResult::Null, rootScope.SerializeValue("space", intValue));
	EXPECT_EQ(SerializationResult::Value, rootScope.SerializeValue("text", intValue));
	EXPECT_EQ(5, intValue);
	EXPECT_EQ(SerializationResult::Mismatch, rootScope.SerializeValue("textInvalid", intValue));
	EXPECT_EQ(5, intValue);
	EXPECT_EQ(SerializationResult::Mismatch, rootScope.SerializeValue("nested", intValue));

	std::string stringValue = "old";
	EXPECT_EQ(SerializationResult::Null, Serialize(rootScope, "empty", stringValue));
	EXPECT_EQ("old", stringValue);
	EXPECT_EQ(SerializationResult::Value, Serialize(rootScope, "str", stringValue));
	EXPECT_EQ("hello", stringValue);

	std::nullptr_t nullValue = nullptr;
	EXPECT_EQ(SerializationResult::Value, rootScope.SerializeValue("nullField", nullValue));
	EXPECT_EQ(SerializationResult::Mismatch, rootScope.SerializeValue("nested", nullValue));
	EXPECT_EQ(SerializationResult::Absent, rootScope.SerializeValue("missing", nullValue));
}

TEST(PugiXmlArchive, ShouldReturnStatusFromNestedScopeOpen)
{
	using BitSerializer::SerializationResult;

	const std::string xml = R"(<root>
		<empty/>
		<nested><y/></nested>
		<textNode>text</textNode>
		<nestedArray><value>1</value></nestedArray>
	</root>)";

	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;
	BitSerializer::SerializationContext context(options);
	XmlArchive::input_archive_type archive(xml, context);
	auto rootScope = archive.OpenObjectScope(0);
	ASSERT_EQ(SerializationResult::Value, rootScope.GetResult());

	auto missingScope = rootScope.OpenObjectScope("missing", 0);
	EXPECT_FALSE(missingScope.IsOpened());
	EXPECT_EQ(SerializationResult::Absent, missingScope.GetResult());

	auto emptyScope = rootScope.OpenObjectScope("empty", 0);
	EXPECT_FALSE(emptyScope.IsOpened());
	EXPECT_EQ(SerializationResult::Null, emptyScope.GetResult());

	auto textScope = rootScope.OpenObjectScope("textNode", 0);
	EXPECT_FALSE(textScope.IsOpened());
	EXPECT_EQ(SerializationResult::Mismatch, textScope.GetResult());

	auto nestedScope = rootScope.OpenObjectScope("nested", 0);
	EXPECT_TRUE(nestedScope.IsOpened());
	EXPECT_EQ(SerializationResult::Value, nestedScope.GetResult());

	auto arrayScope = rootScope.OpenArrayScope("nestedArray", 0);
	EXPECT_TRUE(arrayScope.IsOpened());
	EXPECT_EQ(SerializationResult::Value, arrayScope.GetResult());
}

TEST(PugiXmlArchive, ShouldReturnRootContainerStatuses)
{
	using BitSerializer::SerializationResult;

	BitSerializer::SerializationContext context(BitSerializer::DefaultOptions);
	const std::string emptyRoot = "<root/>";

	// No-key root scopes open the empty root container
	{
		XmlArchive::input_archive_type archive(emptyRoot, context);
		auto objectScope = archive.OpenObjectScope(0);
		EXPECT_TRUE(objectScope.IsOpened());
		EXPECT_EQ(SerializationResult::Value, objectScope.GetResult());
	}
	{
		XmlArchive::input_archive_type archive(emptyRoot, context);
		auto arrayScope = archive.OpenArrayScope(0);
		EXPECT_TRUE(arrayScope.IsOpened());
		EXPECT_EQ(SerializationResult::Value, arrayScope.GetResult());
	}
	// Keyed root scopes open the named root container or report Absent
	{
		XmlArchive::input_archive_type archive(emptyRoot, context);
		auto objectScope = archive.OpenObjectScope("root", 0);
		EXPECT_TRUE(objectScope.IsOpened());
		EXPECT_EQ(SerializationResult::Value, objectScope.GetResult());
	}
	{
		XmlArchive::input_archive_type archive(emptyRoot, context);
		auto arrayScope = archive.OpenArrayScope("root", 0);
		EXPECT_TRUE(arrayScope.IsOpened());
		EXPECT_EQ(SerializationResult::Value, arrayScope.GetResult());
	}
	{
		XmlArchive::input_archive_type archive(emptyRoot, context);
		auto missingScope = archive.OpenObjectScope("missing", 0);
		EXPECT_FALSE(missingScope.IsOpened());
		EXPECT_EQ(SerializationResult::Absent, missingScope.GetResult());
	}
}

TEST(PugiXmlArchive, ShouldReturnAttributeStatuses)
{
	using BitSerializer::SerializationResult;

	const std::string xml = R"(<root attr="5" emptyAttr=""/>)";
	BitSerializer::SerializationContext context(BitSerializer::DefaultOptions);
	XmlArchive::input_archive_type archive(xml, context);
	auto rootScope = archive.OpenObjectScope(0);
	ASSERT_EQ(SerializationResult::Value, rootScope.GetResult());
	auto attributeScope = rootScope.OpenAttributeScope();

	int intValue = 7;
	EXPECT_EQ(SerializationResult::Absent, attributeScope.SerializeValue("missing", intValue));
	EXPECT_EQ(7, intValue);
	EXPECT_EQ(SerializationResult::Value, attributeScope.SerializeValue("attr", intValue));
	EXPECT_EQ(5, intValue);
	EXPECT_EQ(SerializationResult::Value, attributeScope.SerializeValue("emptyAttr", intValue));
	EXPECT_EQ(0, intValue);

	std::string stringValue = "old";
	EXPECT_EQ(SerializationResult::Absent, Serialize(attributeScope, "missing", stringValue));
	EXPECT_EQ(SerializationResult::Value, Serialize(attributeScope, "emptyAttr", stringValue));
	EXPECT_EQ("", stringValue);

	std::nullptr_t nullValue = nullptr;
	EXPECT_EQ(SerializationResult::Absent, attributeScope.SerializeValue("missing", nullValue));
}

TEST(PugiXmlArchive, ShouldReturnSaveStatuses)
{
	using BitSerializer::SerializationResult;

	std::string output;
	BitSerializer::SerializationOptions options;
	BitSerializer::SerializationContext context(options);
	XmlArchive::output_archive_type archive(output, context);
	{
		auto objectScope = archive.OpenObjectScope(0);
		ASSERT_EQ(SerializationResult::Value, objectScope.GetResult());
		int intValue = 5;
		EXPECT_EQ(SerializationResult::Value, objectScope.SerializeValue("i", intValue));
		std::string_view stringValue = "text";
		EXPECT_EQ(SerializationResult::Value, objectScope.SerializeValue("s", stringValue));
		auto attributeScope = objectScope.OpenAttributeScope();
		EXPECT_EQ(SerializationResult::Value, attributeScope.SerializeValue("a", intValue));
	}
	archive.Finalize();
	EXPECT_FALSE(output.empty());
}

namespace
{
	void* FailPugiXmlAllocation(size_t) noexcept
	{
		return nullptr;
	}

	void FreePugiXmlAllocation(void* ptr) noexcept
	{
		std::free(ptr);
	}

	class ScopedPugiXmlAllocationFailure
	{
	public:
		ScopedPugiXmlAllocationFailure() noexcept
			: mPrevAllocate(pugi::get_memory_allocation_function())
			, mPrevDeallocate(pugi::get_memory_deallocation_function())
		{
			pugi::set_memory_management_functions(FailPugiXmlAllocation, FreePugiXmlAllocation);
		}

		~ScopedPugiXmlAllocationFailure()
		{
			pugi::set_memory_management_functions(mPrevAllocate, mPrevDeallocate);
		}

	private:
		pugi::allocation_function mPrevAllocate;
		pugi::deallocation_function mPrevDeallocate;
	};
}

TEST(PugiXmlArchive, ShouldThrowWhenRootNodeCreationFails)
{
	std::string output;
	BitSerializer::SerializationOptions options;
	BitSerializer::SerializationContext context(options);
	XmlArchive::output_archive_type archive(output, context);
	{
		// pugixml accepts arbitrary names; force an allocation failure to exercise
		// the save-side DOM creation failure handling.
		ScopedPugiXmlAllocationFailure allocationFailure;

		const auto objectEx = GTestExpectException<BitSerializer::SerializationException>([&] {
			(void)archive.OpenObjectScope(0);
		});
		EXPECT_EQ(BitSerializer::SerializationErrorCode::InputOutputError, objectEx.GetErrorCode());

		const auto arrayEx = GTestExpectException<BitSerializer::SerializationException>([&] {
			(void)archive.OpenArrayScope(0);
		});
		EXPECT_EQ(BitSerializer::SerializationErrorCode::InputOutputError, arrayEx.GetErrorCode());
	}
}

//-----------------------------------------------------------------------------
// Smoke tests of STD types serialization (more detailed tests in "unit_tests/std_types_tests")
//-----------------------------------------------------------------------------
TEST(PugiXmlArchive, SerializeStdTypes)
{
	TestSerializeArray<XmlArchive, std::atomic_int>();
	TestSerializeType<XmlArchive, std::pair<std::string, int>>();
	TestSerializeType<XmlArchive, std::tuple<std::string, int, float, bool>>();
	TestSerializeType<XmlArchive, TestClassWithSubType<std::variant<int, std::string, TestPointClass, std::vector<int>>>>();
	TestSerializeType<XmlArchive, TestClassWithSubType<std::variant<std::monostate, int, TestPointClass>>>();
	TestSerializeType<XmlArchive, TestClassWithSubType<std::variant<std::monostate, int, TestPointClass>>>(TestClassWithSubType(std::variant<std::monostate, int, TestPointClass>(std::monostate{})));

	TestSerializeType<XmlArchive, TestClassWithSubType<std::unique_ptr<std::string>>>(TestClassWithSubType(std::make_unique<std::string>("test")));
	TestSerializeType<XmlArchive, TestClassWithSubType<std::shared_ptr<std::string>>>(TestClassWithSubType(std::make_shared<std::string>("test")));

	TestSerializeType<XmlArchive, TestClassWithSubType<std::filesystem::path>>(TestClassWithSubType(std::filesystem::temp_directory_path()));

	TestSerializeType<XmlArchive, TestClassWithSubType<std::chrono::system_clock::time_point>>();
	TestSerializeType<XmlArchive, TestClassWithSubType<std::chrono::seconds>>();
}

//-----------------------------------------------------------------------------
// Smoke tests of serialization for custom string-like types
// (declared via BITSERIALIZER_DECLARE_STRING_TYPE)
//-----------------------------------------------------------------------------
TEST(PugiXmlArchive, SerializeStringLikeTypes)
{
	TestSerializeArray<XmlArchive, TestStringLikeType>();
	TestSerializeArray<XmlArchive, TestStdStringLikeType>();
	TestSerializeArray<XmlArchive, TestWStringLikeType>();

	TestSerializeType<XmlArchive>(TestClassWithSubType<TestStringLikeType>(TestStringLikeType("Custom string")));
	TestSerializeType<XmlArchive>(TestClassWithSubType<TestWStringLikeType>(TestWStringLikeType(L"Custom wide string")));
}
