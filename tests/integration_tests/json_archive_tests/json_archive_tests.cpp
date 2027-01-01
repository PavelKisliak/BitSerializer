/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include <sstream>
#include <type_traits>

#include "testing_tools/common_test_methods.h"
#include "testing_tools/string_like_test_types.h"
#include "testing_tools/common_json_test_methods.h"
#include "bitserializer/json_archive.h"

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
#include "bitserializer/types/std/vector.h"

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

// Strict JSON archive tests. JSONC-specific tests live in jsonc_archive_tests.cpp.
using BitSerializer::Json::JsonArchive;

#pragma warning(push)
#pragma warning(disable: 4566)

//-----------------------------------------------------------------------------
// Tests of serialization for fundamental types (at root scope of archive)
//-----------------------------------------------------------------------------
TEST(JsonArchive, SaveBooleanAsTrueFalse)
{
	bool value = false;
	EXPECT_EQ("false", BitSerializer::SaveObject<JsonArchive>(value));
	value = true;
	EXPECT_EQ("true", BitSerializer::SaveObject<JsonArchive>(value));
}

TEST(JsonArchive, SerializeBoolean)
{
	TestSerializeType<JsonArchive, bool>(false);
	TestSerializeType<JsonArchive, bool>(true);
}

TEST(JsonArchive, SerializeFixedIntegers)
{
	TestSerializeType<JsonArchive, uint8_t>(std::numeric_limits<uint8_t>::min());
	TestSerializeType<JsonArchive, uint8_t>(std::numeric_limits<uint8_t>::max());

	TestSerializeType<JsonArchive, int64_t>(std::numeric_limits<int64_t>::min());
	TestSerializeType<JsonArchive, uint64_t>(std::numeric_limits<uint64_t>::max());
}

TEST(JsonArchive, SerializePlatformDependentIntegers)
{
	TestSerializeType<JsonArchive, char>(std::numeric_limits<char>::max());

	TestSerializeType<JsonArchive, short>(std::numeric_limits<short>::min());
	TestSerializeType<JsonArchive, unsigned short>(std::numeric_limits<unsigned short>::max());

	TestSerializeType<JsonArchive, long>(std::numeric_limits<long>::min());
	TestSerializeType<JsonArchive, unsigned long>(std::numeric_limits<unsigned long>::max());

	TestSerializeType<JsonArchive, long long>(std::numeric_limits<long long>::min());
	TestSerializeType<JsonArchive, unsigned long long>(std::numeric_limits<unsigned long long>::max());
}

TEST(JsonArchive, SerializeFloat)
{
	// Min/max floats cannot be tested because of type overflow which happens due lost precision in the RapidJson library
	TestSerializeType<JsonArchive, float>(0.f);
	TestSerializeType<JsonArchive, float>(3.141592654f);
	TestSerializeType<JsonArchive, float>(-3.141592654f);
}

TEST(JsonArchive, SerializeDouble)
{
	TestSerializeType<JsonArchive, double>(std::numeric_limits<double>::min());
	TestSerializeType<JsonArchive, double>(std::numeric_limits<double>::max());
}

TEST(JsonArchive, SerializeLongDouble)
{
	// Covers the `long double` conversion path of the installed package. libc++ implements
	// only the `float` and `double` overloads, so the test must also compile and round-trip
	// with the portable fallback.
	TestSerializeType<JsonArchive, long double>(0.0L);
	TestSerializeType<JsonArchive, long double>(1.5L);
	TestSerializeType<JsonArchive, long double>(-3.25L);
}

TEST(JsonArchive, SaveNonFiniteNumberShouldThrow)
{
	const auto expectOutOfRange = [](auto value)
	{
		const BitSerializer::SerializationException ex = GTestExpectException<BitSerializer::SerializationException>([&] {
			BitSerializer::SaveObject<JsonArchive>(value);
		});
		EXPECT_EQ(BitSerializer::SerializationErrorCode::OutOfRange, ex.GetErrorCode());
	};

	if constexpr (std::numeric_limits<float>::has_infinity)
	{
		expectOutOfRange(std::numeric_limits<float>::infinity());
		expectOutOfRange(-std::numeric_limits<float>::infinity());
	}
	if constexpr (std::numeric_limits<float>::has_quiet_NaN)
	{
		expectOutOfRange(std::numeric_limits<float>::quiet_NaN());
	}
	if constexpr (std::numeric_limits<double>::has_infinity)
	{
		expectOutOfRange(std::numeric_limits<double>::infinity());
		expectOutOfRange(-std::numeric_limits<double>::infinity());
	}
	if constexpr (std::numeric_limits<double>::has_quiet_NaN)
	{
		expectOutOfRange(std::numeric_limits<double>::quiet_NaN());
	}
	if constexpr (std::numeric_limits<long double>::has_infinity)
	{
		expectOutOfRange(std::numeric_limits<long double>::infinity());
		expectOutOfRange(-std::numeric_limits<long double>::infinity());
	}
	if constexpr (std::numeric_limits<long double>::has_quiet_NaN)
	{
		expectOutOfRange(std::numeric_limits<long double>::quiet_NaN());
	}
}

TEST(JsonArchive, ShouldAllowToLoadBooleanFromInteger)
{
	bool actual = false;
	BitSerializer::LoadObject<JsonArchive>(actual, "1");
	EXPECT_EQ(true, actual);
}

TEST(JsonArchive, ShouldAllowToLoadFloatFromInteger)
{
	float actual = 0;
	BitSerializer::LoadObject<JsonArchive>(actual, "100");
	EXPECT_EQ(100, actual);
}

TEST(JsonArchive, SerializeNullptr)
{
	TestSerializeType<JsonArchive, std::nullptr_t>(nullptr);
}

//-----------------------------------------------------------------------------
// Tests of compile-time key handling (string literal keys)
//-----------------------------------------------------------------------------
namespace
{
	struct TestClassWithEscapedKey
	{
		std::string Value = "test";

		template <class TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("Key\"With\\Escapes", Value);
		}
	};

	struct TestClassWithControlCharKey
	{
		std::string Value = "test";

		template <class TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("Key\tTab", Value);
		}
	};
}

TEST(JsonArchive, ShouldEscapeLiteralKeyWithSpecialCharacters)
{
	// A string literal key containing escapable characters must still be escaped (not routed via the raw path).
	const auto result = BitSerializer::SaveObject<JsonArchive>(TestClassWithEscapedKey{});
	EXPECT_EQ("{\"Key\\\"With\\\\Escapes\":\"test\"}", result);
}

TEST(JsonArchive, ShouldEscapeLiteralKeyWithControlCharacter)
{
	const auto result = BitSerializer::SaveObject<JsonArchive>(TestClassWithControlCharKey{});
	EXPECT_EQ("{\"Key\\tTab\":\"test\"}", result);
}

//-----------------------------------------------------------------------------
// Tests of serialization any of std::string (at root scope of archive)
//-----------------------------------------------------------------------------
TEST(JsonArchive, SerializeAnsiSting)
{
	TestSerializeType<JsonArchive, std::string>("Test ANSI string");
}

TEST(JsonArchive, SerializeUtf8Sting)
{
	TestSerializeType<JsonArchive, std::string>(UTF8("Test UTF8 string - Привет мир!"));
}
TEST(JsonArchive, SerializeUnicodeString)
{
	TestSerializeType<JsonArchive, std::wstring>(L"Test wide string - Привет мир!");
	TestSerializeType<JsonArchive, std::u16string>(u"Test UTF-16 string - Привет мир!");
	TestSerializeType<JsonArchive, std::u32string>(U"Test UTF-32 string - Привет мир!");
}

TEST(JsonArchive, SerializeStringWithEscapeSequences)
{
	TestSerializeType<JsonArchive, std::string>("\"\\/\b\f\n\r\t");
}

TEST(JsonArchive, SerializeStringView)
{
	const std::string_view value = "test";

	EXPECT_EQ("\"test\"", BitSerializer::SaveObject<JsonArchive>(value));
}

TEST(JsonArchive, ShouldNotTrimEnumNamesWhenEnabled)
{
	// Arrange
	BitSerializer::SerializationOptions options;
	options.trimStringFields = true;
	TestEnum actual;

	// Act / Assert
	EXPECT_THROW(BitSerializer::LoadObject<JsonArchive>(actual, R"(" Two ")", options), BitSerializer::SerializationException);
}

TEST(JsonArchive, SerializeEnum)
{
	TestSerializeType<JsonArchive, TestEnum>(TestEnum::Two);
}

//-----------------------------------------------------------------------------
// Tests of serialization for c-arrays (at root scope of archive)
//-----------------------------------------------------------------------------
TEST(JsonArchive, SerializeArrayOfBooleans)
{
	TestSerializeArray<JsonArchive, bool>();
}

TEST(JsonArchive, SerializeArrayOfChars)
{
	TestSerializeArray<JsonArchive, char>();
	TestSerializeArray<JsonArchive, unsigned char>();
}

TEST(JsonArchive, SerializeArrayOfIntegers)
{
	TestSerializeArray<JsonArchive, uint16_t>();
	TestSerializeArray<JsonArchive, int64_t>();

	// Test serialize platform dependent types
	TestSerializeArray<JsonArchive, long>();
	TestSerializeArray<JsonArchive, size_t>();
}

TEST(JsonArchive, SerializeArrayOfFloats)
{
	// Min/max floats cannot be tested because of type overflow which happens due lost precision in the RapidJson library
	TestSerializeType<JsonArchive>(std::vector{ -3.141592654f, 0.0f, -3.141592654f });
	TestSerializeArray<JsonArchive, double>();
}

TEST(JsonArchive, SerializeArrayOfNullptrs)
{
	TestSerializeArray<JsonArchive, std::nullptr_t>();
}

TEST(JsonArchive, SerializeArrayOfStrings)
{
	TestSerializeArray<JsonArchive, std::string>();
}

TEST(JsonArchive, SerializeArrayOfUnicodeStrings)
{
	TestSerializeArray<JsonArchive, std::wstring>();
	TestSerializeArray<JsonArchive, std::u16string>();
	TestSerializeArray<JsonArchive, std::u32string>();
}

TEST(JsonArchive, SerializeArrayOfClasses)
{
	TestSerializeArray<JsonArchive, TestPointClass>();
}

TEST(JsonArchive, SerializeTwoDimensionalArray)
{
	TestSerializeTwoDimensionalArray<JsonArchive, int32_t>();
}

//-----------------------------------------------------------------------------
// Tests of serialization for classes
//-----------------------------------------------------------------------------
TEST(JsonArchive, SerializeClassWithMemberBoolean)
{
	TestSerializeType<JsonArchive>(TestClassWithSubTypes<bool>(false));
	TestSerializeType<JsonArchive>(TestClassWithSubTypes<bool>(true));
}

TEST(JsonArchive, SerializeClassWithMemberInteger)
{
	TestSerializeType<JsonArchive>(BuildFixture<TestClassWithSubTypes<int8_t, uint8_t, int64_t, uint64_t, size_t>>());
	TestSerializeType<JsonArchive>(TestClassWithSubTypes(std::numeric_limits<int64_t>::min(), std::numeric_limits<uint64_t>::max()));
}

TEST(JsonArchive, SerializeClassWithMemberFloat)
{
	// Min/max floats cannot be tested because of type overflow which happens due lost precision in the RapidJson library
	TestSerializeType<JsonArchive>(TestClassWithSubTypes(-3.141592654f, 0.0f, -3.141592654f));
}

TEST(JsonArchive, SerializeClassWithMemberDouble)
{
	TestSerializeType<JsonArchive>(TestClassWithSubTypes(std::numeric_limits<double>::min(), 0.0, std::numeric_limits<double>::max()));
}

TEST(JsonArchive, SerializeClassWithMemberNullptr)
{
	TestSerializeType<JsonArchive>(BuildFixture<TestClassWithSubTypes<std::nullptr_t>>());
}

TEST(JsonArchive, SerializeClassWithMemberString)
{
	TestSerializeType<JsonArchive>(BuildFixture<TestClassWithSubTypes<std::string, std::wstring, std::u16string, std::u32string>>());
}

TEST(JsonArchive, SerializeClassWithExternalSerializeFunction)
{
	TestSerializeType<JsonArchive, TestClassWithExternalSerialization>();
}

TEST(JsonArchive, SerializeClassHierarchy)
{
	TestSerializeType<JsonArchive, TestClassWithInheritance<TestPointClass>>();
	TestSerializeType<JsonArchive, TestClassWithInheritance<TestClassWithExternalSerialization>>();
}

TEST(JsonArchive, SerializeClassWithSubClass)
{
	using TestClassType = TestClassWithSubTypes<TestClassWithSubTypes<int64_t>>;
	TestSerializeType<JsonArchive>(BuildFixture<TestClassType>());
}

TEST(JsonArchive, SerializeClassWithSubArray)
{
	TestSerializeType<JsonArchive>(BuildFixture<TestClassWithSubArray<int64_t>>());
}

TEST(JsonArchive, SerializeClassWithSubArrayOfClasses)
{
	TestSerializeType<JsonArchive>(BuildFixture<TestClassWithSubArray<TestPointClass>>());
}

TEST(JsonArchive, SerializeClassWithSubTwoDimArray)
{
	TestSerializeType<JsonArchive>(BuildFixture<TestClassWithSubTwoDimArray<int32_t>>());
}

TEST(JsonArchive, ShouldVisitKeysInObjectScopeWhenReadValues)
{
	TestVisitKeysInObjectScope<JsonArchive>();
}

TEST(JsonArchive, ShouldVisitKeysInObjectScopeWhenSkipValues)
{
	TestVisitKeysInObjectScope<JsonArchive>(true);
}

TEST(JsonArchive, SerializeClassInReverseOrder)
{
	auto fixture = BuildFixture<TestClassWithReverseLoad<int, bool, float, std::string>>();
	TestSerializeType<JsonArchive>(fixture);
}

TEST(JsonArchive, SerializeClassInReverseOrderWithSubArray)
{
	auto fixture = BuildFixture<TestClassWithReverseLoad<int, bool, std::array<uint64_t, 5>, std::string>>();
	TestSerializeType<JsonArchive>(fixture);
}

TEST(JsonArchive, SerializeClassInReverseOrderWithSubObject)
{
	auto fixture = BuildFixture<TestClassWithReverseLoad<int, bool, TestPointClass, std::string>>();
	TestSerializeType<JsonArchive>(fixture);
}

TEST(JsonArchive, SerializeClassShouldNoChangeMissingFields)
{
	TestSkippingObjectValueWhenMismatchKey<JsonArchive>();
}

TEST(JsonArchive, SerializeClassWithSkippingFields)
{
	TestClassWithVersioning arrayOfObjects[3];
	BuildFixture(arrayOfObjects);
	TestSerializeType<JsonArchive>(arrayOfObjects);
}

TEST(JsonArchive, ShouldSkipEmptyKeyWhenLoadingStruct)
{
	TestClassWithSubTypes<int, int> actual(0, 0);
	ASSERT_NO_THROW(BitSerializer::LoadObject<JsonArchive>(actual,
		R"({"": 1, "Member_0": 7, "Member_1": 8})"));
	EXPECT_EQ(7, std::get<0>(actual));
	EXPECT_EQ(8, std::get<1>(actual));
}

TEST(JsonArchive, ShouldSerializeClassWithEmptyKey)
{
	TestClassWithDynamicKey<int> source("", 7);
	std::string output;
	ASSERT_NO_THROW(BitSerializer::SaveObject<JsonArchive>(source, output));
	EXPECT_EQ(R"({"":7})", output);

	TestClassWithDynamicKey<int> actual("", 0);
	ASSERT_NO_THROW(BitSerializer::LoadObject<JsonArchive>(actual, output));
	EXPECT_EQ(7, actual.Value);
}

//-----------------------------------------------------------------------------
// Tests of serialization for raw JSON
//-----------------------------------------------------------------------------
TEST(JsonArchive, SerializeRawJson)
{
	// Arrange
	std::string testJson = R"({"payload":[1,2,3,4,5,6,7,8,9,10]})";
	JsonArchive::raw_type raw;

	// Act
	BitSerializer::LoadObject<JsonArchive>(raw, testJson);
	// Change the source JSON to ensure that the deserialized raw JSON does not reference it
	testJson.assign(testJson.size(), '-');
	std::string actual;
	BitSerializer::SaveObject<JsonArchive>(raw, actual);

	// Assert
	EXPECT_EQ(R"({"payload":[1,2,3,4,5,6,7,8,9,10]})", actual);
}

TEST(JsonArchive, SerializeRawJsonAsObjectMember)
{
	// Arrange
	std::string testJson = R"({"TestValue": [1,2,3,4,5] })";
	TestClassWithSubType testObj(JsonArchive::raw_type(""));

	// Act
	BitSerializer::LoadObject<JsonArchive>(testObj, testJson);
	// Change the source JSON to ensure that the deserialized raw JSON does not reference it
	testJson.assign(testJson.size(), '-');
	std::string actual;
	BitSerializer::SaveObject<JsonArchive>(testObj.GetValue(), actual);

	// Assert
	EXPECT_EQ(R"([1,2,3,4,5])", actual);
}

TEST(JsonArchive, SerializeRawJsonAsArrayElement)
{
	// Arrange
	std::string testJson = R"([ "Text", 3.14 ])";
	JsonArchive::raw_type rawJson[2];

	// Act
	BitSerializer::LoadObject<JsonArchive>(rawJson, testJson);
	// Change the source JSON to ensure that the deserialized raw JSON does not reference it
	testJson.assign(testJson.size(), '-');
	std::string actual1, actual2;
	BitSerializer::SaveObject<JsonArchive>(rawJson[0], actual1);
	BitSerializer::SaveObject<JsonArchive>(rawJson[1], actual2);

	// Assert
	EXPECT_EQ(R"("Text")", actual1);
	EXPECT_EQ("3.14", actual2);
}

TEST(JsonArchive, SerializeRawJsonToStream)
{
	// Arrange
	std::istringstream ss(R"({"payload":[1,2,3,4,5,6,7,8,9,10]})");
	JsonArchive::raw_type raw;
	BitSerializer::SerializationOptions options;
	options.streamOptions.writeBom = false;

	// Act
	BitSerializer::LoadObject<JsonArchive>(raw, ss);
	std::ostringstream actual;
	BitSerializer::SaveObject<JsonArchive>(raw, actual, options);

	// Assert
	EXPECT_EQ(R"({"payload":[1,2,3,4,5,6,7,8,9,10]})", actual.str());
}

namespace
{
	struct TypedPayloadMessage
	{
		std::string Id;
		std::vector<int> Payload;

		template <typename TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("id", Id);
			archive << BitSerializer::KeyValue("payload", Payload);
		}
	};

	struct RawPayloadMessage
	{
		std::string Id;
		JsonArchive::raw_type Payload;

		template <typename TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("id", Id);
			archive << BitSerializer::KeyValue("payload", Payload);
		}
	};
}

TEST(JsonArchive, SerializeRawJsonPassthrough)
{
	// Arrange
	TypedPayloadMessage producer;
	producer.Id = "msg-1";
	producer.Payload = { 1, 2, 3, 4, 5 };
	std::string incoming;
	BitSerializer::SaveObject<JsonArchive>(producer, incoming);

	// Act: read the message keeping the payload opaque, then forward it under a new id
	RawPayloadMessage consumer;
	BitSerializer::LoadObject<JsonArchive>(consumer, incoming);
	// Change the source JSON to ensure that the deserialized raw JSON does not reference it
	incoming.assign(incoming.size(), '-');

	consumer.Id = "fwd-1";
	std::string outgoing;
	BitSerializer::SaveObject<JsonArchive>(consumer, outgoing);

	// Assert
	TypedPayloadMessage expected;
	expected.Id = "fwd-1";
	expected.Payload = { 1, 2, 3, 4, 5 };
	std::string expectedData;
	BitSerializer::SaveObject<JsonArchive>(expected, expectedData);
	EXPECT_EQ(expectedData, outgoing);
}

TEST(JsonArchive, SerializeRawJsonFromEncodedStream)
{
	const std::string testJson = UTF8("{\"id\":\"msg-1\",\"payload\":[\"Привет😀\",1,2,3]}");
	std::istringstream ss(EncodeUtf8ToEncodedStream<BitSerializer::Convert::Utf::Utf16Le>(testJson, true));
	RawPayloadMessage actual;
	BitSerializer::LoadObject<JsonArchive>(actual, ss);
	EXPECT_EQ("msg-1", actual.Id);
	EXPECT_EQ(UTF8("[\"Привет😀\",1,2,3]"), actual.Payload.Get());
}

TEST(JsonArchive, ShouldLoadObjectWithMissingRawPayloadKey)
{
	RawPayloadMessage actual;

	EXPECT_NO_THROW(BitSerializer::LoadObject<JsonArchive>(actual, R"({"id":"msg-1"})"));
	EXPECT_EQ("msg-1", actual.Id);
	EXPECT_TRUE(actual.Payload.Get().empty());
}

TEST(JsonArchive, ShouldReturnRawPayloadStatuses)
{
	using BitSerializer::SerializationResult;

	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;
	BitSerializer::SerializationContext context(options);

	{
		JsonArchive::input_archive_type archive(R"({"payload": null})", context);
		auto scope = archive.OpenObjectScope(0);
		ASSERT_EQ(SerializationResult::Value, scope.GetResult());

		JsonArchive::raw_type payload;
		EXPECT_EQ(SerializationResult::Value, scope.SerializeValue("payload", payload));
		EXPECT_EQ("null", payload.Get());
		EXPECT_EQ(SerializationResult::Absent, scope.SerializeValue("missing", payload));
	}
	{
		JsonArchive::input_archive_type archive("null", context);
		JsonArchive::raw_type payload;
		EXPECT_EQ(SerializationResult::Value, archive.SerializeValue(payload));
		EXPECT_EQ("null", payload.Get());
	}
}

//-----------------------------------------------------------------------------
// Test paths in archive
//-----------------------------------------------------------------------------
TEST(JsonArchive, ShouldReturnPathInObjectScopeWhenLoading)
{
	TestGetPathInJsonObjectScopeWhenLoading<JsonArchive>();
	TestGetPathEscapesKeysInObjectScope<JsonArchive>();
}

TEST(JsonArchive, ShouldUseZeroBasedIndicesInValidationPathInsideArray)
{
	TestValidationPathInNestedArray<JsonArchive>();
}

TEST(JsonArchive, ShouldReturnPathInArrayScopeWhenLoading)
{
	TestGetPathInJsonArrayScopeWhenLoading<JsonArchive>();
}

TEST(JsonArchive, ShouldReturnPathInRootArrayScopeWhenLoading)
{
	TestGetPathInRootArrayScopeWhenLoading<JsonArchive>();
}

namespace
{
	struct SpecialKeyNestedModel
	{
		int Value = 0;

		template <typename TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("c~d", Value, BitSerializer::Validate::Required());
		}
	};

	struct SpecialKeyModel
	{
		SpecialKeyNestedModel Nested;

		template <typename TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("a/b", Nested);
		}
	};
}

TEST(JsonArchive, ShouldEscapeKeysInValidationPath)
{
	const std::string json = R"({"a/b":{"other":1}})";

	SpecialKeyModel actual;
	const auto ex = GTestExpectException<BitSerializer::ValidationException>([&] {
		BitSerializer::LoadObject<JsonArchive>(actual, json);
	});
	const auto& validationErrors = ex.GetValidationErrors();
	ASSERT_EQ(1U, validationErrors.size());
	EXPECT_NE(validationErrors.cend(), validationErrors.find("/a~1b/c~0d"));

	std::istringstream stream(json);
	SpecialKeyModel streamActual;
	const auto streamEx = GTestExpectException<BitSerializer::ValidationException>([&] {
		BitSerializer::LoadObject<JsonArchive>(streamActual, stream);
	});
	const auto& streamValidationErrors = streamEx.GetValidationErrors();
	ASSERT_EQ(1U, streamValidationErrors.size());
	EXPECT_NE(streamValidationErrors.cend(), streamValidationErrors.find("/a~1b/c~0d"));
}

//-----------------------------------------------------------------------------
// Tests format output JSON
//-----------------------------------------------------------------------------
TEST(JsonArchive, SaveWithFormatting)
{
	TestSaveFormattedJson<JsonArchive>();
}

TEST(JsonArchive, SaveWithUnsupportedPaddingCharShouldThrow)
{
	BitSerializer::SerializationOptions options;
	options.formatOptions.enableFormat = true;
	options.formatOptions.paddingChar = '|';
	const TestPointClass value;
	std::string output;

	const auto ex = GTestExpectException<BitSerializer::SerializationException>([&] {
		BitSerializer::SaveObject<JsonArchive>(value, output, options);
	});
	EXPECT_EQ(BitSerializer::SerializationErrorCode::InvalidOptions, ex.GetErrorCode());
}

//-----------------------------------------------------------------------------
// Native `std::string_view` keys (passed through without conversion to key_type)
//-----------------------------------------------------------------------------
TEST(JsonArchive, SerializeWithStringViewKey)
{
	[[maybe_unused]] constexpr std::string_view key = "TestValue";
	static_assert(std::is_same_v<decltype(BitSerializer::Detail::ToArchiveKey<JsonArchive>(key)), const std::string_view&>);

	TestSerializeType<JsonArchive, TestClassWithStringViewKey<int>>();
	TestSerializeType<JsonArchive, TestClassWithStringViewKey<std::string>>();
}

//-----------------------------------------------------------------------------
// Tests streams / files
//-----------------------------------------------------------------------------
TEST(JsonArchive, SerializeClassToStream) {
	TestSerializeClassToStream<JsonArchive>(BuildFixture<TestPointClass>());
}

TEST(JsonArchive, SaveObjectWithExplicitOutputStreamType) {
	TestSaveObjectWithExplicitOutputStream<JsonArchive>(BuildFixture<TestPointClass>());
}

TEST(JsonArchive, SerializeArrayOfClassesToStream)
{
	TestClassWithSubTypes<short, int, long, size_t, double, std::string> testArray[3];
	BuildFixture(testArray);
	TestSerializeArrayToStream<JsonArchive>(testArray);
}

TEST(JsonArchive, SerializeUnicodeToEncodedStream) {
	TestClassWithSubType<std::wstring> TestValue(L"Привет мир!");
	TestSerializeClassToStream<JsonArchive>(TestValue);
}

TEST(JsonArchive, LoadFromUtf8Stream) {
	TestLoadJsonFromEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf8>(false);
}
TEST(JsonArchive, LoadFromUtf8StreamWithBom) {
	TestLoadJsonFromEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf8>(true);
}

TEST(JsonArchive, LoadFromUtf16LeStream) {
	TestLoadJsonFromEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf16Le>(false);
}
TEST(JsonArchive, LoadFromUtf16LeStreamWithBom) {
	TestLoadJsonFromEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf16Le>(true);
}

TEST(JsonArchive, LoadFromUtf16BeStream) {
	TestLoadJsonFromEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf16Be>(false);
}
TEST(JsonArchive, LoadFromUtf16BeStreamWithBom) {
	TestLoadJsonFromEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf16Be>(true);
}

TEST(JsonArchive, LoadFromUtf32LeStream) {
	TestLoadJsonFromEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf32Le>(false);
}
TEST(JsonArchive, LoadFromUtf32LeStreamWithBom) {
	TestLoadJsonFromEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf32Le>(true);
}

TEST(JsonArchive, LoadFromUtf32BeStream) {
	TestLoadJsonFromEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf32Be>(false);
}
TEST(JsonArchive, LoadFromUtf32BeStreamWithBom) {
	TestLoadJsonFromEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf32Be>(true);
}

TEST(JsonArchive, SaveToUtf8Stream) {
	TestSaveJsonToEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf8>(false);
}
TEST(JsonArchive, SaveToUtf8StreamWithBom) {
	TestSaveJsonToEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf8>(true);
}

TEST(JsonArchive, SaveToUtf16LeStream) {
	TestSaveJsonToEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf16Le>(false);
}
TEST(JsonArchive, SaveToUtf16LeStreamWithBom) {
	TestSaveJsonToEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf16Le>(true);
}

TEST(JsonArchive, SaveToUtf16BeStream) {
	TestSaveJsonToEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf16Be>(false);
}
TEST(JsonArchive, SaveToUtf16BeStreamWithBom) {
	TestSaveJsonToEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf16Be>(true);
}

TEST(JsonArchive, SaveToUtf32LeStream) {
	TestSaveJsonToEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf32Le>(false);
}
TEST(JsonArchive, SaveToUtf32LeStreamWithBom) {
	TestSaveJsonToEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf32Le>(true);
}

TEST(JsonArchive, SaveToUtf32BeStream) {
	TestSaveJsonToEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf32Be>(false);
}
TEST(JsonArchive, SaveToUtf32BeStreamWithBom) {
	TestSaveJsonToEncodedStream<JsonArchive, BitSerializer::Convert::Utf::Utf32Be>(true);
}

TEST(JsonArchive, ThrowExceptionWhenUnsupportedStreamEncoding)
{
	BitSerializer::SerializationOptions serializationOptions;
	serializationOptions.streamOptions.encoding = static_cast<BitSerializer::Convert::Utf::UtfType>(-1);  // NOLINT(clang-analyzer-optin.core.EnumCastOutOfRange)
	std::stringstream outputStream;
	auto testObj = BuildFixture<TestClassWithSubTypes<std::string>>();
	EXPECT_THROW(BitSerializer::SaveObject<JsonArchive>(testObj, outputStream, serializationOptions), BitSerializer::SerializationException);
}

TEST(JsonArchive, SerializeToFile) {
	TestSerializeArrayToFile<JsonArchive>();
	TestSerializeArrayToFile<JsonArchive>(true);
}

TEST(JsonArchive, SerializeToFileThrowExceptionWhenAlreadyExists) {
	TestThrowExceptionWhenFileAlreadyExists<JsonArchive>();
}

TEST(JsonArchive, ThrowExceptionWhenFileNotFound)
{
	const auto testFilePath = std::filesystem::temp_directory_path() / "BitSerializerMissingFile.json";
	std::filesystem::remove(testFilePath);

	TestPointClass point;
	const auto exception = GTestExpectException<BitSerializer::SerializationException>([&] {
		BitSerializer::LoadObjectFromFile<JsonArchive>(point, testFilePath);
	});
	EXPECT_EQ(BitSerializer::SerializationErrorCode::InputOutputError, exception.GetErrorCode());
	EXPECT_NE(std::string::npos, std::string(exception.what()).find("File not found"));
}

TEST(JsonArchive, ThrowExceptionWhenFileCannotBeOpened)
{
	const auto missingDir = std::filesystem::temp_directory_path() / "BitSerializerMissingDir";
	std::filesystem::remove_all(missingDir);
	const auto testFilePath = missingDir / "Test.json";

	const auto exception = GTestExpectException<BitSerializer::SerializationException>([&] {
		BitSerializer::SaveObjectToFile<JsonArchive>(TestPointClass{}, testFilePath);
	});
	EXPECT_EQ(BitSerializer::SerializationErrorCode::InputOutputError, exception.GetErrorCode());
	EXPECT_NE(std::string::npos, std::string(exception.what()).find("Could not open file"));
}

//-----------------------------------------------------------------------------
// Tests of errors handling
//-----------------------------------------------------------------------------
TEST(JsonArchive, ShouldRejectTrailingGarbage)
{
	// The reader-level behavior (whitespace, garbage, JSONC comments) is covered by unit tests;
	// here we only verify that `LoadObject` reaches `Finalize()` for both input types.
	const auto expectParsingError = [](auto& value, const char* json)
	{
		const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
			BitSerializer::LoadObject<JsonArchive>(value, json);
		});
		EXPECT_EQ(1U, ex.line);
	};

	int intValue{};
	expectParsingError(intValue, "1 2");
	TestPointClass pointValue{};
	expectParsingError(pointValue, "{}x");

	std::istringstream stream("1 2");
	int streamValue{};
	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		BitSerializer::LoadObject<JsonArchive>(streamValue, stream);
	});
	EXPECT_EQ(1U, ex.line);
}

TEST(JsonArchive, ShouldRejectJsoncComments)
{
	const std::string jsonc = R"({ /* comment */ "x": 1, "y": 2 })";
	TestPointClass point;
	EXPECT_THROW(BitSerializer::LoadObject<JsonArchive>(point, jsonc), BitSerializer::ParsingException);
}

TEST(JsonArchive, ThrowExceptionWhenUnexpectedEnd)
{
	try
	{
		std::string str;
		BitSerializer::LoadObject<JsonArchive>(str, "\"Hello");
		EXPECT_FALSE(true);
	}
	catch (const BitSerializer::ParsingException& ex)
	{
		EXPECT_EQ(6U, ex.offset);
	}
	catch (const std::exception&)
	{
		EXPECT_FALSE(true);
	}
}

TEST(JsonArchive, ThrowExceptionWhenUnexpectedEndInObject)
{
	try
	{
		TestPointClass point;
		BitSerializer::LoadObject<JsonArchive>(point, R"({ "x":10, "y": })");
		EXPECT_FALSE(true);
	}
	catch (const BitSerializer::ParsingException& ex)
	{
		EXPECT_EQ(15U, ex.offset);
	}
	catch (const std::exception&)
	{
		EXPECT_FALSE(true);
	}
}

TEST(JsonArchive, ThrowExceptionWhenUnexpectedEndInArray)
{
	try
	{
		bool testArray[3];
		BitSerializer::LoadObject<JsonArchive>(testArray, "[ true, false");
		EXPECT_FALSE(true);
	}
	catch (const BitSerializer::ParsingException& ex)
	{
		EXPECT_EQ(13U, ex.offset);
	}
	catch (const std::exception&)
	{
		EXPECT_FALSE(true);
	}
}

TEST(JsonArchive, ThrowParsingExceptionWithCorrectPosition)
{
	const char* testJson = R"([
	{ "x": 10, "y": 20},
	{ "x": 11, y: 21}
])";
	TestPointClass testList[2];
	try
	{
		BitSerializer::LoadObject<JsonArchive>(testList, testJson);
		EXPECT_FALSE(true);
	}
	catch (const BitSerializer::ParsingException& ex)
	{
		EXPECT_TRUE(ex.offset > 24 && ex.offset < std::strlen(testJson));
	}
	catch (const std::exception&)
	{
		EXPECT_FALSE(true);
	}
}

TEST(JsonArchive, ThrowParsingExceptionWithByteOffsetInEncodedStream)
{
	const std::string testJson = UTF8("{\"msg\":\"Привет😀\",\"TestValue\":12abc}");
	const size_t utf8ErrorIndex = testJson.find("abc");
	const std::string source = EncodeUtf8ToEncodedStream<BitSerializer::Convert::Utf::Utf16Le>(testJson, true);
	const size_t expectedOffset = EncodeUtf8ToEncodedStream<BitSerializer::Convert::Utf::Utf16Le>(std::string_view(testJson).substr(0, utf8ErrorIndex), true).size();
	std::istringstream ss(source);
	TestClassWithSubType<int> value(0);
	const auto ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		BitSerializer::LoadObject<JsonArchive>(value, ss);
	});
	EXPECT_EQ(1U, ex.line);
	EXPECT_EQ(expectedOffset, ex.offset);
}

// The malformed content below is detected only when the object scope is closed
// (from its destructor), so the parsing exception is thrown from there.
TEST(JsonArchive, ThrowParsingExceptionOnMalformedObject)
{
	TestPointClass point;
	EXPECT_THROW(
		BitSerializer::LoadObject<JsonArchive>(point, R"({ "x":1, "y":2 "z":3 })"),
		BitSerializer::ParsingException);
}

TEST(JsonArchive, ThrowParsingExceptionOnMalformedNestedObject)
{
	const char* testJson = R"([{ "x":1, "y":2 "z":3 }, { "x":4, "y":5 }])";
	std::vector<TestPointClass> points;
	EXPECT_THROW(
		BitSerializer::LoadObject<JsonArchive>(points, testJson),
		BitSerializer::ParsingException);
}

//-----------------------------------------------------------------------------
TEST(JsonArchive, ThrowValidationExceptionWhenMissedRequiredValue) {
	TestValidationForNamedValues<JsonArchive, TestClassForCheckValidation<bool>>();
	TestValidationForNamedValues<JsonArchive, TestClassForCheckValidation<int>>();
	TestValidationForNamedValues<JsonArchive, TestClassForCheckValidation<double>>();
	TestValidationForNamedValues<JsonArchive, TestClassForCheckValidation<std::string>>();
	TestValidationForNamedValues<JsonArchive, TestClassForCheckValidation<TestPointClass>>();
	TestValidationForNamedValues<JsonArchive, TestClassForCheckValidation<int[3]>>();
}

TEST(JsonArchive, ValidateMissingField)
{
	TestValidationStatusesOnMissingField<JsonArchive>();
}

TEST(JsonArchive, ValidateNullValue)
{
	TestValidationStatusesOnNull<JsonArchive>();
}

TEST(JsonArchive, FallbackOnSkippedValue)
{
	TestFallbackOnSkippedValue<JsonArchive>();
}

//-----------------------------------------------------------------------------
// Test MismatchedTypesPolicy::ThrowError
//-----------------------------------------------------------------------------
TEST(JsonArchive, ThrowMismatchedTypesExceptionWhenLoadIntToBoolean) {
	TestMismatchedFieldPolicy<JsonArchive, int, bool>(BitSerializer::MismatchedTypesPolicy::ThrowError);
	TestMismatchedFieldPolicy<JsonArchive, uint32_t, bool>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}
TEST(JsonArchive, ThrowMismatchedTypesExceptionWhenLoadStringToBoolean) {
	TestMismatchedFieldPolicy<JsonArchive, std::string, bool>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}
TEST(JsonArchive, ThrowMismatchedTypesExceptionWhenLoadStringToInteger) {
	TestMismatchedFieldPolicy<JsonArchive, std::string, int32_t>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}
TEST(JsonArchive, ThrowMismatchedTypesExceptionWhenLoadStringToFloat) {
	TestMismatchedFieldPolicy<JsonArchive, std::string, float>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}
TEST(JsonArchive, ThrowMismatchedTypesExceptionWhenLoadSignedToUnsigned) {
	TestMismatchedFieldPolicy<JsonArchive, int32_t, bool>(BitSerializer::MismatchedTypesPolicy::ThrowError);
	TestMismatchedFieldPolicy<JsonArchive, int32_t, uint32_t>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

TEST(JsonArchive, ThrowMismatchedTypesExceptionWhenLoadNumberToString) {
	TestMismatchedFieldPolicy<JsonArchive, int32_t, std::string>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}
TEST(JsonArchive, ThrowMismatchedTypesExceptionWhenLoadFloatToInt) {
	TestMismatchedFieldPolicy<JsonArchive, float, int>(BitSerializer::MismatchedTypesPolicy::ThrowError);
	TestMismatchedFieldPolicy<JsonArchive, double, int>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

TEST(JsonArchive, ThrowMismatchedTypesExceptionWhenLoadIntegerToArray) {
	TestMismatchedFieldPolicy<JsonArchive, int32_t, int32_t[3]>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}
TEST(JsonArchive, ThrowMismatchedTypesExceptionWhenLoadIntegerToObject) {
	TestMismatchedFieldPolicy<JsonArchive, int32_t, TestPointClass>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

TEST(JsonArchive, ThrowMismatchedTypesExceptionWhenLoadValueToNull) {
	TestNullTargetPolicy<JsonArchive>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

TEST(JsonArchive, ThrowMismatchedTypesExceptionWhenLoadArrayOfArrays) {
	TestRootMismatchPolicy<JsonArchive, int[2], int[2][3]>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

TEST(JsonArchive, ThrowMismatchedTypesExceptionWhenLoadRootMismatch) {
	TestRootMismatchPolicy<JsonArchive, int, TestPointClass>(BitSerializer::MismatchedTypesPolicy::ThrowError);
	TestRootMismatchPolicy<JsonArchive, int, std::vector<int>>(BitSerializer::MismatchedTypesPolicy::ThrowError);
	TestRootMismatchPolicy<JsonArchive, int, std::string>(BitSerializer::MismatchedTypesPolicy::ThrowError);
	TestRootMismatchPolicy<JsonArchive, TestClassWithSubType<int>, int>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

//-----------------------------------------------------------------------------
// Test MismatchedTypesPolicy::Skip
//-----------------------------------------------------------------------------
TEST(JsonArchive, ThrowValidationExceptionWhenLoadIntToBoolean) {
	TestMismatchedFieldPolicy<JsonArchive, int, bool>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestMismatchedFieldPolicy<JsonArchive, uint32_t, bool>(BitSerializer::MismatchedTypesPolicy::Skip);
}
TEST(JsonArchive, ThrowValidationExceptionWhenLoadStringToBoolean) {
	TestMismatchedFieldPolicy<JsonArchive, std::string, bool>(BitSerializer::MismatchedTypesPolicy::Skip);
}
TEST(JsonArchive, ThrowValidationExceptionWhenLoadStringToInteger) {
	TestMismatchedFieldPolicy<JsonArchive, std::string, int32_t>(BitSerializer::MismatchedTypesPolicy::Skip);
}
TEST(JsonArchive, ThrowValidationExceptionWhenLoadStringToFloat) {
	TestMismatchedFieldPolicy<JsonArchive, std::string, float>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestMismatchedFieldPolicy<JsonArchive, std::string, double>(BitSerializer::MismatchedTypesPolicy::Skip);
}

TEST(JsonArchive, ThrowValidationExceptionWhenLoadFloatToInteger) {
	TestMismatchedFieldPolicy<JsonArchive, float, uint32_t>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestMismatchedFieldPolicy<JsonArchive, double, uint32_t>(BitSerializer::MismatchedTypesPolicy::Skip);
}
TEST(JsonArchive, ThrowValidationExceptionWhenLoadFloatToInt) {
	TestMismatchedFieldPolicy<JsonArchive, float, int>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestMismatchedFieldPolicy<JsonArchive, double, int>(BitSerializer::MismatchedTypesPolicy::Skip);
}
TEST(JsonArchive, ThrowValidationExceptionWhenLoadNullToAnyType) {
	// It doesn't matter what kind of MismatchedTypesPolicy is used, should throw only validation exception
	TestMismatchedFieldPolicy<JsonArchive, std::nullptr_t, bool>(BitSerializer::MismatchedTypesPolicy::ThrowError);
	TestMismatchedFieldPolicy<JsonArchive, std::nullptr_t, uint32_t>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestMismatchedFieldPolicy<JsonArchive, std::nullptr_t, double>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

TEST(JsonArchive, SkipValueWhenLoadValueToNull)
{
	TestNullTargetPolicy<JsonArchive>(BitSerializer::MismatchedTypesPolicy::Skip);
}

TEST(JsonArchive, IgnoreMissingKeyWhenLoadNull)
{
	TestMissingNullTargetKey<JsonArchive>();
}

TEST(JsonArchive, ThrowValidationExceptionWhenLoadIntegerToArray) {
	TestMismatchedFieldPolicy<JsonArchive, int32_t, int32_t[3]>(BitSerializer::MismatchedTypesPolicy::Skip);
}
TEST(JsonArchive, ThrowValidationExceptionWhenLoadIntegerToObject) {
	TestMismatchedFieldPolicy<JsonArchive, int32_t, TestPointClass>(BitSerializer::MismatchedTypesPolicy::Skip);
}

TEST(JsonArchive, SkipValueWhenLoadArrayOfArrays)
{
	TestRootMismatchPolicy<JsonArchive, int[2], int[2][3]>(BitSerializer::MismatchedTypesPolicy::Skip, [](const auto& target) {
		const int expected[2][3]{};
		GTestExpectEq(expected, target);
	});
}

TEST(JsonArchive, SkipValueWhenLoadRootMismatch)
{
	TestRootMismatchPolicy<JsonArchive, int, TestPointClass>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestRootMismatchPolicy<JsonArchive, int, std::vector<int>>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestRootMismatchPolicy<JsonArchive, int, std::string>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestRootMismatchPolicy<JsonArchive, TestClassWithSubType<int>, int>(BitSerializer::MismatchedTypesPolicy::Skip);
}

//-----------------------------------------------------------------------------
// Tests of skipped array values
//-----------------------------------------------------------------------------
TEST(JsonArchive, ShouldConsumeArraySlotForSkippedValue)
{
	TestSkippedArrayValues<JsonArchive>();
}

TEST(JsonArchive, ShouldConsumeArraySlotForMismatchedValue)
{
	TestMismatchedArrayValue<JsonArchive>(R"(["not a number", 5])");
}

TEST(JsonArchive, ShouldSkipMismatchedObjectInArrayWhenPolicyIsSkip)
{
	TestMismatchedObjectArrayValue<JsonArchive>();
}

//-----------------------------------------------------------------------------
// Test OverflowNumberPolicy::ThrowError
//-----------------------------------------------------------------------------
TEST(JsonArchive, ThrowSerializationExceptionWhenOverflowInt8) {
	TestOverflowNumberPolicy<JsonArchive, int16_t, int8_t>(BitSerializer::OverflowNumberPolicy::ThrowError);
	TestOverflowNumberPolicy<JsonArchive, uint16_t, uint8_t>(BitSerializer::OverflowNumberPolicy::ThrowError);
}
TEST(JsonArchive, ThrowSerializationExceptionWhenOverflowInt16) {
	TestOverflowNumberPolicy<JsonArchive, int32_t, int16_t>(BitSerializer::OverflowNumberPolicy::ThrowError);
	TestOverflowNumberPolicy<JsonArchive, uint32_t, uint16_t>(BitSerializer::OverflowNumberPolicy::ThrowError);
}
TEST(JsonArchive, ThrowSerializationExceptionWhenOverflowInt32) {
	TestOverflowNumberPolicy<JsonArchive, int64_t, int32_t>(BitSerializer::OverflowNumberPolicy::ThrowError);
	TestOverflowNumberPolicy<JsonArchive, uint64_t, uint32_t>(BitSerializer::OverflowNumberPolicy::ThrowError);
}
TEST(JsonArchive, ThrowSerializationExceptionWhenOverflowFloat) {
	TestOverflowNumberPolicy<JsonArchive, double, float>(BitSerializer::OverflowNumberPolicy::ThrowError);
}

//-----------------------------------------------------------------------------
// Test OverflowNumberPolicy::Skip
//-----------------------------------------------------------------------------
TEST(JsonArchive, ThrowValidationExceptionWhenNumberOverflowInt8) {
	TestOverflowNumberPolicy<JsonArchive, int16_t, int8_t>(BitSerializer::OverflowNumberPolicy::Skip);
	TestOverflowNumberPolicy<JsonArchive, uint16_t, uint8_t>(BitSerializer::OverflowNumberPolicy::Skip);
}
TEST(JsonArchive, ThrowValidationExceptionWhenNumberOverflowInt16) {
	TestOverflowNumberPolicy<JsonArchive, int32_t, int16_t>(BitSerializer::OverflowNumberPolicy::Skip);
	TestOverflowNumberPolicy<JsonArchive, uint32_t, uint16_t>(BitSerializer::OverflowNumberPolicy::Skip);
}
TEST(JsonArchive, ThrowValidationExceptionWhenNumberOverflowInt32) {
	TestOverflowNumberPolicy<JsonArchive, int64_t, int32_t>(BitSerializer::OverflowNumberPolicy::Skip);
	TestOverflowNumberPolicy<JsonArchive, uint64_t, uint32_t>(BitSerializer::OverflowNumberPolicy::Skip);
}
TEST(JsonArchive, ThrowValidationExceptionWhenNumberOverflowFloat) {
	TestOverflowNumberPolicy<JsonArchive, double, float>(BitSerializer::OverflowNumberPolicy::Skip);
}

//-----------------------------------------------------------------------------
// Test UtfEncodingErrorPolicy
//-----------------------------------------------------------------------------
TEST(JsonArchive, ThrowSerializationExceptionWhenEncodingError) {
	TestEncodingPolicy<JsonArchive>(BitSerializer::Convert::Utf::UtfEncodingErrorPolicy::ThrowError);
}

TEST(JsonArchive, ShouldSkipInvalidUtfWhenPolicyIsSkip) {
	TestEncodingPolicy<JsonArchive>(BitSerializer::Convert::Utf::UtfEncodingErrorPolicy::Skip);
}

//-----------------------------------------------------------------------------
// Tests of `std::optional` (additional coverage of MismatchedTypesPolicy handling)
//-----------------------------------------------------------------------------
TEST(JsonArchive, SerializeStdOptionalAsRootElement)
{
	// Simple types as root element
	TestSerializeType<JsonArchive>(std::optional<bool>());
	TestSerializeType<JsonArchive>(std::optional<bool>(std::nullopt));

	TestSerializeType<JsonArchive>(std::optional<int>());
	TestSerializeType<JsonArchive>(std::optional<int>(std::nullopt));

	TestSerializeType<JsonArchive>(std::optional<float>());
	TestSerializeType<JsonArchive>(std::optional<float>(std::nullopt));

	TestSerializeType<JsonArchive>(std::optional<std::string>());
	TestSerializeType<JsonArchive>(std::optional<std::string>(std::nullopt));

	// Object as root element
	TestSerializeType<JsonArchive>(std::optional<TestPointClass>());
	TestSerializeType<JsonArchive>(std::optional<TestPointClass>(std::nullopt));

	// Array as root element
	TestSerializeType<JsonArchive>(std::optional<std::vector<int>>());
	TestSerializeType<JsonArchive>(std::optional<std::vector<int>>(std::nullopt));
}

TEST(JsonArchive, SerializeStdOptionalAsObjectMember)
{
	// Simple types as members of object
	TestSerializeType<JsonArchive, TestClassWithSubType<std::optional<bool>>>();
	TestSerializeType<JsonArchive, TestClassWithSubType<std::optional<bool>>>(TestClassWithSubType(std::optional<bool>(std::nullopt)));

	TestSerializeType<JsonArchive, TestClassWithSubType<std::optional<int>>>();
	TestSerializeType<JsonArchive, TestClassWithSubType<std::optional<int>>>(TestClassWithSubType(std::optional<int>(std::nullopt)));

	TestSerializeType<JsonArchive, TestClassWithSubType<std::optional<float>>>();
	TestSerializeType<JsonArchive, TestClassWithSubType<std::optional<float>>>(TestClassWithSubType(std::optional<float>(std::nullopt)));

	TestSerializeType<JsonArchive, TestClassWithSubType<std::optional<std::string>>>();
	TestSerializeType<JsonArchive, TestClassWithSubType<std::optional<std::string>>>(TestClassWithSubType(std::optional<std::string>(std::nullopt)));

	// Object as member of object
	TestSerializeType<JsonArchive, TestClassWithSubType<std::optional<TestPointClass>>>();
	TestSerializeType<JsonArchive, TestClassWithSubType<std::optional<TestPointClass>>>(TestClassWithSubType(std::optional<TestPointClass>(std::nullopt)));

	// Array as member of object
	TestSerializeType<JsonArchive, TestClassWithSubType<std::optional<std::vector<int>>>>();
	TestSerializeType<JsonArchive, TestClassWithSubType<std::optional<std::vector<int>>>>(TestClassWithSubType(std::optional<std::vector<int>>(std::nullopt)));
}

//-----------------------------------------------------------------------------
// Tests of nullable fields with `OmitIfNull`
//-----------------------------------------------------------------------------
TEST(JsonArchive, SerializeOmitIfNullShouldSkipEmptyFields)
{
	// Empty values are omitted
	TestClassWithNullableValues source[1];
	EXPECT_EQ(R"([{"id":0}])", BitSerializer::SaveObject<JsonArchive>(source));

	// Non-empty values are written
	source[0].optionalInt = 7;
	source[0].sharedInt = std::make_shared<int>(8);
	source[0].uniqueInt = std::make_unique<int>(9);
	EXPECT_EQ(R"([{"id":0,"optionalInt":7,"sharedInt":8,"uniqueInt":9}])", BitSerializer::SaveObject<JsonArchive>(source));

	// String fields are omitted in the same way
	TestClassWithNullableString stringSource[1];
	EXPECT_EQ("[{}]", BitSerializer::SaveObject<JsonArchive>(stringSource));
	stringSource[0].text = "user@example.com";
	EXPECT_EQ(R"([{"text":"user@example.com"}])", BitSerializer::SaveObject<JsonArchive>(stringSource));
}

TEST(JsonArchive, SerializeOmitIfNullWithNestedValues)
{
	// Empty values are omitted
	TestClassWithNullableNestedValues source[1];
	EXPECT_EQ("[{}]", BitSerializer::SaveObject<JsonArchive>(source));

	// Non-empty nested values are written
	source[0].vector = std::vector<int>{ 1, 2 };
	source[0].object = TestPointClass(3, 4);
	const auto output = BitSerializer::SaveObject<JsonArchive>(source);
	EXPECT_EQ(R"([{"vector":[1,2],"object":{"x":3,"y":4}}])", output);

	// Load the nested values back
	TestClassWithNullableNestedValues target[1];
	BitSerializer::LoadObject<JsonArchive>(target, output);
	ASSERT_TRUE(target[0].vector.has_value());
	EXPECT_EQ((std::vector<int>{ 1, 2 }), target[0].vector.value()); // NOLINT(bugprone-unchecked-optional-access) - The test checks has_value() above.
	ASSERT_TRUE(target[0].object.has_value());
	EXPECT_EQ(TestPointClass(3, 4), target[0].object.value()); // NOLINT(bugprone-unchecked-optional-access) - The test checks has_value() above.
}

namespace CustomNullableJsonTest
{
	struct TestNullableString
	{
		std::optional<std::string> value;

		explicit operator bool() const noexcept { return value.has_value(); }
		std::string& operator*() noexcept { return *value; } // NOLINT(bugprone-unchecked-optional-access) - The caller checked the value.
		const std::string& operator*() const noexcept { return *value; } // NOLINT(bugprone-unchecked-optional-access) - The caller checked the value.
	};

	template <class TArchive, class TKey>
	static BitSerializer::SerializationResult Serialize(TArchive& archive, TKey&& key, TestNullableString& value)
	{
		if constexpr (TArchive::IsLoading())
		{
			std::string temp;
			const auto result = BitSerializer::Serialize(archive, std::forward<TKey>(key), temp);
			if (result == BitSerializer::SerializationResult::Value) {
				value.value = std::move(temp);
				return result;
			}
			value.value.reset();
			return result;
		}
		else
		{
			return BitSerializer::Serialize(archive, std::forward<TKey>(key), *value);
		}
	}

	class TestClassWithNullable
	{
	public:
		template <class TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("value", BitSerializer::OmitIfNull(value),
				BitSerializer::Validate::MinSize(2));
		}

		TestNullableString value;
	};
}

TEST(JsonArchive, SerializeCustomNullableWithValidator)
{
	using CustomNullableJsonTest::TestClassWithNullable;

	// An empty value is omitted and is not validated
	{
		TestClassWithNullable source[1];
		const auto output = BitSerializer::SaveObject<JsonArchive>(source);
		EXPECT_EQ("[{}]", output);

		TestClassWithNullable target[1];
		target[0].value.value = "filled";
		EXPECT_NO_THROW(BitSerializer::LoadObject<JsonArchive>(target, output));
		EXPECT_FALSE(target[0].value.value.has_value());
	}

	// An invalid value produces a validation error
	{
		TestClassWithNullable source[1];
		source[0].value.value = "x";
		const auto output = BitSerializer::SaveObject<JsonArchive>(source);
		EXPECT_EQ(R"([{"value":"x"}])", output);

		TestClassWithNullable target[1];
		const auto ex = GTestExpectException<BitSerializer::ValidationException>([&] {
			BitSerializer::LoadObject<JsonArchive>(target, output);
		});
		EXPECT_EQ(BitSerializer::SerializationErrorCode::FailedValidation, ex.GetErrorCode());
	}

	// A valid value passes validation and is loaded
	{
		TestClassWithNullable source[1];
		source[0].value.value = "xy";
		const auto output = BitSerializer::SaveObject<JsonArchive>(source);

		TestClassWithNullable target[1];
		BitSerializer::LoadObject<JsonArchive>(target, output);
		ASSERT_TRUE(target[0].value.value.has_value());
		EXPECT_EQ("xy", target[0].value.value.value()); // NOLINT(bugprone-unchecked-optional-access) - The test checks has_value() above.
	}
}

TEST(JsonArchive, SerializeNullableFieldsRoundTrip)
{
	TestOmitIfNullRoundTrip<JsonArchive>();
}

TEST(JsonArchive, ValidateNullableFields)
{
	TestOmitIfNullWithNumberValidator<JsonArchive>();
	TestOmitIfNullWithStringValidator<JsonArchive>();
}

TEST(JsonArchive, ShouldNotOmitNullableArrayElements)
{
	TestOptionalArrayElementsAreNotNullOmitted<JsonArchive>();
}

//-----------------------------------------------------------------------------
// Tests of serialization statuses
//-----------------------------------------------------------------------------
TEST(JsonArchive, ShouldReturnSerializationStatuses)
{
	using BitSerializer::SerializationResult;

	const std::string json = R"({"a": null, "arr": [1, 2], "next": 5})";
	const auto run = [](auto& input)
	{
		BitSerializer::SerializationOptions options;
		options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;
		BitSerializer::SerializationContext context(options);
		JsonArchive::input_archive_type archive(input, context);
		auto scope = archive.OpenObjectScope(0);
		ASSERT_EQ(SerializationResult::Value, scope.GetResult());

		int value = 7;
		EXPECT_EQ(SerializationResult::Null, scope.SerializeValue("a", value));
		EXPECT_EQ(7, value);
		EXPECT_EQ(SerializationResult::Absent, scope.SerializeValue("missing", value));
		EXPECT_EQ(SerializationResult::Mismatch, scope.SerializeValue("arr", value));
		EXPECT_EQ(7, value);
		EXPECT_EQ(SerializationResult::Value, scope.SerializeValue("next", value));
		EXPECT_EQ(5, value);
	};

	run(json);
	std::istringstream stream(json);
	run(stream);
}

TEST(JsonArchive, ShouldReturnStatusFromNestedScopeOpen)
{
	using BitSerializer::SerializationResult;

	const std::string json = R"({"nullField": null, "number": 5, "object": {"x": 1}, "array": [1]})";
	const auto run = [](auto& input)
	{
		BitSerializer::SerializationOptions options;
		options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;
		BitSerializer::SerializationContext context(options);
		JsonArchive::input_archive_type archive(input, context);
		auto scope = archive.OpenObjectScope(0);
		ASSERT_EQ(SerializationResult::Value, scope.GetResult());

		auto missingScope = scope.OpenObjectScope("missing", 0);
		EXPECT_FALSE(missingScope.IsOpened());
		EXPECT_EQ(SerializationResult::Absent, missingScope.GetResult());

		auto nullScope = scope.OpenObjectScope("nullField", 0);
		EXPECT_FALSE(nullScope.IsOpened());
		EXPECT_EQ(SerializationResult::Null, nullScope.GetResult());

		auto mismatchScope = scope.OpenObjectScope("number", 0);
		EXPECT_FALSE(mismatchScope.IsOpened());
		EXPECT_EQ(SerializationResult::Mismatch, mismatchScope.GetResult());

		{
			auto objectScope = scope.OpenObjectScope("object", 0);
			EXPECT_TRUE(objectScope.IsOpened());
			EXPECT_EQ(SerializationResult::Value, objectScope.GetResult());
		}
		{
			auto arrayScope = scope.OpenArrayScope("array", 0);
			EXPECT_TRUE(arrayScope.IsOpened());
			EXPECT_EQ(SerializationResult::Value, arrayScope.GetResult());
		}
	};

	run(json);
	std::istringstream stream(json);
	run(stream);
}

TEST(JsonArchive, ShouldReturnRootStatuses)
{
	using BitSerializer::SerializationResult;

	const auto runSerialize = [](auto& input, SerializationResult expected)
	{
		BitSerializer::SerializationOptions options;
		options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;
		BitSerializer::SerializationContext context(options);
		JsonArchive::input_archive_type archive(input, context);
		std::string value = "old";
		EXPECT_EQ(expected, archive.SerializeValue(value));
		EXPECT_EQ("old", value);
	};
	const std::string nullJson = "null";
	runSerialize(nullJson, SerializationResult::Null);
	std::istringstream nullStream(nullJson);
	runSerialize(nullStream, SerializationResult::Null);
	const std::string numberJson = "5";
	runSerialize(numberJson, SerializationResult::Mismatch);

	{
		BitSerializer::SerializationOptions options;
		BitSerializer::SerializationContext context(options);
		JsonArchive::input_archive_type archive(nullJson, context);
		std::nullptr_t value = nullptr;
		EXPECT_EQ(SerializationResult::Value, archive.SerializeValue(value));
	}

	const auto expectNullScope = [&nullJson](auto openScope)
	{
		BitSerializer::SerializationOptions options;
		options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;
		BitSerializer::SerializationContext context(options);
		JsonArchive::input_archive_type archive(nullJson, context);
		auto scope = openScope(archive);
		EXPECT_FALSE(scope.IsOpened());
		EXPECT_EQ(SerializationResult::Null, scope.GetResult());
	};
	expectNullScope([](auto& archive) { return archive.OpenObjectScope(0); });
	expectNullScope([](auto& archive) { return archive.OpenArrayScope(0); });
}

TEST(JsonArchive, ShouldApplyReadPolicyAndKeepRawStatuses)
{
	using BitSerializer::SerializationResult;

	const auto runSkipMismatch = [](auto& input)
	{
		BitSerializer::SerializationOptions options;
		options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;
		BitSerializer::SerializationContext context(options);
		JsonArchive::input_archive_type archive(input, context);
		int value = 7;
		EXPECT_EQ(SerializationResult::Mismatch, archive.SerializeValue(value));
		EXPECT_EQ(7, value);
		EXPECT_NO_THROW(archive.Finalize());
	};
	const std::string mismatchJson = R"("text")";
	runSkipMismatch(mismatchJson);
	std::istringstream mismatchStream(mismatchJson);
	runSkipMismatch(mismatchStream);

	const auto runSkipOverflow = [](auto& input)
	{
		BitSerializer::SerializationOptions options;
		options.overflowNumberPolicy = BitSerializer::OverflowNumberPolicy::Skip;
		BitSerializer::SerializationContext context(options);
		JsonArchive::input_archive_type archive(input, context);
		int32_t value = 7;
		EXPECT_EQ(SerializationResult::Overflow, archive.SerializeValue(value));
		EXPECT_EQ(7, value);
		EXPECT_NO_THROW(archive.Finalize());
	};
	const std::string overflowJson = "2147483648";
	runSkipOverflow(overflowJson);
	std::istringstream overflowStream(overflowJson);
	runSkipOverflow(overflowStream);

	const auto runThrow = [](auto& input, BitSerializer::SerializationErrorCode expectedCode, const char* expectedMessage)
	{
		BitSerializer::SerializationOptions options;
		BitSerializer::SerializationContext context(options);
		JsonArchive::input_archive_type archive(input, context);
		int32_t value = 7;
		const BitSerializer::SerializationException ex = GTestExpectException<BitSerializer::SerializationException>([&] {
			(void)archive.SerializeValue(value);
		});
		EXPECT_EQ(expectedCode, ex.GetErrorCode());
		EXPECT_STREQ(expectedMessage, ex.what());
		EXPECT_EQ(7, value);
	};
	const auto runThrowForBothInputs = [&runThrow](const char* json, BitSerializer::SerializationErrorCode expectedCode, const char* expectedMessage)
	{
		const std::string inputJson = json;
		runThrow(inputJson, expectedCode, expectedMessage);
		std::istringstream inputStream(inputJson);
		runThrow(inputStream, expectedCode, expectedMessage);
	};
	runThrowForBothInputs(R"("text")", BitSerializer::SerializationErrorCode::MismatchedTypes,
		"Mismatched types: The type of target field does not match the value being loaded");
	runThrowForBothInputs("2147483648", BitSerializer::SerializationErrorCode::Overflow,
		"Overflow: The target field range is insufficient for the value being loaded");
}

//-----------------------------------------------------------------------------
// Tests of `std::variant` (wire-format shape tests; logic covered in "unit_tests/std_types_tests")
//-----------------------------------------------------------------------------
BITSERIALIZER_REGISTER_TYPE(int, "Int")
BITSERIALIZER_REGISTER_TYPE(std::string, "String")
BITSERIALIZER_REGISTER_TYPE(std::vector<int>, "IntVector")
BITSERIALIZER_REGISTER_TYPE(TestClassWithSubType<int>, "TestClassWithSubTypeInt")
BITSERIALIZER_REGISTER_TYPE(std::monostate, "Monostate")

TEST(JsonArchive, SerializeVariantAsDiscriminatedProducesFlattenedObject)
{
	using VariantType = std::variant<TestPointClass, TestClassWithSubType<int>>;
	VariantType testValue(TestPointClass(5, 8));

	// The discriminated representation flattens the type name next to the object fields
	// (OpenAPI `discriminator` style), instead of nesting them under a "value" key.
	const auto jsonResult = BitSerializer::SaveObject<JsonArchive>(BitSerializer::VariantAsDiscriminated(testValue));
	EXPECT_EQ(jsonResult, R"({"type":"TestPointClass","x":5,"y":8})");
}

TEST(JsonArchive, SerializeVariantAsNamedWithCustomFieldNames)
{
	using VariantType = std::variant<TestPointClass, TestClassWithSubType<int>>;
	VariantType testValue(TestPointClass(5, 8));

	const auto jsonResult = BitSerializer::SaveObject<JsonArchive>(BitSerializer::VariantAsNamed(testValue, "kind", "payload"));
	EXPECT_EQ(jsonResult, R"({"kind":"TestPointClass","payload":{"x":5,"y":8}})");
}

TEST(JsonArchive, SerializeVariantWithDefaultNamedModeProducesNamedObject)
{
	using VariantType = std::variant<int, std::string, TestPointClass, std::vector<int>>;
	VariantType testValue(TestPointClass(5, 8));

	BitSerializer::SerializationOptions options;
	options.variantOptions.mode = BitSerializer::VariantSerializationMode::Named;
	std::string jsonResult;
	BitSerializer::SaveObject<JsonArchive>(testValue, jsonResult, options);
	EXPECT_EQ(jsonResult, R"({"type":"TestPointClass","value":{"x":5,"y":8}})");
}

TEST(JsonArchive, SerializeVariantWithMonostateProducesNull)
{
	using VariantType = std::variant<std::monostate, int, std::string>;
	VariantType testValue(std::monostate{});

	EXPECT_EQ(BitSerializer::SaveObject<JsonArchive>(testValue), R"({"index":0,"value":null})");
	EXPECT_EQ(BitSerializer::SaveObject<JsonArchive>(BitSerializer::VariantAsNamed(testValue)), R"({"type":"Monostate","value":null})");
}

TEST(JsonArchive, SerializeVariantAsDiscriminatedWithMonostateProducesOnlyDiscriminator)
{
	using VariantType = std::variant<std::monostate, TestPointClass, TestClassWithSubType<int>>;
	VariantType testValue(std::monostate{});

	EXPECT_EQ(BitSerializer::SaveObject<JsonArchive>(BitSerializer::VariantAsDiscriminated(testValue)), R"({"type":"Monostate"})");
}

//-----------------------------------------------------------------------------
// Smoke tests of STD types serialization (more detailed tests in "unit_tests/std_types_tests")
//-----------------------------------------------------------------------------
TEST(JsonArchive, SerializeStdTypes)
{
	TestSerializeType<JsonArchive, std::atomic_int>();
	TestSerializeType<JsonArchive, std::pair<std::string, int>>();
	TestSerializeType<JsonArchive, std::tuple<std::string, int, float, bool>>();
	TestSerializeType<JsonArchive, TestClassWithSubType<std::variant<int, std::string, TestPointClass, std::vector<int>>>>();

	TestSerializeType<JsonArchive>(std::make_unique<std::string>("test"));
	TestSerializeType<JsonArchive>(std::make_shared<std::string>("test"));

	TestSerializeType<JsonArchive>(std::filesystem::temp_directory_path());

	TestSerializeType<JsonArchive, std::chrono::system_clock::time_point>();
	TestSerializeType<JsonArchive, std::chrono::seconds>();
}

//-----------------------------------------------------------------------------
// Smoke tests of serialization for custom string-like types
// (declared via BITSERIALIZER_DECLARE_STRING_TYPE)
//-----------------------------------------------------------------------------
TEST(JsonArchive, SerializeStringLikeTypes)
{
	TestSerializeType<JsonArchive>(TestStringLikeType("Custom string"));
	TestSerializeType<JsonArchive>(TestStdStringLikeType("Custom std string"));
	TestSerializeType<JsonArchive>(TestWStringLikeType(L"Custom wide string"));

	TestSerializeArray<JsonArchive, TestStringLikeType>();
}

#pragma warning(pop)
