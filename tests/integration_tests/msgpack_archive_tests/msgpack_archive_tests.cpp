/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include "testing_tools/common_test_methods.h"
#include "testing_tools/string_like_test_types.h"
#include "testing_tools/common_json_test_methods.h"
#include "bitserializer/msgpack_archive.h"

#include <sstream>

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
#include "testing_tools/auto_fixture/bin_timestamp.h"

using namespace BitSerializer;
using BitSerializer::MsgPack::MsgPackArchive;

BITSERIALIZER_REGISTER_TYPE(std::monostate, "Monostate")

//-----------------------------------------------------------------------------
// Tests of serialization for fundamental types (at root scope of archive)
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, SerializeBoolean)
{
	TestSerializeType<MsgPackArchive, bool>(false);
	TestSerializeType<MsgPackArchive, bool>(true);
}

TEST(MsgPackArchive, SerializeFixedIntegers)
{
	TestSerializeType<MsgPackArchive, uint8_t>(std::numeric_limits<uint8_t>::min());
	TestSerializeType<MsgPackArchive, uint8_t>(0);
	TestSerializeType<MsgPackArchive, uint8_t>(127);
	TestSerializeType<MsgPackArchive, uint8_t>(std::numeric_limits<uint8_t>::max());

	TestSerializeType<MsgPackArchive, int8_t>(std::numeric_limits<int8_t>::min());
	TestSerializeType<MsgPackArchive, int8_t>(-32);
	TestSerializeType<MsgPackArchive, int8_t>(32);
	TestSerializeType<MsgPackArchive, int8_t>(std::numeric_limits<int8_t>::max());

	TestSerializeType<MsgPackArchive, int64_t>(std::numeric_limits<int64_t>::min());
	TestSerializeType<MsgPackArchive, uint64_t>(std::numeric_limits<uint64_t>::max());
}

TEST(MsgPackArchive, SerializePlatformDependentIntegers)
{
	TestSerializeType<MsgPackArchive, char>(std::numeric_limits<char>::max());

	TestSerializeType<MsgPackArchive, short>(std::numeric_limits<short>::min());
	TestSerializeType<MsgPackArchive, unsigned short>(std::numeric_limits<unsigned short>::max());

	TestSerializeType<MsgPackArchive, long>(std::numeric_limits<long>::min());
	TestSerializeType<MsgPackArchive, unsigned long>(std::numeric_limits<unsigned long>::max());

	TestSerializeType<MsgPackArchive, long long>(std::numeric_limits<long long>::min());
	TestSerializeType<MsgPackArchive, unsigned long long>(std::numeric_limits<unsigned long long>::max());
}

TEST(MsgPackArchive, SerializeFloat)
{
	TestSerializeType<MsgPackArchive, float>(0.f);
	TestSerializeType<MsgPackArchive, float>(3.141592654f);
	TestSerializeType<MsgPackArchive, float>(-3.141592654f);
}

TEST(MsgPackArchive, SerializeDouble)
{
	TestSerializeType<MsgPackArchive, double>(std::numeric_limits<double>::min());
	TestSerializeType<MsgPackArchive, double>(std::numeric_limits<double>::max());
}

TEST(MsgPackArchive, SerializeSpecialNumbers)
{
	if constexpr (std::numeric_limits<double>::has_infinity)
	{
		TestSerializeType<MsgPackArchive, float>(std::numeric_limits<float>::infinity());
		TestSerializeType<MsgPackArchive, double>(-std::numeric_limits<double>::infinity());
	}

	if constexpr (std::numeric_limits<double>::has_quiet_NaN)
	{
		TestSerializeType<MsgPackArchive, float>(std::numeric_limits<float>::quiet_NaN());
		TestSerializeType<MsgPackArchive, double>(-std::numeric_limits<double>::quiet_NaN());
	}
}

TEST(MsgPackArchive, ShouldAllowToLoadBooleanFromInteger)
{
	bool actual = false;
	BitSerializer::LoadObject<MsgPackArchive>(actual, std::string({'\xC3'}));
	EXPECT_EQ(true, actual);
}

TEST(MsgPackArchive, SerializeNullptr)
{
	TestSerializeType<MsgPackArchive, std::nullptr_t>(nullptr);
}

//-----------------------------------------------------------------------------
// Tests of serialization any of std::string (at root scope of archive)
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, SerializeAnsiSting)
{
	TestSerializeType<MsgPackArchive, std::string>("Test ANSI string");
}

TEST(MsgPackArchive, SerializeUtf8Sting)
{
	TestSerializeType<MsgPackArchive, std::string>(UTF8("Test UTF8 string - Привет мир!"));
}

TEST(MsgPackArchive, SerializeUnicodeString)
{
	TestSerializeType<MsgPackArchive, std::wstring>(L"Test wide string - Привет мир!");
	TestSerializeType<MsgPackArchive, std::u16string>(u"Test UTF-16 string - Привет мир!");
	TestSerializeType<MsgPackArchive, std::u32string>(U"Test UTF-32 string - Привет мир!");
}

//-----------------------------------------------------------------------------
// Tests of serialization for enum
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, SerializeEnum)
{
	TestSerializeType<MsgPackArchive, TestEnum>(TestEnum::Two);
}

//-----------------------------------------------------------------------------
// Tests of serialization for timestamps
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, SerializeCTime)
{
	// Arrange
	time_t time = 102030;
	TimeRef timeRef(time);

	time_t actualTime = 0;
	TimeRef actualTimeRef(actualTime);

	std::string outputData;

	// Act
	BitSerializer::SaveObject<MsgPackArchive>(timeRef, outputData);
	BitSerializer::LoadObject<MsgPackArchive>(actualTimeRef, outputData);

	// Assert
	EXPECT_EQ(time, actualTime);
}

TEST(MsgPackArchive, SerializeTimestamp32)
{
	auto seconds = std::chrono::duration<uint32_t>::max();
	TestSerializeType<MsgPackArchive>(seconds);
}

TEST(MsgPackArchive, SerializeTimestamp64)
{
	auto seconds = std::chrono::duration<int64_t>::max();
	TestSerializeType<MsgPackArchive>(seconds);
}

TEST(MsgPackArchive, SerializeTimestamp96)
{
	auto ns = std::chrono::nanoseconds::max();
	TestSerializeType<MsgPackArchive>(ns);
}

TEST(MsgPackArchive, SerializeTimestamp32AsClassMember)
{
	TestClassWithSubType<std::chrono::duration<uint32_t>> testEntity;
	TestSerializeType<MsgPackArchive>(testEntity);
}

TEST(MsgPackArchive, SerializeTimestamp64AsClassMember)
{
	TestClassWithSubType<std::chrono::duration<int64_t>> testEntity;
	TestSerializeType<MsgPackArchive>(testEntity);
}

TEST(MsgPackArchive, SerializeTimestamp96AsClassMember)
{
	TestClassWithSubType<std::chrono::nanoseconds> testEntity;
	TestSerializeType<MsgPackArchive>(testEntity);
}

//-----------------------------------------------------------------------------
// Tests of serialization for c-arrays (at root scope of archive)
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, SerializeArrayOfBooleans)
{
	TestSerializeArray<MsgPackArchive, bool>();
}

TEST(MsgPackArchive, SerializeArrayOfChars)
{
	TestSerializeArray<MsgPackArchive, char>();
	TestSerializeArray<MsgPackArchive, unsigned char>();
}

TEST(MsgPackArchive, SerializeArrayOfIntegers)
{
	TestSerializeArray<MsgPackArchive, uint16_t>();
	TestSerializeArray<MsgPackArchive, int64_t>();

	// Test serialize platform dependent types
	TestSerializeArray<MsgPackArchive, long>();
	TestSerializeArray<MsgPackArchive, size_t>();
}

TEST(MsgPackArchive, SerializeArrayOfFloats)
{
	TestSerializeArray<MsgPackArchive, float>();
	TestSerializeArray<MsgPackArchive, double>();
}

TEST(MsgPackArchive, SerializeArrayWithSpecialNumbersToStream)
{
	if constexpr (std::numeric_limits<double>::has_infinity)
	{
		TestClassWithSubTypes<float> testArray1[3] = { 1.0f, std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity() };
		TestSerializeArrayToStream<MsgPackArchive>(testArray1);

		TestClassWithSubTypes<double> testArray2[3] = { 1.0, std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity() };
		TestSerializeArrayToStream<MsgPackArchive>(testArray2);
	}

	if constexpr (std::numeric_limits<double>::has_quiet_NaN)
	{
		TestClassWithSubTypes<float> testArray1[3] = { 1.0f, std::numeric_limits<float>::quiet_NaN(), 2.0f };
		TestSerializeArrayToStream<MsgPackArchive>(testArray1);

		TestClassWithSubTypes<double> testArray2[3] = { 1.0, std::numeric_limits<double>::quiet_NaN(), 2.0 };
		TestSerializeArrayToStream<MsgPackArchive>(testArray2);
	}
}

TEST(MsgPackArchive, SerializeArrayOfNullptrs)
{
	TestSerializeArray<MsgPackArchive, std::nullptr_t>();
}

TEST(MsgPackArchive, SerializeArrayOfStrings)
{
	TestSerializeArray<MsgPackArchive, std::string>();
}

TEST(MsgPackArchive, SerializeArrayOfUnicodeStrings)
{
	TestSerializeArray<MsgPackArchive, std::wstring>();
	TestSerializeArray<MsgPackArchive, std::u16string>();
	TestSerializeArray<MsgPackArchive, std::u32string>();
}

TEST(MsgPackArchive, SerializeArrayOfClasses)
{
	TestSerializeArray<MsgPackArchive, TestPointClass>();
}

TEST(MsgPackArchive, SerializeTwoDimensionalArray)
{
	TestSerializeTwoDimensionalArray<MsgPackArchive, int32_t>();
}

//-----------------------------------------------------------------------------
// Tests of serialization for classes
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, SerializeClassWithMemberBoolean)
{
	TestSerializeType<MsgPackArchive>(TestClassWithSubTypes<bool>(false));
	TestSerializeType<MsgPackArchive>(TestClassWithSubTypes<bool>(true));
}

TEST(MsgPackArchive, SerializeClassWithMemberInteger)
{
	TestSerializeType<MsgPackArchive>(BuildFixture<TestClassWithSubTypes<int8_t, uint8_t, int64_t, uint64_t, size_t>>());
	TestSerializeType<MsgPackArchive>(TestClassWithSubTypes(std::numeric_limits<int64_t>::min(), std::numeric_limits<uint64_t>::max()));
}

TEST(MsgPackArchive, SerializeClassWithMemberFloat)
{
	TestSerializeType<MsgPackArchive>(TestClassWithSubTypes(-3.141592654f, 0.0f, -3.141592654f));
}

TEST(MsgPackArchive, SerializeClassWithMemberDouble)
{
	TestSerializeType<MsgPackArchive>(TestClassWithSubTypes(std::numeric_limits<double>::min(), 0.0, std::numeric_limits<double>::max()));
}

TEST(MsgPackArchive, SerializeClassWithSpecialNumbers)
{
	if constexpr (std::numeric_limits<double>::has_infinity)
	{
		TestSerializeType<MsgPackArchive>(TestClassWithSubType(std::numeric_limits<float>::infinity()));
		TestSerializeType<MsgPackArchive>(TestClassWithSubType(-std::numeric_limits<double>::infinity()));
	}

	if constexpr (std::numeric_limits<double>::has_quiet_NaN)
	{
		TestSerializeType<MsgPackArchive>(TestClassWithSubType(std::numeric_limits<float>::quiet_NaN()));
		TestSerializeType<MsgPackArchive>(TestClassWithSubType(-std::numeric_limits<double>::quiet_NaN()));
	}
}

TEST(MsgPackArchive, SerializeClassWithMemberNullptr)
{
	TestSerializeType<MsgPackArchive>(BuildFixture<TestClassWithSubTypes<std::nullptr_t>>());
}

TEST(MsgPackArchive, SerializeClassWithMemberString)
{
	TestSerializeType<MsgPackArchive>(BuildFixture<TestClassWithSubTypes<std::string, std::wstring, std::u16string, std::u32string>>());
}

TEST(MsgPackArchive, SerializeClassWithExternalSerializeFunction)
{
	TestSerializeType<MsgPackArchive, TestClassWithExternalSerialization>();
}

TEST(MsgPackArchive, SerializeClassHierarchy)
{
	TestSerializeType<MsgPackArchive, TestClassWithInheritance<TestPointClass>>();
	TestSerializeType<MsgPackArchive, TestClassWithInheritance<TestClassWithExternalSerialization>>();
}

TEST(MsgPackArchive, SerializeClassWithSubClass)
{
	using TestClassType = TestClassWithSubTypes<TestClassWithSubTypes<int64_t>>;
	TestSerializeType<MsgPackArchive>(BuildFixture<TestClassType>());
}

TEST(MsgPackArchive, SerializeClassWithSubArray)
{
	TestSerializeType<MsgPackArchive>(BuildFixture<TestClassWithSubArray<int64_t>>());
}

TEST(MsgPackArchive, SerializeClassWithSubArrayOfClasses)
{
	TestSerializeType<MsgPackArchive>(BuildFixture<TestClassWithSubArray<TestPointClass>>());
}

TEST(MsgPackArchive, SerializeClassWithSubTwoDimArray)
{
	TestSerializeType<MsgPackArchive>(BuildFixture<TestClassWithSubTwoDimArray<int32_t>>());
}

TEST(MsgPackArchive, ShouldVisitKeysInObjectScopeWhenReadValues)
{
	TestVisitKeysInObjectScope<MsgPackArchive>();
}

TEST(MsgPackArchive, ShouldVisitKeysInObjectScopeWhenSkipValues)
{
	TestVisitKeysInObjectScope<MsgPackArchive>(true);
}

TEST(MsgPackArchive, SerializeClassInReverseOrder)
{
	auto fixture = BuildFixture<TestClassWithReverseLoad<int, bool, float, std::string>>();
	TestSerializeType<MsgPackArchive>(fixture);
}

TEST(MsgPackArchive, SerializeClassInReverseOrderWithSubArray)
{
	auto fixture = BuildFixture<TestClassWithReverseLoad<int, bool, std::array<uint64_t, 5>, std::string>>();
	TestSerializeType<MsgPackArchive>(fixture);
}

TEST(MsgPackArchive, SerializeClassInReverseOrderWithSubObject)
{
	auto fixture = BuildFixture<TestClassWithReverseLoad<int, bool, TestPointClass, std::string>>();
	TestSerializeType<MsgPackArchive>(fixture);
}

TEST(MsgPackArchive, SerializeClassWithSkippingFields)
{
	TestClassWithVersioning arrayOfObjects[3];
	BuildFixture(arrayOfObjects);
	TestSerializeType<MsgPackArchive>(arrayOfObjects);
}

//-----------------------------------------------------------------------------
// Tests of serialization for classes with non-string keys (MsgPack feature)
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, SerializeClassWithIntAsKey)
{
	TestSerializeType<MsgPackArchive>(BuildFixture<TestClassWithCustomKeyType<int8_t>>());
	TestSerializeType<MsgPackArchive>(BuildFixture<TestClassWithCustomKeyType<int16_t>>());
	TestSerializeType<MsgPackArchive>(BuildFixture<TestClassWithCustomKeyType<int32_t>>());
	TestSerializeType<MsgPackArchive>(BuildFixture<TestClassWithCustomKeyType<int64_t>>());
}

TEST(MsgPackArchive, SerializeClassWithUIntAsKey)
{
	TestSerializeType<MsgPackArchive>(BuildFixture<TestClassWithCustomKeyType<uint8_t>>());
	TestSerializeType<MsgPackArchive>(BuildFixture<TestClassWithCustomKeyType<uint16_t>>());
	TestSerializeType<MsgPackArchive>(BuildFixture<TestClassWithCustomKeyType<uint32_t>>());
	TestSerializeType<MsgPackArchive>(BuildFixture<TestClassWithCustomKeyType<uint64_t>>());
}

TEST(MsgPackArchive, SerializeClassWithFloatAsKey)
{
	TestSerializeType<MsgPackArchive>(BuildFixture<TestClassWithCustomKeyType<float>>());
	TestSerializeType<MsgPackArchive>(BuildFixture<TestClassWithCustomKeyType<double>>());
}

TEST(MsgPackArchive, SerializeClassWithTimestampAsKey)
{
	TestSerializeType<MsgPackArchive>(BuildFixture<TestClassWithCustomKeyType<Detail::BinTimestamp>>());
}

//-----------------------------------------------------------------------------
// Test paths in archive
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, ShouldReturnPathInObjectScopeWhenLoading)
{
	TestGetPathInJsonObjectScopeWhenLoading<MsgPackArchive>();
	TestGetPathEscapesKeysInObjectScope<MsgPackArchive>();
}

TEST(MsgPackArchive, ShouldUseZeroBasedIndicesInValidationPathInsideArray)
{
	TestValidationPathInNestedArray<MsgPackArchive>();
}

TEST(MsgPackArchive, ShouldReturnPathInArrayScopeWhenLoading)
{
	TestGetPathInJsonArrayScopeWhenLoading<MsgPackArchive>();
}

TEST(MsgPackArchive, ShouldReturnPathInRootArrayScopeWhenLoading)
{
	TestGetPathInRootArrayScopeWhenLoading<MsgPackArchive>();
}

namespace
{
	struct MsgPackNestedKeySource
	{
		struct Nested
		{
			int Value = 1;

			template <typename TArchive>
			void Serialize(TArchive& archive)
			{
				archive << BitSerializer::KeyValue("other", Value);
			}
		} Inner;

		template <typename TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("a/b", Inner);
		}
	};

	struct MsgPackNestedKeyTarget
	{
		struct Nested
		{
			int Value = 0;

			template <typename TArchive>
			void Serialize(TArchive& archive)
			{
				archive << BitSerializer::KeyValue("c~d", Value, BitSerializer::Validate::Required());
			}
		} Inner;

		template <typename TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("a/b", Inner);
		}
	};

	struct MsgPackArrayNestedKeySource
	{
		struct Nested
		{
			int Value = 1;

			template <typename TArchive>
			void Serialize(TArchive& archive)
			{
				archive << BitSerializer::KeyValue("other", Value);
			}
		};

		std::vector<Nested> Items;

		template <typename TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("a/b", Items);
		}
	};

	struct MsgPackArrayNestedKeyTarget
	{
		struct Nested
		{
			int Value = 0;

			template <typename TArchive>
			void Serialize(TArchive& archive)
			{
				archive << BitSerializer::KeyValue("c~d", Value, BitSerializer::Validate::Required());
			}
		};

		std::vector<Nested> Items;

		template <typename TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("a/b", Items);
		}
	};
}

TEST(MsgPackArchive, ShouldEscapeNestedKeysInValidationPathFromStream)
{
	MsgPackNestedKeySource source;
	std::stringstream stream;
	BitSerializer::SaveObject<MsgPackArchive>(source, stream);
	stream.seekg(0);

	MsgPackNestedKeyTarget target;
	const auto ex = GTestExpectException<BitSerializer::ValidationException>([&] {
		BitSerializer::LoadObject<MsgPackArchive>(target, stream);
	});
	const auto& validationErrors = ex.GetValidationErrors();
	ASSERT_EQ(1U, validationErrors.size());
	EXPECT_NE(validationErrors.cend(), validationErrors.find("/a~1b/c~0d"));
}

TEST(MsgPackArchive, ShouldKeepNestedKeysInValidationPathThroughArrayFromStream)
{
	MsgPackArrayNestedKeySource source;
	source.Items.emplace_back();
	std::stringstream stream;
	BitSerializer::SaveObject<MsgPackArchive>(source, stream);
	stream.seekg(0);

	MsgPackArrayNestedKeyTarget target;
	const auto ex = GTestExpectException<BitSerializer::ValidationException>([&] {
		BitSerializer::LoadObject<MsgPackArchive>(target, stream);
	});
	const auto& validationErrors = ex.GetValidationErrors();
	ASSERT_EQ(1U, validationErrors.size());
	const std::string& path = validationErrors.cbegin()->first;
	EXPECT_EQ(0U, path.rfind("/a~1b/", 0));
	constexpr std::string_view expectedSuffix = "/c~0d";
	ASSERT_GE(path.size(), expectedSuffix.size());
	EXPECT_EQ(expectedSuffix, std::string_view(path).substr(path.size() - expectedSuffix.size()));
}

//-----------------------------------------------------------------------------
// Native `std::string_view` keys (passed through without conversion to key_type)
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, SerializeWithStringViewKey)
{
	[[maybe_unused]] constexpr std::string_view key = "TestValue";
	static_assert(std::is_same_v<decltype(BitSerializer::Detail::ToArchiveKey<MsgPackArchive>(key)), const std::string_view&>);

	TestSerializeType<MsgPackArchive, TestClassWithStringViewKey<int>>();
	TestSerializeType<MsgPackArchive, TestClassWithStringViewKey<std::string>>();
}

//-----------------------------------------------------------------------------
// Tests streams / files
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, SerializeClassToStream) {
	TestSerializeClassToStream<MsgPackArchive>(BuildFixture<TestPointClass>());
}

TEST(MsgPackArchive, SaveObjectWithExplicitOutputStreamType) {
	TestSaveObjectWithExplicitOutputStream<MsgPackArchive>(BuildFixture<TestPointClass>());
}

TEST(MsgPackArchive, SerializeArrayOfClassesToStream)
{
	TestClassWithSubTypes<short, int, long, size_t, double, std::string> testArray[3];
	BuildFixture(testArray);
	TestSerializeArrayToStream<MsgPackArchive>(testArray);
}

TEST(MsgPackArchive, SerializeToFile) {
	TestSerializeArrayToFile<MsgPackArchive>();
	TestSerializeArrayToFile<MsgPackArchive>(true);
}

TEST(MsgPackArchive, SerializeToFileThrowExceptionWhenAlreadyExists) {
	TestThrowExceptionWhenFileAlreadyExists<MsgPackArchive>();
}

//-----------------------------------------------------------------------------
// Tests of errors handling
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, ThrowExceptionWhenUnexpectedEnd)
{
	try
	{
		int testInt = 0;
		BitSerializer::LoadObject<MsgPackArchive>(testInt, "\xD1\x80");
		EXPECT_FALSE(true);
	}
	catch (const ParsingException& ex)
	{
		EXPECT_EQ(1U, ex.offset);
	}
	catch (const std::exception&)
	{
		EXPECT_FALSE(true);
	}
}

TEST(MsgPackArchive, ThrowExceptionWhenUnexpectedEndInObject)
{
	try
	{
		TestPointClass point;
		BitSerializer::LoadObject<MsgPackArchive>(point, "\x82\xA1\x78\x29\xA1");
		EXPECT_FALSE(true);
	}
	catch (const ParsingException& ex)
	{
		EXPECT_EQ(5U, ex.offset);
	}
	catch (const std::exception&)
	{
		EXPECT_FALSE(true);
	}
}

TEST(MsgPackArchive, ThrowExceptionWhenUnexpectedEndInArray)
{
	try
	{
		bool testArray[3];
		BitSerializer::LoadObject<MsgPackArchive>(testArray, "\x93\xC3\xC2");
		EXPECT_FALSE(true);
	}
	catch (const ParsingException& ex)
	{
		EXPECT_EQ(3U, ex.offset);
	}
	catch (const std::exception&)
	{
		EXPECT_FALSE(true);
	}
}

TEST(MsgPackArchive, ThrowExceptionWhenNoMoreValuesToRead)
{
	const char* testMsgPack = "\x92"
		"\x82\xA1x\x05\xA1y\x06"
		"\x82\xA1x\x07\xA1y";
	try
	{
		TestPointClass testList[2];
		BitSerializer::LoadObject<MsgPackArchive>(testList, testMsgPack);
		EXPECT_FALSE(true);
	}
	catch (const ParsingException& ex)
	{
		EXPECT_EQ(ex.offset, std::strlen(testMsgPack));
	}
	catch (const std::exception&)
	{
		EXPECT_FALSE(true);
	}
}

TEST(MsgPackArchive, ThrowExceptionWhenObjectKeyHasUnsupportedType)
{
	// Map with a boolean key (only string and numeric keys are supported)
	TestPointClass point;
	EXPECT_THROW(BitSerializer::LoadObject<MsgPackArchive>(point, "\x81\xC3\x01"),
		BitSerializer::ParsingException);
}

TEST(MsgPackArchive, ThrowExceptionWhenArrayDeclaresFewerItemsThanTarget)
{
	int32_t target[3]{};
	EXPECT_THROW(BitSerializer::LoadObject<MsgPackArchive>(target, "\x92\x01\x02"),
		SerializationException);
}

TEST(MsgPackArchive, ThrowExceptionWhenBinaryArrayDeclaresFewerBytesThanTarget)
{
	char target[5]{};
	EXPECT_THROW(BitSerializer::LoadObject<MsgPackArchive>(target, std::string{ '\xC4', '\x03', 'a', 'b', 'c' }),
		SerializationException);
}

TEST(MsgPackArchive, ThrowExceptionWhenWritingMoreBytesThanDeclaredInBinaryScope)
{
	std::string outputData;
	BitSerializer::SerializationOptions options;
	BitSerializer::SerializationContext context(options);
	MsgPackArchive::output_archive_type outputArchive(outputData, context);

	auto binaryScope = outputArchive.OpenBinaryScope(1);
	ASSERT_TRUE(binaryScope.IsOpened());

	char value = 'a';
	ASSERT_EQ(BitSerializer::SerializationResult::Value, binaryScope.SerializeValue(value));
	EXPECT_THROW(binaryScope.SerializeValue(value), SerializationException);
}

//-----------------------------------------------------------------------------
TEST(MsgPackArchive, ThrowValidationExceptionWhenMissedRequiredValue) {
	TestValidationForNamedValues<MsgPackArchive, TestClassForCheckValidation<bool>>();
	TestValidationForNamedValues<MsgPackArchive, TestClassForCheckValidation<int>>();
	TestValidationForNamedValues<MsgPackArchive, TestClassForCheckValidation<double>>();
	TestValidationForNamedValues<MsgPackArchive, TestClassForCheckValidation<std::string>>();
	TestValidationForNamedValues<MsgPackArchive, TestClassForCheckValidation<TestPointClass>>();
	TestValidationForNamedValues<MsgPackArchive, TestClassForCheckValidation<int[3]>>();
}

TEST(MsgPackArchive, ValidateMissingField)
{
	TestValidationStatusesOnMissingField<MsgPackArchive>();
}

TEST(MsgPackArchive, ValidateNullValue)
{
	TestValidationStatusesOnNull<MsgPackArchive>();
}

TEST(MsgPackArchive, FallbackOnSkippedValue)
{
	TestFallbackOnSkippedValue<MsgPackArchive>();
}

//-----------------------------------------------------------------------------
// Test MismatchedTypesPolicy::ThrowError
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, ThrowMismatchedTypesExceptionWhenLoadIntToBoolean) {
	TestMismatchedFieldPolicy<MsgPackArchive, int, bool>(MismatchedTypesPolicy::ThrowError);
	TestMismatchedFieldPolicy<MsgPackArchive, uint32_t, bool>(MismatchedTypesPolicy::ThrowError);
}
TEST(MsgPackArchive, ThrowPolicyForArrayWhenMismatchedLoadStringToBoolean) {
	TestMismatchedFieldPolicy<MsgPackArchive, std::string, bool>(MismatchedTypesPolicy::ThrowError);
}
TEST(MsgPackArchive, ThrowMismatchedTypesExceptionWhenLoadStringToInteger) {
	TestMismatchedFieldPolicy<MsgPackArchive, std::string, int32_t>(MismatchedTypesPolicy::ThrowError);
}
TEST(MsgPackArchive, ThrowMismatchedTypesExceptionWhenLoadStringToFloat) {
	TestMismatchedFieldPolicy<MsgPackArchive, std::string, float>(MismatchedTypesPolicy::ThrowError);
}
TEST(MsgPackArchive, ThrowMismatchedTypesExceptionWhenLoadSignedToUnsigned) {
	TestMismatchedFieldPolicy<MsgPackArchive, int32_t, bool>(MismatchedTypesPolicy::ThrowError);
	TestMismatchedFieldPolicy<MsgPackArchive, int32_t, uint32_t>(MismatchedTypesPolicy::ThrowError);
}

TEST(MsgPackArchive, ThrowMismatchedTypesExceptionWhenLoadNumberToString) {
	TestMismatchedFieldPolicy<MsgPackArchive, int32_t, std::string>(MismatchedTypesPolicy::ThrowError);
}
TEST(MsgPackArchive, ThrowMismatchedTypesExceptionWhenLoadFloatToInteger) {
	TestMismatchedFieldPolicy<MsgPackArchive, float, int>(MismatchedTypesPolicy::ThrowError);
	TestMismatchedFieldPolicy<MsgPackArchive, double, int>(MismatchedTypesPolicy::ThrowError);
}

TEST(MsgPackArchive, ThrowMismatchedTypesExceptionWhenLoadIntegerToArray) {
	TestMismatchedFieldPolicy<MsgPackArchive, int32_t, int32_t[3]>(MismatchedTypesPolicy::ThrowError);
}
TEST(MsgPackArchive, ThrowMismatchedTypesExceptionWhenLoadIntegerToBinArray) {
	TestMismatchedFieldPolicy<MsgPackArchive, int32_t, char[3]>(MismatchedTypesPolicy::ThrowError);
}
TEST(MsgPackArchive, ThrowMismatchedTypesExceptionWhenLoadIntegerToObject) {
	TestMismatchedFieldPolicy<MsgPackArchive, int32_t, TestPointClass>(MismatchedTypesPolicy::ThrowError);
}

TEST(MsgPackArchive, ThrowMismatchedTypesExceptionWhenLoadValueToNull) {
	TestNullTargetPolicy<MsgPackArchive>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

TEST(MsgPackArchive, ThrowMismatchedTypesExceptionWhenLoadArrayOfArrays) {
	TestRootMismatchPolicy<MsgPackArchive, int[2], int[2][3]>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

TEST(MsgPackArchive, ThrowMismatchedTypesExceptionWhenLoadRootMismatch) {
	TestRootMismatchPolicy<MsgPackArchive, int, TestPointClass>(BitSerializer::MismatchedTypesPolicy::ThrowError);
	TestRootMismatchPolicy<MsgPackArchive, int, std::vector<int>>(BitSerializer::MismatchedTypesPolicy::ThrowError);
	TestRootMismatchPolicy<MsgPackArchive, int, std::string>(BitSerializer::MismatchedTypesPolicy::ThrowError);
	TestRootMismatchPolicy<MsgPackArchive, TestClassWithSubType<int>, int>(BitSerializer::MismatchedTypesPolicy::ThrowError);
}

//-----------------------------------------------------------------------------
// Test MismatchedTypesPolicy::Skip
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, ThrowValidationExceptionWhenLoadIntToBoolean) {
	TestMismatchedFieldPolicy<MsgPackArchive, int, bool>(MismatchedTypesPolicy::Skip);
	TestMismatchedFieldPolicy<MsgPackArchive, uint32_t, bool>(MismatchedTypesPolicy::Skip);
}
TEST(MsgPackArchive, ThrowValidationExceptionWhenLoadStringToBoolean) {
	TestMismatchedFieldPolicy<MsgPackArchive, std::string, bool>(MismatchedTypesPolicy::Skip);
}
TEST(MsgPackArchive, ThrowValidationExceptionWhenLoadStringToInteger) {
	TestMismatchedFieldPolicy<MsgPackArchive, std::string, int32_t>(MismatchedTypesPolicy::Skip);
}
TEST(MsgPackArchive, ThrowValidationExceptionWhenLoadStringToFloat) {
	TestMismatchedFieldPolicy<MsgPackArchive, std::string, float>(MismatchedTypesPolicy::Skip);
}

TEST(MsgPackArchive, ThrowValidationExceptionWhenLoadFloatToInteger) {
	TestMismatchedFieldPolicy<MsgPackArchive, float, int>(MismatchedTypesPolicy::Skip);
	TestMismatchedFieldPolicy<MsgPackArchive, double, int>(MismatchedTypesPolicy::Skip);
}
TEST(MsgPackArchive, ThrowValidationExceptionWhenLoadNullToAnyType) {
	// It doesn't matter what kind of MismatchedTypesPolicy is used, should throw only validation exception
	TestMismatchedFieldPolicy<MsgPackArchive, std::nullptr_t, bool>(MismatchedTypesPolicy::ThrowError);
	TestMismatchedFieldPolicy<MsgPackArchive, std::nullptr_t, uint32_t>(MismatchedTypesPolicy::Skip);
	TestMismatchedFieldPolicy<MsgPackArchive, std::nullptr_t, double>(MismatchedTypesPolicy::ThrowError);
}

TEST(MsgPackArchive, SkipValueWhenLoadValueToNull)
{
	TestNullTargetPolicy<MsgPackArchive>(BitSerializer::MismatchedTypesPolicy::Skip);
}

TEST(MsgPackArchive, IgnoreMissingKeyWhenLoadNull)
{
	TestMissingNullTargetKey<MsgPackArchive>();
}

TEST(MsgPackArchive, ThrowValidationExceptionWhenLoadIntegerToArray) {
	TestMismatchedFieldPolicy<MsgPackArchive, int32_t, int32_t[3]>(MismatchedTypesPolicy::Skip);
}
TEST(MsgPackArchive, ThrowValidationExceptionWhenLoadIntegerToBinArray) {
	TestMismatchedFieldPolicy<MsgPackArchive, int32_t, char[3]>(MismatchedTypesPolicy::Skip);
}
TEST(MsgPackArchive, ThrowValidationExceptionWhenLoadIntegerToObject) {
	TestMismatchedFieldPolicy<MsgPackArchive, int32_t, TestPointClass>(MismatchedTypesPolicy::Skip);
}

TEST(MsgPackArchive, SkipValueWhenLoadArrayOfArrays)
{
	TestRootMismatchPolicy<MsgPackArchive, int[2], int[2][3]>(BitSerializer::MismatchedTypesPolicy::Skip, [](const auto& target) {
		const int expected[2][3]{};
		GTestExpectEq(expected, target);
	});
}

TEST(MsgPackArchive, SkipValueWhenLoadRootMismatch)
{
	TestRootMismatchPolicy<MsgPackArchive, int, TestPointClass>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestRootMismatchPolicy<MsgPackArchive, int, std::vector<int>>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestRootMismatchPolicy<MsgPackArchive, int, std::string>(BitSerializer::MismatchedTypesPolicy::Skip);
	TestRootMismatchPolicy<MsgPackArchive, TestClassWithSubType<int>, int>(BitSerializer::MismatchedTypesPolicy::Skip);
}

//-----------------------------------------------------------------------------
// Tests of skipped array values
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, ShouldConsumeArraySlotForSkippedValue)
{
	TestSkippedArrayValues<MsgPackArchive>();
}

TEST(MsgPackArchive, ShouldConsumeArraySlotForMismatchedValue)
{
	// ["not a number", 5]
	std::string input{ '\x92', '\xAC' };
	input.append("not a number");
	input.push_back('\x05');
	TestMismatchedArrayValue<MsgPackArchive>(input);
}

TEST(MsgPackArchive, ShouldSkipMismatchedObjectInArrayWhenPolicyIsSkip)
{
	TestMismatchedObjectArrayValue<MsgPackArchive>();
}

TEST(MsgPackArchive, ShouldSkipNullValuesInArray)
{
	int32_t target[2]{ 7, 8 };
	BitSerializer::LoadObject<MsgPackArchive>(target, "\x92\xC0\x05");
	EXPECT_EQ(7, target[0]);
	EXPECT_EQ(5, target[1]);

	// A skipped element still occupies a slot: the target keeps its value (or stays default)
	std::vector<int32_t> prefilled{ 7, 8 };
	BitSerializer::LoadObject<MsgPackArchive>(prefilled, "\x92\xC0\x05");
	EXPECT_EQ((std::vector<int32_t>{ 7, 5 }), prefilled);

	std::vector<int32_t> empty;
	BitSerializer::LoadObject<MsgPackArchive>(empty, "\x92\xC0\x05");
	EXPECT_EQ((std::vector<int32_t>{ 0, 5 }), empty);
}

TEST(MsgPackArchive, ShouldSkipMismatchedBinaryArrayAtRootWhenPolicyIsSkip)
{
	char target[3]{ 'a', 'b', 'c' };

	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = MismatchedTypesPolicy::Skip;
	EXPECT_NO_THROW(BitSerializer::LoadObject<MsgPackArchive>(target, "\x05", options));

	EXPECT_EQ('a', target[0]);
	EXPECT_EQ('b', target[1]);
	EXPECT_EQ('c', target[2]);
}

TEST(MsgPackArchive, ShouldSkipMismatchedNestedStructuresWhenPolicyIsSkip)
{
	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = MismatchedTypesPolicy::Skip;

	// Nested array
	{
		std::vector<std::vector<int>> target{ { 1, 2 } };
		EXPECT_NO_THROW(BitSerializer::LoadObject<MsgPackArchive>(target, "\x91\x05", options));
		ASSERT_EQ(1U, target.size());
		EXPECT_EQ((std::vector<int>{ 1, 2 }), target[0]);
	}

	// Nested object
	{
		std::vector<TestClassWithSubType<std::vector<int>>> target;
		target.emplace_back(std::vector<int>{});
		EXPECT_NO_THROW(BitSerializer::LoadObject<MsgPackArchive>(target, "\x91\x05", options));
		ASSERT_EQ(1U, target.size());
		EXPECT_TRUE(target[0].GetValue().empty());
	}

	// Nested binary array
	{
		std::vector<std::vector<char>> target{ { 'a' } };
		EXPECT_NO_THROW(BitSerializer::LoadObject<MsgPackArchive>(target, "\x91\x05", options));
		ASSERT_EQ(1U, target.size());
		EXPECT_EQ((std::vector<char>{ 'a' }), target[0]);
	}
}

TEST(MsgPackArchive, ShouldApplyMismatchedTypesPolicyToBinaryArrayFromStream)
{
	std::stringstream stream;
	BitSerializer::SaveObject<MsgPackArchive>(TestClassWithSubType<int32_t>(0x12345678), stream);

	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = MismatchedTypesPolicy::ThrowError;

	const std::array<char, 3> initial{ 'a', 'b', 'c' };
	TestClassWithSubType<std::array<char, 3>> target{ std::array<char, 3>{ initial } };

	stream.seekg(0);
	EXPECT_THROW(BitSerializer::LoadObject<MsgPackArchive>(target, stream, options),
		BitSerializer::SerializationException);
	EXPECT_EQ(initial, target.GetValue());

	stream.clear();
	stream.seekg(0);
	options.mismatchedTypesPolicy = MismatchedTypesPolicy::Skip;
	EXPECT_NO_THROW(BitSerializer::LoadObject<MsgPackArchive>(target, stream, options));
	EXPECT_EQ(initial, target.GetValue());
}

//-----------------------------------------------------------------------------
// Test OverflowNumberPolicy::ThrowError
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, ThrowSerializationExceptionWhenOverflowInt8) {
	TestOverflowNumberPolicy<MsgPackArchive, int16_t, int8_t>(OverflowNumberPolicy::ThrowError);
	TestOverflowNumberPolicy<MsgPackArchive, uint16_t, uint8_t>(OverflowNumberPolicy::ThrowError);
}
TEST(MsgPackArchive, ThrowSerializationExceptionWhenOverflowInt16) {
	TestOverflowNumberPolicy<MsgPackArchive, int32_t, int16_t>(OverflowNumberPolicy::ThrowError);
	TestOverflowNumberPolicy<MsgPackArchive, uint32_t, uint16_t>(OverflowNumberPolicy::ThrowError);
}
TEST(MsgPackArchive, ThrowSerializationExceptionWhenOverflowInt32) {
	TestOverflowNumberPolicy<MsgPackArchive, int64_t, int32_t>(OverflowNumberPolicy::ThrowError);
	TestOverflowNumberPolicy<MsgPackArchive, uint64_t, uint32_t>(OverflowNumberPolicy::ThrowError);
}
TEST(MsgPackArchive, ThrowSerializationExceptionWhenOverflowFloat) {
	TestOverflowNumberPolicy<MsgPackArchive, double, float>(OverflowNumberPolicy::ThrowError);
}

//-----------------------------------------------------------------------------
// Test OverflowNumberPolicy::Skip
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, ThrowValidationExceptionWhenNumberOverflowInt8) {
	TestOverflowNumberPolicy<MsgPackArchive, int16_t, int8_t>(OverflowNumberPolicy::Skip);
	TestOverflowNumberPolicy<MsgPackArchive, uint16_t, uint8_t>(OverflowNumberPolicy::Skip);
}
TEST(MsgPackArchive, ThrowValidationExceptionWhenNumberOverflowInt16) {
	TestOverflowNumberPolicy<MsgPackArchive, int32_t, int16_t>(OverflowNumberPolicy::Skip);
	TestOverflowNumberPolicy<MsgPackArchive, uint32_t, uint16_t>(OverflowNumberPolicy::Skip);
}
TEST(MsgPackArchive, ThrowValidationExceptionWhenNumberOverflowInt32) {
	TestOverflowNumberPolicy<MsgPackArchive, int64_t, int32_t>(OverflowNumberPolicy::Skip);
	TestOverflowNumberPolicy<MsgPackArchive, uint64_t, uint32_t>(OverflowNumberPolicy::Skip);
}
TEST(MsgPackArchive, ThrowValidationExceptionWhenNumberOverflowFloat) {
	TestOverflowNumberPolicy<MsgPackArchive, double, float>(OverflowNumberPolicy::Skip);
}

//-----------------------------------------------------------------------------
// Test UtfEncodingErrorPolicy
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, ThrowSerializationExceptionWhenEncodingError) {
	TestEncodingPolicy<MsgPackArchive>(Convert::Utf::UtfEncodingErrorPolicy::ThrowError);
}

TEST(MsgPackArchive, ShouldSkipInvalidUtfWhenPolicyIsSkip) {
	TestEncodingPolicy<MsgPackArchive>(Convert::Utf::UtfEncodingErrorPolicy::Skip);
}

//-----------------------------------------------------------------------------
// Tests of `std::optional` (additional coverage of MismatchedTypesPolicy handling)
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, SerializeStdOptionalAsRootElement)
{
	// Simple types as root element
	TestSerializeType<MsgPackArchive>(std::optional<bool>());
	TestSerializeType<MsgPackArchive>(std::optional<bool>(std::nullopt));

	TestSerializeType<MsgPackArchive>(std::optional<int>());
	TestSerializeType<MsgPackArchive>(std::optional<int>(std::nullopt));

	TestSerializeType<MsgPackArchive>(std::optional<float>());
	TestSerializeType<MsgPackArchive>(std::optional<float>(std::nullopt));

	TestSerializeType<MsgPackArchive>(std::optional<std::string>());
	TestSerializeType<MsgPackArchive>(std::optional<std::string>(std::nullopt));

	// Object as root element
	TestSerializeType<MsgPackArchive>(std::optional<TestPointClass>());
	TestSerializeType<MsgPackArchive>(std::optional<TestPointClass>(std::nullopt));

	// Array as root element
	TestSerializeType<MsgPackArchive>(std::optional<std::vector<int>>());
	TestSerializeType<MsgPackArchive>(std::optional<std::vector<int>>(std::nullopt));
}

TEST(MsgPackArchive, SerializeStdOptionalAsObjectMember)
{
	// Simple types as members of object
	TestSerializeType<MsgPackArchive, TestClassWithSubType<std::optional<bool>>>();
	TestSerializeType<MsgPackArchive, TestClassWithSubType<std::optional<bool>>>(TestClassWithSubType(std::optional<bool>(std::nullopt)));

	TestSerializeType<MsgPackArchive, TestClassWithSubType<std::optional<int>>>();
	TestSerializeType<MsgPackArchive, TestClassWithSubType<std::optional<int>>>(TestClassWithSubType(std::optional<int>(std::nullopt)));

	TestSerializeType<MsgPackArchive, TestClassWithSubType<std::optional<float>>>();
	TestSerializeType<MsgPackArchive, TestClassWithSubType<std::optional<float>>>(TestClassWithSubType(std::optional<float>(std::nullopt)));

	TestSerializeType<MsgPackArchive, TestClassWithSubType<std::optional<std::string>>>();
	TestSerializeType<MsgPackArchive, TestClassWithSubType<std::optional<std::string>>>(TestClassWithSubType(std::optional<std::string>(std::nullopt)));

	// Object as member of object
	TestSerializeType<MsgPackArchive, TestClassWithSubType<std::optional<TestPointClass>>>();
	TestSerializeType<MsgPackArchive, TestClassWithSubType<std::optional<TestPointClass>>>(TestClassWithSubType(std::optional<TestPointClass>(std::nullopt)));

	// Array as member of object
	TestSerializeType<MsgPackArchive, TestClassWithSubType<std::optional<std::vector<int>>>>();
	TestSerializeType<MsgPackArchive, TestClassWithSubType<std::optional<std::vector<int>>>>(TestClassWithSubType(std::optional<std::vector<int>>(std::nullopt)));
}

//-----------------------------------------------------------------------------
// Tests of nullable fields with `OmitIfNull`
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, SerializeOmitIfNullShouldSkipEmptyFields)
{
	// Empty values are omitted (the map size is adjusted accordingly)
	TestClassWithNullableValues source[1];
	const auto emptyOutput = BitSerializer::SaveObject<MsgPackArchive>(source);
	ASSERT_GE(emptyOutput.size(), 2U);
	EXPECT_EQ(0x91, static_cast<uint8_t>(emptyOutput[0])); // Array with one element
	EXPECT_EQ(0x81, static_cast<uint8_t>(emptyOutput[1])); // Map with the `id` field only
	EXPECT_EQ(std::string::npos, emptyOutput.find("optionalInt"));
	EXPECT_EQ(std::string::npos, emptyOutput.find("sharedInt"));
	EXPECT_EQ(std::string::npos, emptyOutput.find("uniqueInt"));

	// Non-empty values are written
	source[0].optionalInt = 7;
	source[0].sharedInt = std::make_shared<int>(8);
	source[0].uniqueInt = std::make_unique<int>(9);
	const auto output = BitSerializer::SaveObject<MsgPackArchive>(source);
	ASSERT_GE(output.size(), 2U);
	EXPECT_EQ(0x91, static_cast<uint8_t>(output[0])); // Array with one element
	EXPECT_EQ(0x84, static_cast<uint8_t>(output[1])); // Map with four fields
	EXPECT_NE(std::string::npos, output.find("optionalInt"));
	EXPECT_NE(std::string::npos, output.find("sharedInt"));
	EXPECT_NE(std::string::npos, output.find("uniqueInt"));
}

TEST(MsgPackArchive, SerializeNullableFieldsRoundTrip)
{
	TestOmitIfNullRoundTrip<MsgPackArchive>();
}

TEST(MsgPackArchive, ValidateNullableFields)
{
	TestOmitIfNullWithNumberValidator<MsgPackArchive>();
	TestOmitIfNullWithStringValidator<MsgPackArchive>();
}

TEST(MsgPackArchive, ShouldNotOmitNullableArrayElements)
{
	TestOptionalArrayElementsAreNotNullOmitted<MsgPackArchive>();
}

//-----------------------------------------------------------------------------
// Tests of raw MsgPack payload passthrough
//-----------------------------------------------------------------------------
namespace
{
	struct TypedPayloadMessage
	{
		std::string Id;
		std::vector<int> Payload;

		template <typename TArchive>
		void Serialize(TArchive& archive)
		{
			archive << KeyValue("id", Id);
			archive << KeyValue("payload", Payload);
		}
	};

	struct RawPayloadMessage
	{
		std::string Id;
		MsgPackArchive::raw_type Payload;

		template <typename TArchive>
		void Serialize(TArchive& archive)
		{
			archive << KeyValue("id", Id);
			archive << KeyValue("payload", Payload);
		}
	};

	struct IdOnlyMessage
	{
		std::string Id;

		template <typename TArchive>
		void Serialize(TArchive& archive)
		{
			archive << KeyValue("id", Id);
		}
	};
}

TEST(MsgPackArchive, SerializeRawMsgPack)
{
	// Arrange
	const std::vector<int> testValue{ 1, 2, 3, 4, 5 };
	std::string testData;
	SaveObject<MsgPackArchive>(testValue, testData);

	// Act
	MsgPackArchive::raw_type raw;
	LoadObject<MsgPackArchive>(raw, testData);
	// Change the source data to ensure that the deserialized raw does not reference it
	testData.assign(testData.size(), '\0');
	std::string actual;
	SaveObject<MsgPackArchive>(raw, actual);

	// Assert
	std::string expected;
	SaveObject<MsgPackArchive>(testValue, expected);
	EXPECT_EQ(expected, actual);
}

TEST(MsgPackArchive, SerializeRawMsgPackAsObjectMember)
{
	// Arrange
	TestClassWithSubType<std::vector<std::string>> srcObj;
	std::string testData;
	SaveObject<MsgPackArchive>(srcObj, testData);

	// Act
	TestClassWithSubType<MsgPackArchive::raw_type> rawObj{ MsgPackArchive::raw_type() };
	LoadObject<MsgPackArchive>(rawObj, testData);
	testData.assign(testData.size(), '\0');
	std::string actual;
	SaveObject<MsgPackArchive>(rawObj.GetValue(), actual);

	// Assert
	std::string expected;
	SaveObject<MsgPackArchive>(srcObj.GetValue(), expected);
	EXPECT_EQ(expected, actual);
}

TEST(MsgPackArchive, SerializeRawMsgPackAsArrayElement)
{
	// Arrange
	std::string testData1, testData2;
	SaveObject<MsgPackArchive>(std::vector<int>{ 1, 2, 3 }, testData1);
	SaveObject<MsgPackArchive>(std::string("Text"), testData2);

	std::string input;
	input.push_back('\x92');	// Array with two elements
	input += testData1;
	input += testData2;

	MsgPackArchive::raw_type rawItems[2];

	// Act
	LoadObject<MsgPackArchive>(rawItems, input);
	input.assign(input.size(), '\0');
	std::string actual1, actual2;
	SaveObject<MsgPackArchive>(rawItems[0], actual1);
	SaveObject<MsgPackArchive>(rawItems[1], actual2);

	// Assert
	EXPECT_EQ(testData1, actual1);
	EXPECT_EQ(testData2, actual2);
}

TEST(MsgPackArchive, SerializeRawMsgPackToStream)
{
	// Arrange
	const std::vector<int> testValue{ 1, 2, 3, 4, 5 };
	std::string testData;
	SaveObject<MsgPackArchive>(testValue, testData);

	std::istringstream inputStream(testData);
	MsgPackArchive::raw_type raw;

	// Act
	LoadObject<MsgPackArchive>(raw, inputStream);
	std::ostringstream outputStream;
	SaveObject<MsgPackArchive>(raw, outputStream);

	// Assert
	EXPECT_EQ(testData, outputStream.str());
}

TEST(MsgPackArchive, SerializeRawMsgPackPassthrough)
{
	// Arrange
	TypedPayloadMessage producer;
	producer.Id = "msg-1";
	producer.Payload = { 1, 2, 3, 4, 5 };
	std::string incoming;
	SaveObject<MsgPackArchive>(producer, incoming);

	// Act: read the message keeping the payload opaque, then forward it under a new id
	RawPayloadMessage consumer;
	LoadObject<MsgPackArchive>(consumer, incoming);
	incoming.assign(incoming.size(), '\0');

	consumer.Id = "fwd-1";
	std::string outgoing;
	SaveObject<MsgPackArchive>(consumer, outgoing);

	// Assert
	TypedPayloadMessage expected;
	expected.Id = "fwd-1";
	expected.Payload = { 1, 2, 3, 4, 5 };
	std::string expectedData;
	SaveObject<MsgPackArchive>(expected, expectedData);
	EXPECT_EQ(expectedData, outgoing);
}

TEST(MsgPackArchive, ShouldLoadObjectWithMissingRawPayloadKey)
{
	IdOnlyMessage source;
	source.Id = "msg-1";
	std::string input;
	SaveObject<MsgPackArchive>(source, input);

	RawPayloadMessage actual;
	EXPECT_NO_THROW(LoadObject<MsgPackArchive>(actual, input));
	EXPECT_EQ("msg-1", actual.Id);
	EXPECT_TRUE(actual.Payload.Get().empty());
}

TEST(MsgPackArchive, ShouldReturnRawPayloadStatuses)
{
	using BitSerializer::SerializationResult;

	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;
	BitSerializer::SerializationContext context(options);

	{
		const std::string data = "\x81\xA7" "payload" "\xC0";
		MsgPackArchive::input_archive_type archive(data, context);
		auto scope = archive.OpenObjectScope(0);
		ASSERT_EQ(SerializationResult::Value, scope.GetResult());

		MsgPackArchive::raw_type payload;
		EXPECT_EQ(SerializationResult::Value, scope.SerializeValue("payload", payload));
		EXPECT_EQ(std::vector<uint8_t>{ 0xC0 }, payload.Get());
		EXPECT_EQ(SerializationResult::Absent, scope.SerializeValue("missing", payload));
	}
	{
		const std::string data = "\xC0";
		MsgPackArchive::input_archive_type archive(data, context);
		MsgPackArchive::raw_type payload;
		EXPECT_EQ(SerializationResult::Value, archive.SerializeValue(payload));
		EXPECT_EQ(std::vector<uint8_t>{ 0xC0 }, payload.Get());
	}
}

//-----------------------------------------------------------------------------
// Tests of serialization statuses
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, ShouldReturnSerializationStatuses)
{
	using BitSerializer::SerializationResult;

	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;
	BitSerializer::SerializationContext context(options);

	// {"a": nil, "b": "next", "c": 5, "arr": [1]}
	const std::string data = "\x84\xA1" "a" "\xC0\xA1" "b" "\xA4" "next" "\xA1" "c" "\x05" "\xA3" "arr" "\x91\x01";
	MsgPackArchive::input_archive_type archive(data, context);
	auto scope = archive.OpenObjectScope(0);
	ASSERT_EQ(SerializationResult::Value, scope.GetResult());

	std::string stringValue = "old";
	EXPECT_EQ(SerializationResult::Null, Serialize(scope, "a", stringValue));
	EXPECT_EQ("old", stringValue);
	EXPECT_EQ(SerializationResult::Value, Serialize(scope, "b", stringValue));
	EXPECT_EQ("next", stringValue);

	int intValue = 0;
	EXPECT_EQ(SerializationResult::Value, scope.SerializeValue("c", intValue));
	EXPECT_EQ(5, intValue);
	int skippedValue = 7;
	EXPECT_EQ(SerializationResult::Mismatch, scope.SerializeValue("arr", skippedValue));
	EXPECT_EQ(7, skippedValue);
	EXPECT_EQ(SerializationResult::Absent, scope.SerializeValue("missing", intValue));

	{
		BitSerializer::SerializationOptions overflowOptions;
		overflowOptions.overflowNumberPolicy = BitSerializer::OverflowNumberPolicy::Skip;
		BitSerializer::SerializationContext overflowContext(overflowOptions);
		const std::string overflowData = "\xCD\x80\x01";
		MsgPackArchive::input_archive_type overflowArchive(overflowData, overflowContext);
		int16_t overflowValue = 7;
		EXPECT_EQ(SerializationResult::Overflow, overflowArchive.SerializeValue(overflowValue));
		EXPECT_EQ(7, overflowValue);
	}
}

TEST(MsgPackArchive, ShouldApplyReadPolicyAndKeepRawStatuses)
{
	using BitSerializer::SerializationResult;

	// Skip returns the raw status and consumes the value so the next array element is read correctly.
	{
		BitSerializer::SerializationOptions options;
		options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;
		BitSerializer::SerializationContext context(options);
		const std::string data = "\x92\xA4" "text\x05"; // ["text", 5]
		MsgPackArchive::input_archive_type archive(data, context);
		auto arrayScope = archive.OpenArrayScope(2);
		ASSERT_EQ(SerializationResult::Value, arrayScope.GetResult());

		int value = 7;
		EXPECT_EQ(SerializationResult::Mismatch, arrayScope.SerializeValue(value));
		EXPECT_EQ(7, value);
		int next = 0;
		EXPECT_EQ(SerializationResult::Value, arrayScope.SerializeValue(next));
		EXPECT_EQ(5, next);
	}
	{
		BitSerializer::SerializationOptions options;
		options.overflowNumberPolicy = BitSerializer::OverflowNumberPolicy::Skip;
		BitSerializer::SerializationContext context(options);
		const std::string data = "\x92\xCD\x80\x01\x05"; // [uint16 32769, 5]
		MsgPackArchive::input_archive_type archive(data, context);
		auto arrayScope = archive.OpenArrayScope(2);
		ASSERT_EQ(SerializationResult::Value, arrayScope.GetResult());

		int16_t value = 7;
		EXPECT_EQ(SerializationResult::Overflow, arrayScope.SerializeValue(value));
		EXPECT_EQ(7, value);
		int next = 0;
		EXPECT_EQ(SerializationResult::Value, arrayScope.SerializeValue(next));
		EXPECT_EQ(5, next);
	}

	// ThrowError preserves error codes and messages.
	{
		BitSerializer::SerializationOptions options;
		BitSerializer::SerializationContext context(options);
		const std::string data = "\xA4" "text";
		MsgPackArchive::input_archive_type archive(data, context);
		int value = 7;
		const auto ex = GTestExpectException<BitSerializer::SerializationException>([&] {
			(void)archive.SerializeValue(value);
		});
		EXPECT_EQ(BitSerializer::SerializationErrorCode::MismatchedTypes, ex.GetErrorCode());
		EXPECT_STREQ("Mismatched types: The type of target field does not match the value being loaded", ex.what());
		EXPECT_EQ(7, value);
	}
	{
		BitSerializer::SerializationOptions options;
		BitSerializer::SerializationContext context(options);
		const std::string data = "\xCD\x80\x01";
		MsgPackArchive::input_archive_type archive(data, context);
		int16_t value = 7;
		const auto ex = GTestExpectException<BitSerializer::SerializationException>([&] {
			(void)archive.SerializeValue(value);
		});
		EXPECT_EQ(BitSerializer::SerializationErrorCode::Overflow, ex.GetErrorCode());
		EXPECT_STREQ("Overflow: The target field range is insufficient for the value being loaded", ex.what());
		EXPECT_EQ(7, value);
	}
}

TEST(MsgPackArchive, ShouldReturnStatusFromNestedScopeOpen)
{
	using BitSerializer::SerializationResult;

	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;
	BitSerializer::SerializationContext context(options);

	// {"a": nil, "c": 5, "arr": [1]}
	const std::string data = "\x83\xA1" "a" "\xC0\xA1" "c" "\x05\xA3" "arr" "\x91\x01";
	MsgPackArchive::input_archive_type archive(data, context);
	auto scope = archive.OpenObjectScope(0);
	ASSERT_EQ(SerializationResult::Value, scope.GetResult());

	auto missingScope = scope.OpenObjectScope("missing", 0);
	EXPECT_FALSE(missingScope.IsOpened());
	EXPECT_EQ(SerializationResult::Absent, missingScope.GetResult());

	auto nullScope = scope.OpenObjectScope("a", 0);
	EXPECT_FALSE(nullScope.IsOpened());
	EXPECT_EQ(SerializationResult::Null, nullScope.GetResult());

	auto mismatchScope = scope.OpenObjectScope("c", 0);
	EXPECT_FALSE(mismatchScope.IsOpened());
	EXPECT_EQ(SerializationResult::Mismatch, mismatchScope.GetResult());

	auto arrayScope = scope.OpenArrayScope("arr", 0);
	EXPECT_TRUE(arrayScope.IsOpened());
	EXPECT_EQ(SerializationResult::Value, arrayScope.GetResult());
}

TEST(MsgPackArchive, ShouldReturnRootStatusesAndHandleNullArrayElements)
{
	using BitSerializer::SerializationResult;

	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;

	{
		BitSerializer::SerializationContext context(options);
		const std::string data(1, '\xC0');
		MsgPackArchive::input_archive_type archive(data, context);
		int value = 42;
		EXPECT_EQ(SerializationResult::Null, archive.SerializeValue(value));
		EXPECT_EQ(42, value);
	}
	{
		BitSerializer::SerializationContext context(options);
		const std::string data(1, '\xC0');
		MsgPackArchive::input_archive_type archive(data, context);
		std::nullptr_t value = nullptr;
		EXPECT_EQ(SerializationResult::Value, archive.SerializeValue(value));
	}
	{
		BitSerializer::SerializationContext context(options);
		const std::string data(1, '\xC0');
		MsgPackArchive::input_archive_type archive(data, context);
		auto scope = archive.OpenObjectScope(0);
		EXPECT_FALSE(scope.IsOpened());
		EXPECT_EQ(SerializationResult::Null, scope.GetResult());
	}
	{
		BitSerializer::SerializationContext context(options);
		const std::string data(1, '\xC0');
		MsgPackArchive::input_archive_type archive(data, context);
		auto scope = archive.OpenArrayScope(0);
		EXPECT_FALSE(scope.IsOpened());
		EXPECT_EQ(SerializationResult::Null, scope.GetResult());
	}
	{
		// Null element in an array
		BitSerializer::SerializationContext context(options);
		const std::string data = "\x92\xC0\x05";
		MsgPackArchive::input_archive_type archive(data, context);
		auto scope = archive.OpenArrayScope(2);
		ASSERT_EQ(SerializationResult::Value, scope.GetResult());
		int first = 7;
		EXPECT_EQ(SerializationResult::Null, scope.SerializeValue(first));
		EXPECT_EQ(7, first);
		int second = 8;
		EXPECT_EQ(SerializationResult::Value, scope.SerializeValue(second));
		EXPECT_EQ(5, second);
	}
	{
		// Null elements for strings and nested container scopes
		BitSerializer::SerializationContext context(options);
		const std::string data = "\x95\xC0\xC0\xC0\xA4" "text\x05";
		MsgPackArchive::input_archive_type archive(data, context);
		auto scope = archive.OpenArrayScope(5);
		ASSERT_EQ(SerializationResult::Value, scope.GetResult());

		std::string text = "old";
		EXPECT_EQ(SerializationResult::Null, Serialize(scope, text));
		EXPECT_EQ("old", text);

		auto objectScope = scope.OpenObjectScope(0);
		EXPECT_FALSE(objectScope.IsOpened());
		EXPECT_EQ(SerializationResult::Null, objectScope.GetResult());

		auto arrayScope = scope.OpenArrayScope(0);
		EXPECT_FALSE(arrayScope.IsOpened());
		EXPECT_EQ(SerializationResult::Null, arrayScope.GetResult());

		EXPECT_EQ(SerializationResult::Value, Serialize(scope, text));
		EXPECT_EQ("text", text);
		int value = 0;
		EXPECT_EQ(SerializationResult::Value, scope.SerializeValue(value));
		EXPECT_EQ(5, value);
	}
}

TEST(MsgPackArchive, ShouldReturnBinaryProbeStatuses)
{
	using BitSerializer::SerializationResult;

	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;

	// Null is consumed and reported as Null
	{
		BitSerializer::SerializationContext context(options);
		const std::string data(1, '\xC0');
		MsgPackArchive::input_archive_type archive(data, context);
		auto scope = archive.OpenBinaryScope(0);
		EXPECT_FALSE(scope.IsOpened());
		EXPECT_EQ(SerializationResult::Null, scope.GetResult());
	}
	// Non-binary value is not consumed and can be read as an array fallback
	{
		BitSerializer::SerializationContext context(options);
		const std::string data(1, '\x05');
		MsgPackArchive::input_archive_type archive(data, context);
		auto scope = archive.OpenBinaryScope(0);
		EXPECT_FALSE(scope.IsOpened());
		EXPECT_EQ(SerializationResult::Mismatch, scope.GetResult());

		int value = 0;
		EXPECT_EQ(SerializationResult::Value, archive.SerializeValue(value));
		EXPECT_EQ(5, value);
	}
	// Binary array is opened
	{
		BitSerializer::SerializationContext context(options);
		const std::string data = "\xC4\x01\x7F";
		MsgPackArchive::input_archive_type archive(data, context);
		auto scope = archive.OpenBinaryScope(1);
		EXPECT_TRUE(scope.IsOpened());
		EXPECT_EQ(SerializationResult::Value, scope.GetResult());
		char value = 0;
		EXPECT_EQ(SerializationResult::Value, scope.SerializeValue(value));
		EXPECT_EQ('\x7F', value);
	}
	// Keyed missing value is reported as Absent
	{
		BitSerializer::SerializationContext context(options);
		const std::string data(1, '\x80');
		MsgPackArchive::input_archive_type archive(data, context);
		auto scope = archive.OpenObjectScope(0);
		ASSERT_EQ(SerializationResult::Value, scope.GetResult());

		auto missingScope = scope.OpenBinaryScope("missing", 0);
		EXPECT_FALSE(missingScope.IsOpened());
		EXPECT_EQ(SerializationResult::Absent, missingScope.GetResult());
	}
	// Keyed Null is consumed and the next field is read correctly
	{
		BitSerializer::SerializationContext context(options);
		const std::string data = "\x82\xA3" "bin" "\xC0\xA4" "next" "\x05";
		MsgPackArchive::input_archive_type archive(data, context);
		auto scope = archive.OpenObjectScope(0);
		ASSERT_EQ(SerializationResult::Value, scope.GetResult());

		auto binScope = scope.OpenBinaryScope("bin", 0);
		EXPECT_FALSE(binScope.IsOpened());
		EXPECT_EQ(SerializationResult::Null, binScope.GetResult());

		int nextValue = 0;
		EXPECT_EQ(SerializationResult::Value, scope.SerializeValue("next", nextValue));
		EXPECT_EQ(5, nextValue);
	}
	// Keyed non-binary value is not consumed and falls back to the array scope
	{
		BitSerializer::SerializationContext context(options);
		const std::string data = "\x82\xA3" "arr" "\x92\x01\x02\xA4" "next" "\x05";
		MsgPackArchive::input_archive_type archive(data, context);
		auto scope = archive.OpenObjectScope(0);
		ASSERT_EQ(SerializationResult::Value, scope.GetResult());

		auto binScope = scope.OpenBinaryScope("arr", 2);
		EXPECT_FALSE(binScope.IsOpened());
		EXPECT_EQ(SerializationResult::Mismatch, binScope.GetResult());

		{
			auto arrayScope = scope.OpenArrayScope("arr", 2);
			ASSERT_TRUE(arrayScope.IsOpened());
			EXPECT_EQ(SerializationResult::Value, arrayScope.GetResult());
			int first = 0;
			int second = 0;
			EXPECT_EQ(SerializationResult::Value, arrayScope.SerializeValue(first));
			EXPECT_EQ(SerializationResult::Value, arrayScope.SerializeValue(second));
			EXPECT_EQ(1, first);
			EXPECT_EQ(2, second);
		}

		int nextValue = 0;
		EXPECT_EQ(SerializationResult::Value, scope.SerializeValue("next", nextValue));
		EXPECT_EQ(5, nextValue);
	}
	// Array element probe: Null is consumed and advances; non-binary is not consumed
	{
		BitSerializer::SerializationContext context(options);
		const std::string data = "\x92\xC0\x05";
		MsgPackArchive::input_archive_type archive(data, context);
		auto arrayScope = archive.OpenArrayScope(2);
		ASSERT_EQ(SerializationResult::Value, arrayScope.GetResult());

		auto binScope = arrayScope.OpenBinaryScope(1);
		EXPECT_FALSE(binScope.IsOpened());
		EXPECT_EQ(SerializationResult::Null, binScope.GetResult());

		int second = 0;
		EXPECT_EQ(SerializationResult::Value, arrayScope.SerializeValue(second));
		EXPECT_EQ(5, second);
	}
	{
		BitSerializer::SerializationContext context(options);
		const std::string data = "\x91\x05";
		MsgPackArchive::input_archive_type archive(data, context);
		auto arrayScope = archive.OpenArrayScope(1);
		ASSERT_EQ(SerializationResult::Value, arrayScope.GetResult());

		auto binScope = arrayScope.OpenBinaryScope(1);
		EXPECT_FALSE(binScope.IsOpened());
		EXPECT_EQ(SerializationResult::Mismatch, binScope.GetResult());

		int value = 0;
		EXPECT_EQ(SerializationResult::Value, arrayScope.SerializeValue(value));
		EXPECT_EQ(5, value);
	}
	// Generic char container: binary fallback happens only for Mismatch
	{
		BitSerializer::SerializationContext context(options);
		const std::string data = "\x83\xA3" "bin" "\xC0\xA3" "arr" "\x92\x01\x02\xA4" "next" "\x05";
		MsgPackArchive::input_archive_type archive(data, context);
		auto scope = archive.OpenObjectScope(0);
		ASSERT_EQ(SerializationResult::Value, scope.GetResult());

		std::vector<char> nullValue{ 'a' };
		EXPECT_EQ(SerializationResult::Null, Serialize(scope, "bin", nullValue));
		EXPECT_EQ(std::vector<char>{ 'a' }, nullValue);

		std::vector<char> missingValue{ 'b' };
		EXPECT_EQ(SerializationResult::Absent, Serialize(scope, "missing", missingValue));
		EXPECT_EQ(std::vector<char>{ 'b' }, missingValue);

		std::vector<char> arrayValue;
		EXPECT_EQ(SerializationResult::Value, Serialize(scope, "arr", arrayValue));
		EXPECT_EQ(std::vector<char>({ '\x01', '\x02' }), arrayValue);

		int nextValue = 0;
		EXPECT_EQ(SerializationResult::Value, scope.SerializeValue("next", nextValue));
		EXPECT_EQ(5, nextValue);
	}
}

TEST(MsgPackArchive, ShouldReturnSaveStatuses)
{
	using BitSerializer::SerializationResult;

	std::string output;
	BitSerializer::SerializationOptions options;
	BitSerializer::SerializationContext context(options);
	MsgPackArchive::output_archive_type archive(output, context);
	{
		auto objectScope = archive.OpenObjectScope(2);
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
TEST(MsgPackArchive, SerializeStdTypes)
{
	TestSerializeType<MsgPackArchive, std::atomic_int>();
	TestSerializeType<MsgPackArchive, std::pair<std::string, int>>();
	TestSerializeType<MsgPackArchive, std::tuple<std::string, int, float, bool>>();
	TestSerializeType<MsgPackArchive, TestClassWithSubType<std::variant<int, std::string, TestPointClass, std::vector<int>>>>();

	TestSerializeType<MsgPackArchive>(std::make_unique<std::string>("test"));
	TestSerializeType<MsgPackArchive>(std::make_shared<std::string>("test"));

	TestSerializeType<MsgPackArchive>(std::filesystem::temp_directory_path());

	TestSerializeType<MsgPackArchive, std::chrono::system_clock::time_point>();
	TestSerializeType<MsgPackArchive, std::chrono::seconds>();
}

TEST(MsgPackArchive, SerializeVariantWithMonostate)
{
	using VariantType = std::variant<std::monostate, int, TestPointClass>;
	TestSerializeType<MsgPackArchive, TestClassWithSubType<VariantType>>();
	TestSerializeType<MsgPackArchive, TestClassWithSubType<VariantType>>(TestClassWithSubType(VariantType(std::monostate{})));
}

TEST(MsgPackArchive, SerializeVariantAsDiscriminatedWithMonostate)
{
	using VariantType = std::variant<std::monostate, TestPointClass>;
	VariantType testValue(std::monostate{}), actual(TestPointClass(1, 2));

	std::string outputArchive;
	SaveObject<MsgPackArchive>(VariantAsDiscriminated(testValue), outputArchive);
	LoadObject<MsgPackArchive>(VariantAsDiscriminated(actual), outputArchive);
	GTestExpectEq(testValue, actual);
}

//-----------------------------------------------------------------------------
// Smoke tests of serialization for custom string-like types
// (declared via BITSERIALIZER_DECLARE_STRING_TYPE)
//-----------------------------------------------------------------------------
TEST(MsgPackArchive, SerializeStringLikeTypes)
{
	TestSerializeType<MsgPackArchive>(TestStringLikeType("Custom string"));
	TestSerializeType<MsgPackArchive>(TestStdStringLikeType("Custom std string"));
	TestSerializeType<MsgPackArchive>(TestWStringLikeType(L"Custom wide string"));

	TestSerializeArray<MsgPackArchive, TestStringLikeType>();
}
