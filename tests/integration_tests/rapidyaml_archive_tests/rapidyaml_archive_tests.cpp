/*******************************************************************************
* Copyright (C) 2020-2026 by Artsiom Marozau, Pavel Kisliak                    *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include "testing_tools/common_test_methods.h"
#include "testing_tools/string_like_test_types.h"
#include "testing_tools/common_json_test_methods.h"
#include "testing_tools/common_yaml_test_methods.h"
#include "bitserializer/rapidyaml_archive.h"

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

using YamlArchive = BitSerializer::Yaml::RapidYaml::YamlArchive;

//-----------------------------------------------------------------------------
// Tests of serialization for c-arrays (at root scope of archive)
//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, SerializeArrayOfBooleans)
{
	TestSerializeArray<YamlArchive, bool>();
}

TEST(RapidYamlArchive, SerializeArrayOfChars)
{
	TestSerializeArray<YamlArchive, char>();
	TestSerializeArray<YamlArchive, unsigned char>();
}

TEST(RapidYamlArchive, SerializeArrayOfIntegers)
{
	TestSerializeArray<YamlArchive, uint16_t>();
	TestSerializeArray<YamlArchive, int64_t>();

	// Test serialize platform dependent types
	TestSerializeArray<YamlArchive, long>();
	TestSerializeArray<YamlArchive, size_t>();
}

TEST(RapidYamlArchive, SerializeArrayOfFloats)
{
	TestSerializeArray<YamlArchive, float>();
	TestSerializeArray<YamlArchive, double>();
}

TEST(RapidYamlArchive, SerializeArrayWithSpecialNumbersToStream)
{
	if constexpr (std::numeric_limits<double>::has_infinity)
	{
		TestClassWithSubTypes<float> testArray1[3] = { 1.0f, std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity() };
		TestSerializeArrayToStream<YamlArchive>(testArray1);

		TestClassWithSubTypes<double> testArray2[3] = { 1.0, std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity() };
		TestSerializeArrayToStream<YamlArchive>(testArray2);
	}

	if constexpr (std::numeric_limits<double>::has_quiet_NaN)
	{
		TestClassWithSubTypes<float> testArray1[3] = { 1.0f, std::numeric_limits<float>::quiet_NaN(), 2.0f };
		TestSerializeArrayToStream<YamlArchive>(testArray1);

		TestClassWithSubTypes<double> testArray2[3] = { 1.0, std::numeric_limits<double>::quiet_NaN(), 2.0 };
		TestSerializeArrayToStream<YamlArchive>(testArray2);
	}
}

TEST(RapidYamlArchive, SerializeArrayOfNullptrs)
{
	TestSerializeArray<YamlArchive, std::nullptr_t>();
}

TEST(RapidYamlArchive, SerializeArrayOfStrings)
{
	TestSerializeArray<YamlArchive, std::string>();
}

TEST(RapidYamlArchive, SerializeArrayOfUnicodeStrings)
{
	TestSerializeArray<YamlArchive, std::wstring>();
	TestSerializeArray<YamlArchive, std::u16string>();
	TestSerializeArray<YamlArchive, std::u32string>();
}

TEST(RapidYamlArchive, SerializeArrayOfClasses)
{
	TestSerializeArray<YamlArchive, TestPointClass>();
}

TEST(RapidYamlArchive, SerializeTwoDimensionalArray)
{
	TestSerializeTwoDimensionalArray<YamlArchive, int32_t>();
}

//-----------------------------------------------------------------------------
// Tests of serialization for classes
//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, SerializeClassWithMemberBoolean)
{
	TestSerializeType<YamlArchive>(TestClassWithSubTypes<bool>(false));
	TestSerializeType<YamlArchive>(TestClassWithSubTypes<bool>(true));
}

TEST(RapidYamlArchive, SerializeClassWithMemberInteger)
{
	TestSerializeType<YamlArchive>(BuildFixture<TestClassWithSubTypes<int8_t, uint8_t, int64_t, uint64_t, size_t>>());
	TestSerializeType<YamlArchive>(TestClassWithSubTypes(std::numeric_limits<int64_t>::min(), std::numeric_limits<uint64_t>::max()));
}

TEST(RapidYamlArchive, SerializeClassWithMemberFloat)
{
	TestSerializeType<YamlArchive>(TestClassWithSubTypes(std::numeric_limits<float>::min(), 0.0f, std::numeric_limits<float>::max()));
}

TEST(RapidYamlArchive, SerializeClassWithMemberDouble)
{
	TestSerializeType<YamlArchive>(TestClassWithSubTypes(std::numeric_limits<double>::min(), 0.0, std::numeric_limits<double>::max()));
}

TEST(RapidYamlArchive, SerializeClassWithSpecialNumbers)
{
	if constexpr (std::numeric_limits<double>::has_infinity)
	{
		TestSerializeType<YamlArchive>(TestClassWithSubType(std::numeric_limits<float>::infinity()));
		TestSerializeType<YamlArchive>(TestClassWithSubType(-std::numeric_limits<double>::infinity()));
	}

	if constexpr (std::numeric_limits<double>::has_quiet_NaN)
	{
		TestSerializeType<YamlArchive>(TestClassWithSubType(-std::numeric_limits<float>::quiet_NaN()));
		TestSerializeType<YamlArchive>(TestClassWithSubType(-std::numeric_limits<double>::quiet_NaN()));
	}
}

TEST(RapidYamlArchive, SerializeClassWithMemberNullptr)
{
	TestSerializeType<YamlArchive>(BuildFixture<TestClassWithSubTypes<std::nullptr_t>>());
}

TEST(RapidYamlArchive, SerializeClassWithMemberString)
{
	TestSerializeType<YamlArchive>(BuildFixture<TestClassWithSubTypes<std::string, std::wstring, std::u16string, std::u32string>>());
}

TEST(RapidYamlArchive, SerializeClassWithExternalSerializeFunction)
{
	TestSerializeType<YamlArchive, TestClassWithExternalSerialization>();
}

TEST(RapidYamlArchive, SerializeClassHierarchy)
{
	TestSerializeArray<YamlArchive, TestClassWithInheritance<TestPointClass>>();
	TestSerializeArray<YamlArchive, TestClassWithInheritance<TestClassWithExternalSerialization>>();
}

TEST(RapidYamlArchive, SerializeClassWithSubClass)
{
	using TestClassType = TestClassWithSubTypes<TestClassWithSubTypes<int64_t>>;
	TestSerializeType<YamlArchive>(BuildFixture<TestClassType>());
}

TEST(RapidYamlArchive, SerializeClassWithSubArray)
{
	TestSerializeType<YamlArchive>(BuildFixture<TestClassWithSubArray<int64_t>>());
}

TEST(RapidYamlArchive, SerializeClassWithSubArrayOfClasses)
{
	TestSerializeType<YamlArchive>(BuildFixture<TestClassWithSubArray<TestPointClass>>());
}

TEST(RapidYamlArchive, SerializeClassWithSubTwoDimArray)
{
	TestSerializeType<YamlArchive>(BuildFixture<TestClassWithSubTwoDimArray<int32_t>>());
}

TEST(RapidYamlArchive, ShouldAllowToLoadBooleanFromInteger)
{
	TestClassWithSubType<bool> actual(false);
	BitSerializer::LoadObject<YamlArchive>(actual, "TestValue: 1");
	EXPECT_EQ(true, actual.GetValue());
}

TEST(RapidYamlArchive, ShouldAllowToLoadFloatFromInteger)
{
	TestClassWithSubType<float> actual(0);
	BitSerializer::LoadObject<YamlArchive>(actual, "TestValue: 100");
	EXPECT_EQ(100, actual.GetValue());
}

TEST(RapidYamlArchive, ShouldVisitKeysInObjectScopeWhenReadValues)
{
	TestVisitKeysInObjectScope<YamlArchive>();
}

TEST(RapidYamlArchive, ShouldVisitKeysInObjectScopeWhenSkipValues)
{
	TestVisitKeysInObjectScope<YamlArchive>(true);
}

TEST(RapidYamlArchive, SerializeClassInReverseOrder)
{
	auto fixture = BuildFixture<TestClassWithReverseLoad<int, bool, float, std::string>>();
	TestSerializeType<YamlArchive>(fixture);
}

TEST(RapidYamlArchive, SerializeClassInReverseOrderWithSubArray)
{
	auto fixture = BuildFixture<TestClassWithReverseLoad<int, bool, std::array<uint64_t, 5>, std::string>>();
	TestSerializeType<YamlArchive>(fixture);
}

TEST(RapidYamlArchive, SerializeClassInReverseOrderWithSubObject)
{
	auto fixture = BuildFixture<TestClassWithReverseLoad<int, bool, TestPointClass, std::string>>();
	TestSerializeType<YamlArchive>(fixture);
}

TEST(RapidYamlArchive, SerializeClassWithSkippingFields)
{
	TestClassWithVersioning arrayOfObjects[3];
	BuildFixture(arrayOfObjects);
	TestSerializeType<YamlArchive>(arrayOfObjects);
}

//-----------------------------------------------------------------------------
// Test paths in archive
//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, ShouldReturnPathInObjectScopeWhenLoading)
{
	TestGetPathInJsonObjectScopeWhenLoading<YamlArchive>();
	TestGetPathEscapesKeysInObjectScope<YamlArchive>();
}

TEST(RapidYamlArchive, ShouldReturnPathInObjectScopeWhenSaving)
{
	TestGetPathInJsonObjectScopeWhenSaving<YamlArchive>();
}

TEST(RapidYamlArchive, ShouldUseZeroBasedIndicesInValidationPathInsideArray)
{
	TestValidationPathInNestedArray<YamlArchive>();
}

TEST(RapidYamlArchive, ShouldReturnPathInArrayScopeWhenLoading)
{
	TestGetPathInJsonArrayScopeWhenLoading<YamlArchive>();
}

TEST(RapidYamlArchive, ShouldReturnPathInArrayScopeWhenSaving)
{
	TestGetPathInJsonArrayScopeWhenSaving<YamlArchive>();
}

TEST(RapidYamlArchive, ShouldReturnPathInRootArrayScopeWhenLoading)
{
	TestGetPathInRootArrayScopeWhenLoading<YamlArchive>();
}

//-----------------------------------------------------------------------------
// Native `std::string_view` keys (passed through without conversion to key_type)
//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, SerializeWithStringViewKey)
{
	[[maybe_unused]] constexpr std::string_view key = "TestValue";
	static_assert(std::is_same_v<decltype(BitSerializer::Detail::ToArchiveKey<YamlArchive>(key)), const std::string_view&>);

	TestSerializeType<YamlArchive, TestClassWithStringViewKey<int>>();
	TestSerializeType<YamlArchive, TestClassWithStringViewKey<std::string>>();
}

//-----------------------------------------------------------------------------
// Tests streams / files
//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, SerializeClassToStream) {
	TestSerializeClassToStream<YamlArchive>(BuildFixture<TestPointClass>());
}

TEST(RapidYamlArchive, SaveObjectWithExplicitOutputStreamType) {
	TestSaveObjectWithExplicitOutputStream<YamlArchive>(BuildFixture<TestPointClass>());
}

TEST(RapidYamlArchive, SerializeArrayOfClassesToStream)
{
	TestClassWithSubTypes<short, int, long, size_t, double, std::string> testArray[3];
	BuildFixture(testArray);
	TestSerializeArrayToStream<YamlArchive>(testArray);
}

TEST(RapidYamlArchive, SerializeUnicodeToEncodedStream) {
	TestClassWithSubType<std::wstring> TestValue(L"Привет мир!");
	TestSerializeClassToStream<YamlArchive>(TestValue);
}

TEST(RapidYamlArchive, LoadFromUtf8Stream) {
	TestLoadYamlFromEncodedStream<YamlArchive, BitSerializer::Convert::Utf::Utf8>(false);
}
TEST(RapidYamlArchive, LoadFromUtf8StreamWithBom) {
	TestLoadYamlFromEncodedStream<YamlArchive, BitSerializer::Convert::Utf::Utf8>(true);
}

TEST(RapidYamlArchive, SaveToUtf8Stream) {
	TestSaveYamlToEncodedStream<YamlArchive, BitSerializer::Convert::Utf::Utf8>(false);
}
TEST(RapidYamlArchive, SaveToUtf8StreamWithBom) {
	TestSaveYamlToEncodedStream<YamlArchive, BitSerializer::Convert::Utf::Utf8>(true);
}

TEST(RapidYamlArchive, ThrowWhenLoadingFromNonUtf8Stream)
{
	std::stringstream inputStream;
	inputStream.write(BitSerializer::Convert::Utf::Utf16Le::bom, sizeof(BitSerializer::Convert::Utf::Utf16Le::bom));

	TestClassWithSubType<std::string> actual;
	const auto exception = GTestExpectException<BitSerializer::SerializationException>([&] {
		BitSerializer::LoadObject<YamlArchive>(actual, inputStream);
	});
	EXPECT_EQ(BitSerializer::SerializationErrorCode::UnsupportedEncoding, exception.GetErrorCode());
}

TEST(RapidYamlArchive, ThrowWhenSavingToNonUtf8Stream)
{
	std::stringstream outputStream;
	BitSerializer::SerializationOptions options;
	options.streamOptions.encoding = BitSerializer::Convert::Utf::Utf16Le::utfType;

	TestClassWithSubType<std::string> testObj("Hello world!");
	const auto exception = GTestExpectException<BitSerializer::SerializationException>([&] {
		BitSerializer::SaveObject<YamlArchive>(testObj, outputStream, options);
	});
	EXPECT_EQ(BitSerializer::SerializationErrorCode::UnsupportedEncoding, exception.GetErrorCode());
}

TEST(RapidYamlArchive, SerializeToFile) {
	TestSerializeArrayToFile<YamlArchive>();
	TestSerializeArrayToFile<YamlArchive>(true);
}

TEST(RapidYamlArchive, SerializeToFileThrowExceptionWhenAlreadyExists) {
	TestThrowExceptionWhenFileAlreadyExists<YamlArchive>();
}

//-----------------------------------------------------------------------------
// Tests of errors handling
//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, ThrowExceptionWhenBadSyntaxInSource)
{
	int testInt[2];
	EXPECT_THROW(BitSerializer::LoadObject<YamlArchive>(testInt, "- 10\n20"), BitSerializer::SerializationException);
}

TEST(RapidYamlArchive, ThrowParsingExceptionWithCorrectPosition)
{
	TestPointClass testList[2];
	try
	{
		constexpr char testYaml[] = "- 10\n- 20\n30";
		BitSerializer::LoadObject<YamlArchive>(testList, testYaml);
		EXPECT_FALSE(true);
	}
	catch (const BitSerializer::ParsingException& ex)
	{
		EXPECT_EQ(3U, ex.line);
	}
	catch (const std::exception&)
	{
		EXPECT_FALSE(true);
	}
}

//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, ThrowValidationExceptionWhenMissedRequiredValue) {
	TestValidationForNamedValues<YamlArchive, TestClassForCheckValidation<bool>>();
	TestValidationForNamedValues<YamlArchive, TestClassForCheckValidation<int>>();
	TestValidationForNamedValues<YamlArchive, TestClassForCheckValidation<double>>();
	TestValidationForNamedValues<YamlArchive, TestClassForCheckValidation<std::string>>();
	TestValidationForNamedValues<YamlArchive, TestClassForCheckValidation<TestPointClass>>();
	TestValidationForNamedValues<YamlArchive, TestClassForCheckValidation<int[3]>>();
}

TEST(RapidYamlArchive, ValidateMissingField)
{
	TestValidationStatusesOnMissingField<YamlArchive>();
}

TEST(RapidYamlArchive, ValidateNullValue)
{
	TestValidationStatusesOnNull<YamlArchive>();
}

TEST(RapidYamlArchive, FallbackOnSkippedValue)
{
	TestFallbackOnSkippedValue<YamlArchive>();
}

//-----------------------------------------------------------------------------
// Test MismatchedTypesPolicy::ThrowError
//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, ThrowMismatchedTypesExceptionWhenLoadIntToBoolean) {
	TestMismatchedFieldPolicy<YamlArchive, int, bool>(BitSerializer::MismatchedTypesPolicy::ThrowError);
	TestMismatchedFieldPolicy<YamlArchive, uint32_t, bool>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}
TEST(RapidYamlArchive, ThrowMismatchedTypesExceptionWhenLoadStringToBoolean) {
	TestMismatchedFieldPolicy<YamlArchive, std::string, bool>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}
TEST(RapidYamlArchive, ThrowMismatchedTypesExceptionWhenLoadStringToInteger) {
	TestMismatchedFieldPolicy<YamlArchive, std::string, int32_t>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}
TEST(RapidYamlArchive, ThrowMismatchedTypesExceptionWhenLoadStringToFloat) {
	TestMismatchedFieldPolicy<YamlArchive, std::string, float>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}
TEST(RapidYamlArchive, ThrowMismatchedTypesExceptionWhenLoadSignedToUnsigned) {
	TestMismatchedFieldPolicy<YamlArchive, int32_t, bool>(BitSerializer::MismatchedTypesPolicy::ThrowError);
	TestMismatchedFieldPolicy<YamlArchive, int32_t, uint32_t>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

TEST(RapidYamlArchive, ThrowSerializationExceptionWhenLoadFloatToInteger) {
	TestMismatchedFieldPolicy<YamlArchive, float, uint32_t>(BitSerializer::MismatchedTypesPolicy::ThrowError);
	TestMismatchedFieldPolicy<YamlArchive, double, uint32_t>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

TEST(RapidYamlArchive, ThrowMismatchedTypesExceptionWhenLoadIntegerToArray) {
	TestMismatchedFieldPolicy<YamlArchive, int32_t, int32_t[3]>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}
TEST(RapidYamlArchive, ThrowMismatchedTypesExceptionWhenLoadIntegerToObject) {
	TestMismatchedFieldPolicy<YamlArchive, int32_t, TestPointClass>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

TEST(RapidYamlArchive, ThrowMismatchedTypesExceptionWhenLoadValueToNull) {
	TestNullTargetPolicy<YamlArchive>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

TEST(RapidYamlArchive, ThrowMismatchedTypesExceptionWhenLoadArrayOfArrays) {
	TestRootMismatchPolicy<YamlArchive, int[2], int[2][3]>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

TEST(RapidYamlArchive, ThrowMismatchedTypesExceptionWhenLoadRootMismatch) {
	TestRootMismatchPolicy<YamlArchive, std::vector<int>, TestPointClass>(BitSerializer::MismatchedTypesPolicy::ThrowError);
	TestRootMismatchPolicy<YamlArchive, TestClassWithSubType<int>, std::vector<int>>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

//-----------------------------------------------------------------------------
// Test MismatchedTypesPolicy::Skip
//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, ThrowValidationExceptionWhenLoadIntToBoolean) {
	TestMismatchedFieldPolicy<YamlArchive, int, bool>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestMismatchedFieldPolicy<YamlArchive, uint32_t, bool>(BitSerializer::MismatchedTypesPolicy::Skip);
}
TEST(RapidYamlArchive, ThrowValidationExceptionWhenLoadStringToBoolean) {
	TestMismatchedFieldPolicy<YamlArchive, std::string, bool>(BitSerializer::MismatchedTypesPolicy::Skip);
}
TEST(RapidYamlArchive, ThrowValidationExceptionWhenLoadStringToInteger) {
	TestMismatchedFieldPolicy<YamlArchive, std::string, int32_t>(BitSerializer::MismatchedTypesPolicy::Skip);
}
TEST(RapidYamlArchive, ThrowValidationExceptionWhenLoadStringToFloat) {
	TestMismatchedFieldPolicy<YamlArchive, std::string, float>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestMismatchedFieldPolicy<YamlArchive, std::string, double>(BitSerializer::MismatchedTypesPolicy::Skip);
}

TEST(RapidYamlArchive, ThrowValidationExceptionWhenLoadFloatToInteger) {
	TestMismatchedFieldPolicy<YamlArchive, float, uint32_t>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestMismatchedFieldPolicy<YamlArchive, double, uint32_t>(BitSerializer::MismatchedTypesPolicy::Skip);
}
TEST(RapidYamlArchive, ThrowValidationExceptionWhenLoadNullToAnyType) {
	// It doesn't matter what kind of MismatchedTypesPolicy is used, should throw only validation exception
	TestMismatchedFieldPolicy<YamlArchive, std::nullptr_t, bool>(BitSerializer::MismatchedTypesPolicy::ThrowError);
	TestMismatchedFieldPolicy<YamlArchive, std::nullptr_t, uint32_t>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestMismatchedFieldPolicy<YamlArchive, std::nullptr_t, double>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

TEST(RapidYamlArchive, SkipValueWhenLoadValueToNull)
{
	TestNullTargetPolicy<YamlArchive>(BitSerializer::MismatchedTypesPolicy::Skip);
}

TEST(RapidYamlArchive, IgnoreMissingKeyWhenLoadNull)
{
	TestMissingNullTargetKey<YamlArchive>();
}

TEST(RapidYamlArchive, ThrowValidationExceptionWhenLoadIntegerToArray) {
	TestMismatchedFieldPolicy<YamlArchive, int32_t, int32_t[3]>(BitSerializer::MismatchedTypesPolicy::Skip);
}
TEST(RapidYamlArchive, ThrowValidationExceptionWhenLoadIntegerToObject) {
	TestMismatchedFieldPolicy<YamlArchive, int32_t, TestPointClass>(BitSerializer::MismatchedTypesPolicy::Skip);
}

TEST(RapidYamlArchive, SkipValueWhenLoadArrayOfArrays)
{
	TestRootMismatchPolicy<YamlArchive, int[2], int[2][3]>(BitSerializer::MismatchedTypesPolicy::Skip, [](const auto& target) {
		const int expected[2][3]{};
		GTestExpectEq(expected, target);
	});
}

TEST(RapidYamlArchive, SkipValueWhenLoadRootMismatch)
{
	TestRootMismatchPolicy<YamlArchive, std::vector<int>, TestPointClass>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestRootMismatchPolicy<YamlArchive, TestClassWithSubType<int>, std::vector<int>>(BitSerializer::MismatchedTypesPolicy::Skip);
}

//-----------------------------------------------------------------------------
// Tests of skipped array values
//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, ShouldConsumeArraySlotForSkippedValue)
{
	TestSkippedArrayValues<YamlArchive>();
}

TEST(RapidYamlArchive, ShouldConsumeArraySlotForMismatchedValue)
{
	const std::vector<std::string> source{ "not a number", "5" };
	std::string input;
	BitSerializer::SaveObject<YamlArchive>(source, input);
	TestMismatchedArrayValue<YamlArchive>(input);
}

TEST(RapidYamlArchive, ShouldSkipMismatchedObjectInArrayWhenPolicyIsSkip)
{
	TestMismatchedObjectArrayValue<YamlArchive>();
}

TEST(RapidYamlArchive, ShouldSkipMapElementInIntArrayWhenPolicyIsSkip)
{
	TestMismatchedArrayValue<YamlArchive>("- {key: value}\n- 5");
}

TEST(RapidYamlArchive, ShouldSkipMapElementInStringArrayWhenPolicyIsSkip)
{
	std::string expected[2]{ "first", "second" };
	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;

	BitSerializer::LoadObject<YamlArchive>(expected, "- {key: value}\n- second", options);

	EXPECT_EQ("first", expected[0]);
	EXPECT_EQ("second", expected[1]);
}


//-----------------------------------------------------------------------------
// Test OverflowNumberPolicy::ThrowError
//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, ThrowSerializationExceptionWhenOverflowInt8) {
	TestOverflowNumberPolicy<YamlArchive, int16_t, int8_t>(BitSerializer::OverflowNumberPolicy::ThrowError);
	TestOverflowNumberPolicy<YamlArchive, uint16_t, uint8_t>(BitSerializer::OverflowNumberPolicy::ThrowError);
}
TEST(RapidYamlArchive, ThrowSerializationExceptionWhenOverflowInt16) {
	TestOverflowNumberPolicy<YamlArchive, int32_t, int16_t>(BitSerializer::OverflowNumberPolicy::ThrowError);
	TestOverflowNumberPolicy<YamlArchive, uint32_t, uint16_t>(BitSerializer::OverflowNumberPolicy::ThrowError);
}
TEST(RapidYamlArchive, ThrowSerializationExceptionWhenOverflowInt32) {
	TestOverflowNumberPolicy<YamlArchive, int64_t, int32_t>(BitSerializer::OverflowNumberPolicy::ThrowError);
	TestOverflowNumberPolicy<YamlArchive, uint64_t, uint32_t>(BitSerializer::OverflowNumberPolicy::ThrowError);
}
TEST(RapidYamlArchive, ThrowSerializationExceptionWhenOverflowFloat) {
	TestOverflowNumberPolicy<YamlArchive, double, float>(BitSerializer::OverflowNumberPolicy::ThrowError);
}

//-----------------------------------------------------------------------------
// Test OverflowNumberPolicy::Skip
//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, ThrowValidationExceptionWhenNumberOverflowInt8) {
	TestOverflowNumberPolicy<YamlArchive, int16_t, int8_t>(BitSerializer::OverflowNumberPolicy::Skip);
	TestOverflowNumberPolicy<YamlArchive, uint16_t, uint8_t>(BitSerializer::OverflowNumberPolicy::Skip);
}
TEST(RapidYamlArchive, ThrowValidationExceptionWhenNumberOverflowInt16) {
	TestOverflowNumberPolicy<YamlArchive, int32_t, int16_t>(BitSerializer::OverflowNumberPolicy::Skip);
	TestOverflowNumberPolicy<YamlArchive, uint32_t, uint16_t>(BitSerializer::OverflowNumberPolicy::Skip);
}
TEST(RapidYamlArchive, ThrowValidationExceptionWhenNumberOverflowInt32) {
	TestOverflowNumberPolicy<YamlArchive, int64_t, int32_t>(BitSerializer::OverflowNumberPolicy::Skip);
	TestOverflowNumberPolicy<YamlArchive, uint64_t, uint32_t>(BitSerializer::OverflowNumberPolicy::Skip);
}
TEST(RapidYamlArchive, ThrowValidationExceptionWhenNumberOverflowFloat) {
	TestOverflowNumberPolicy<YamlArchive, double, float>(BitSerializer::OverflowNumberPolicy::Skip);
}

//-----------------------------------------------------------------------------
// Test UtfEncodingErrorPolicy
//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, ThrowSerializationExceptionWhenEncodingError) {
	TestEncodingPolicy<YamlArchive>(BitSerializer::Convert::Utf::UtfEncodingErrorPolicy::ThrowError);
}

TEST(RapidYamlArchive, ShouldSkipInvalidUtfWhenPolicyIsSkip) {
	TestEncodingPolicy<YamlArchive>(BitSerializer::Convert::Utf::UtfEncodingErrorPolicy::Skip);
}

//-----------------------------------------------------------------------------
// Tests of `std::optional` (additional coverage of MismatchedTypesPolicy handling)
//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, SerializeStdOptionalAsObjectMember)
{
	// Simple types as members of object
	TestSerializeType<YamlArchive, TestClassWithSubType<std::optional<bool>>>();
	TestSerializeType<YamlArchive, TestClassWithSubType<std::optional<bool>>>(TestClassWithSubType(std::optional<bool>(std::nullopt)));

	TestSerializeType<YamlArchive, TestClassWithSubType<std::optional<int>>>();
	TestSerializeType<YamlArchive, TestClassWithSubType<std::optional<int>>>(TestClassWithSubType(std::optional<int>(std::nullopt)));

	TestSerializeType<YamlArchive, TestClassWithSubType<std::optional<float>>>();
	TestSerializeType<YamlArchive, TestClassWithSubType<std::optional<float>>>(TestClassWithSubType(std::optional<float>(std::nullopt)));

	TestSerializeType<YamlArchive, TestClassWithSubType<std::optional<std::string>>>();
	TestSerializeType<YamlArchive, TestClassWithSubType<std::optional<std::string>>>(TestClassWithSubType(std::optional<std::string>(std::nullopt)));

	// Object as member of object
	TestSerializeType<YamlArchive, TestClassWithSubType<std::optional<TestPointClass>>>();
	TestSerializeType<YamlArchive, TestClassWithSubType<std::optional<TestPointClass>>>(TestClassWithSubType(std::optional<TestPointClass>(std::nullopt)));

	// Array as member of object
	TestSerializeType<YamlArchive, TestClassWithSubType<std::optional<std::vector<int>>>>();
	TestSerializeType<YamlArchive, TestClassWithSubType<std::optional<std::vector<int>>>>(TestClassWithSubType(std::optional<std::vector<int>>(std::nullopt)));
}

//-----------------------------------------------------------------------------
// Tests of nullable fields with `OmitIfNull`
//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, SerializeOmitIfNullShouldSkipEmptyFields)
{
	// Empty values are omitted
	TestClassWithNullableValues source[1];
	const auto emptyOutput = BitSerializer::SaveObject<YamlArchive>(source);
	EXPECT_EQ(std::string::npos, emptyOutput.find("optionalInt"));
	EXPECT_EQ(std::string::npos, emptyOutput.find("sharedInt"));
	EXPECT_EQ(std::string::npos, emptyOutput.find("uniqueInt"));

	// Non-empty values are written
	source[0].optionalInt = 7;
	source[0].sharedInt = std::make_shared<int>(8);
	source[0].uniqueInt = std::make_unique<int>(9);
	const auto output = BitSerializer::SaveObject<YamlArchive>(source);
	EXPECT_NE(std::string::npos, output.find("optionalInt"));
	EXPECT_NE(std::string::npos, output.find("sharedInt"));
	EXPECT_NE(std::string::npos, output.find("uniqueInt"));
}

TEST(RapidYamlArchive, SerializeNullableFieldsRoundTrip)
{
	TestOmitIfNullRoundTrip<YamlArchive>();
}

TEST(RapidYamlArchive, ValidateNullableFields)
{
	TestOmitIfNullWithNumberValidator<YamlArchive>();
	TestOmitIfNullWithStringValidator<YamlArchive>();
}

TEST(RapidYamlArchive, ShouldNotOmitNullableArrayElements)
{
	TestOptionalArrayElementsAreNotNullOmitted<YamlArchive>();
}

//-----------------------------------------------------------------------------
// Tests of serialization statuses
//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, ShouldReturnSerializationStatuses)
{
	using BitSerializer::SerializationResult;

	const std::string yaml =
		"a: null\n"
		"b: next\n"
		"c: 5\n"
		"nested:\n"
		"  x: 1\n"
		"arr:\n"
		"  - 1\n"
		"  - 2\n"
		"emptyObj: {}\n";

	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;
	BitSerializer::SerializationContext context(options);
	YamlArchive::input_archive_type archive(yaml, context);
	auto rootScope = archive.OpenObjectScope(0);
	ASSERT_EQ(SerializationResult::Value, rootScope.GetResult());

	int intValue = 7;
	EXPECT_EQ(SerializationResult::Absent, rootScope.SerializeValue("missing", intValue));
	EXPECT_EQ(7, intValue);
	EXPECT_EQ(SerializationResult::Null, rootScope.SerializeValue("a", intValue));
	EXPECT_EQ(7, intValue);
	EXPECT_EQ(SerializationResult::Value, rootScope.SerializeValue("c", intValue));
	EXPECT_EQ(5, intValue);
	EXPECT_EQ(SerializationResult::Mismatch, rootScope.SerializeValue("arr", intValue));
	EXPECT_EQ(5, intValue);

	std::string stringValue = "old";
	EXPECT_EQ(SerializationResult::Null, Serialize(rootScope, "a", stringValue));
	EXPECT_EQ("old", stringValue);
	EXPECT_EQ(SerializationResult::Value, Serialize(rootScope, "b", stringValue));
	EXPECT_EQ("next", stringValue);
	EXPECT_EQ(SerializationResult::Mismatch, Serialize(rootScope, "arr", stringValue));

	std::nullptr_t nullValue = nullptr;
	EXPECT_EQ(SerializationResult::Value, rootScope.SerializeValue("a", nullValue));
	EXPECT_EQ(SerializationResult::Absent, rootScope.SerializeValue("missing", nullValue));

	auto missingScope = rootScope.OpenObjectScope("missing", 0);
	EXPECT_FALSE(missingScope.IsOpened());
	EXPECT_EQ(SerializationResult::Absent, missingScope.GetResult());

	auto nullScope = rootScope.OpenObjectScope("a", 0);
	EXPECT_FALSE(nullScope.IsOpened());
	EXPECT_EQ(SerializationResult::Null, nullScope.GetResult());

	auto mismatchScope = rootScope.OpenObjectScope("c", 0);
	EXPECT_FALSE(mismatchScope.IsOpened());
	EXPECT_EQ(SerializationResult::Mismatch, mismatchScope.GetResult());

	auto nestedScope = rootScope.OpenObjectScope("nested", 0);
	EXPECT_TRUE(nestedScope.IsOpened());
	EXPECT_EQ(SerializationResult::Value, nestedScope.GetResult());

	auto arrayScope = rootScope.OpenArrayScope("arr", 0);
	EXPECT_TRUE(arrayScope.IsOpened());
	EXPECT_EQ(SerializationResult::Value, arrayScope.GetResult());

	auto emptyObjectScope = rootScope.OpenObjectScope("emptyObj", 0);
	EXPECT_TRUE(emptyObjectScope.IsOpened());
	EXPECT_EQ(SerializationResult::Value, emptyObjectScope.GetResult());
}

TEST(RapidYamlArchive, ShouldReturnArrayScopeStatuses)
{
	using BitSerializer::SerializationResult;

	const std::string yaml = "- null\n- 5\n";
	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;
	BitSerializer::SerializationContext context(options);
	YamlArchive::input_archive_type archive(yaml, context);
	auto arrayScope = archive.OpenArrayScope(0);
	ASSERT_EQ(SerializationResult::Value, arrayScope.GetResult());

	int first = 7;
	EXPECT_EQ(SerializationResult::Null, arrayScope.SerializeValue(first));
	EXPECT_EQ(7, first);
	int second = 8;
	EXPECT_EQ(SerializationResult::Value, arrayScope.SerializeValue(second));
	EXPECT_EQ(5, second);

	// Out-of-range positions are reported as Absent
	int third = 9;
	EXPECT_EQ(SerializationResult::Absent, arrayScope.SerializeValue(third));
	auto objectScope = arrayScope.OpenObjectScope(0);
	EXPECT_FALSE(objectScope.IsOpened());
	EXPECT_EQ(SerializationResult::Absent, objectScope.GetResult());
	auto nestedArrayScope = arrayScope.OpenArrayScope(0);
	EXPECT_FALSE(nestedArrayScope.IsOpened());
	EXPECT_EQ(SerializationResult::Absent, nestedArrayScope.GetResult());

	// Null elements for strings and nested container scopes
	{
		const std::string nullElementsYaml = "- null\n- \"text\"\n- null\n- null\n";
		YamlArchive::input_archive_type nullElementsArchive(nullElementsYaml, context);
		auto arrayStatusScope = nullElementsArchive.OpenArrayScope(0);
		ASSERT_EQ(SerializationResult::Value, arrayStatusScope.GetResult());

		std::string_view text = "old";
		EXPECT_EQ(SerializationResult::Null, arrayStatusScope.SerializeValue(text));
		EXPECT_EQ("old", text);
		EXPECT_EQ(SerializationResult::Value, arrayStatusScope.SerializeValue(text));
		EXPECT_EQ("text", text);

		auto nullObjectScope = arrayStatusScope.OpenObjectScope(0);
		EXPECT_FALSE(nullObjectScope.IsOpened());
		EXPECT_EQ(SerializationResult::Null, nullObjectScope.GetResult());
		auto nullArrayScope = arrayStatusScope.OpenArrayScope(0);
		EXPECT_FALSE(nullArrayScope.IsOpened());
		EXPECT_EQ(SerializationResult::Null, nullArrayScope.GetResult());
	}
}

TEST(RapidYamlArchive, ShouldReturnRootStatuses)
{
	using BitSerializer::SerializationResult;

	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;
	BitSerializer::SerializationContext context(options);

	{
		const std::string yaml = "null\n";
		YamlArchive::input_archive_type archive(yaml, context);
		auto objectScope = archive.OpenObjectScope(0);
		EXPECT_FALSE(objectScope.IsOpened());
		EXPECT_EQ(SerializationResult::Null, objectScope.GetResult());
	}
	{
		const std::string yaml = "~\n";
		YamlArchive::input_archive_type archive(yaml, context);
		auto arrayScope = archive.OpenArrayScope(0);
		EXPECT_FALSE(arrayScope.IsOpened());
		EXPECT_EQ(SerializationResult::Null, arrayScope.GetResult());
	}
	{
		const std::string yaml = "5\n";
		YamlArchive::input_archive_type archive(yaml, context);
		auto objectScope = archive.OpenObjectScope(0);
		EXPECT_FALSE(objectScope.IsOpened());
		EXPECT_EQ(SerializationResult::Mismatch, objectScope.GetResult());
	}
	{
		const std::string yaml = "5\n";
		YamlArchive::input_archive_type archive(yaml, context);
		auto arrayScope = archive.OpenArrayScope(0);
		EXPECT_FALSE(arrayScope.IsOpened());
		EXPECT_EQ(SerializationResult::Mismatch, arrayScope.GetResult());
	}
}

TEST(RapidYamlArchive, ShouldHandleEmptyAndInvalidRoot)
{
	using BitSerializer::SerializationResult;

	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;
	BitSerializer::SerializationContext context(options);

	for (const std::string& yaml : { std::string(), std::string("# comment") })
	{
		YamlArchive::input_archive_type objectArchive(yaml, context);
		auto objectScope = objectArchive.OpenObjectScope(0);
		EXPECT_FALSE(objectScope.IsOpened());
		EXPECT_EQ(SerializationResult::Mismatch, objectScope.GetResult());

		YamlArchive::input_archive_type arrayArchive(yaml, context);
		auto arrayScope = arrayArchive.OpenArrayScope(0);
		EXPECT_FALSE(arrayScope.IsOpened());
		EXPECT_EQ(SerializationResult::Mismatch, arrayScope.GetResult());
	}
	{
		const std::string yaml = "---";
		YamlArchive::input_archive_type objectArchive(yaml, context);
		auto objectScope = objectArchive.OpenObjectScope(0);
		EXPECT_FALSE(objectScope.IsOpened());
		EXPECT_EQ(SerializationResult::Mismatch, objectScope.GetResult());

		YamlArchive::input_archive_type arrayArchive(yaml, context);
		auto arrayScope = arrayArchive.OpenArrayScope(0);
		EXPECT_TRUE(arrayScope.IsOpened());
		EXPECT_EQ(SerializationResult::Value, arrayScope.GetResult());
	}
	{
		const std::string yaml = "[";
		EXPECT_THROW({
			YamlArchive::input_archive_type archive(yaml, context);
			(void)archive.OpenObjectScope(0);
			}, BitSerializer::ParsingException);
	}

	// With ThrowError a non-container root is reported as a mismatched type
	{
		BitSerializer::SerializationOptions throwOptions;
		throwOptions.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::ThrowError;
		BitSerializer::SerializationContext throwContext(throwOptions);
		for (const std::string& yaml : { std::string(), std::string("# comment") })
		{
			EXPECT_THROW({
				YamlArchive::input_archive_type archive(yaml, throwContext);
				(void)archive.OpenObjectScope(0);
				}, BitSerializer::SerializationException);
			EXPECT_THROW({
				YamlArchive::input_archive_type archive(yaml, throwContext);
				(void)archive.OpenArrayScope(0);
				}, BitSerializer::SerializationException);
		}
	}
}

TEST(RapidYamlArchive, ShouldReturnSaveStatuses)
{
	using BitSerializer::SerializationResult;

	std::string output;
	BitSerializer::SerializationOptions options;
	BitSerializer::SerializationContext context(options);
	YamlArchive::output_archive_type archive(output, context);
	{
		auto objectScope = archive.OpenObjectScope(0);
		ASSERT_EQ(SerializationResult::Value, objectScope.GetResult());
		int intValue = 5;
		EXPECT_EQ(SerializationResult::Value, objectScope.SerializeValue("i", intValue));
		std::string_view stringValue = "text";
		EXPECT_EQ(SerializationResult::Value, objectScope.SerializeValue("s", stringValue));
	}
	archive.Finalize();
	EXPECT_FALSE(output.empty());
}

//-----------------------------------------------------------------------------
// Smoke tests of STD types serialization (more detailed tests in "unit_tests/std_types_tests")
//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, SerializeStdTypes)
{
	TestSerializeType<YamlArchive, TestClassWithSubType<std::atomic_int>>();
	TestSerializeType<YamlArchive, std::pair<std::string, int>>();
	TestSerializeType<YamlArchive, std::tuple<std::string, int, float, bool>>();
	TestSerializeType<YamlArchive, TestClassWithSubType<std::variant<int, std::string, TestPointClass, std::vector<int>>>>();

	TestSerializeType<YamlArchive, TestClassWithSubType<std::unique_ptr<std::string>>>(TestClassWithSubType(std::make_unique<std::string>("test")));
	TestSerializeType<YamlArchive, TestClassWithSubType<std::shared_ptr<std::string>>>(TestClassWithSubType(std::make_shared<std::string>("test")));

	TestSerializeType<YamlArchive, TestClassWithSubType<std::filesystem::path>>(TestClassWithSubType(std::filesystem::temp_directory_path()));

	TestSerializeType<YamlArchive, TestClassWithSubType<std::chrono::system_clock::time_point>>();
	TestSerializeType<YamlArchive, TestClassWithSubType<std::chrono::seconds>>();
}

//-----------------------------------------------------------------------------
// Smoke tests of serialization for custom string-like types
// (declared via BITSERIALIZER_DECLARE_STRING_TYPE)
//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, SerializeStringLikeTypes)
{
	TestSerializeArray<YamlArchive, TestStringLikeType>();
	TestSerializeArray<YamlArchive, TestStdStringLikeType>();
	TestSerializeArray<YamlArchive, TestWStringLikeType>();

	TestSerializeType<YamlArchive>(TestClassWithSubType<TestStringLikeType>(TestStringLikeType("Custom string")));
	TestSerializeType<YamlArchive>(TestClassWithSubType<TestWStringLikeType>(TestWStringLikeType(L"Custom wide string")));
}
