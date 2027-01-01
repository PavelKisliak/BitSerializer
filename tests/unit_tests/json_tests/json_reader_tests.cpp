/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include "testing_tools/auto_fixture.h"
#include "testing_tools/string_utils.h"
#include "bitserializer/json_archive.h"
#include "json_reader_fixture.h"
#include "testing_tools/gtest_asserts.h"
#include "testing_tools/scoped_locale.h"

using JsonReadersTypes = ::testing::Types<
	BitSerializer::Json::Detail::JsonStringReader<BitSerializer::ArchiveType::Json>
	, BitSerializer::Json::Detail::JsonStreamReader<BitSerializer::ArchiveType::Json>
	>;

namespace
{
	template <typename TSourceUtf>
	struct UtfSourceTag
	{
		using type = TSourceUtf;
	};
}

// Tests for all implementations of IJsonReader
TYPED_TEST_SUITE(JsonReaderTest, JsonReadersTypes, );

#pragma warning(push)
#pragma warning(disable: 4566)

//-----------------------------------------------------------------------------
// Tests of reading `null`
//-----------------------------------------------------------------------------
TYPED_TEST(JsonReaderTest, ReadNull)
{
	std::nullptr_t value{};
	this->PrepareReader("\n\t null");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
}

TYPED_TEST(JsonReaderTest, ReadNullShouldThrowExceptionWhenEmptyJson)
{
	std::nullptr_t value{};
	this->PrepareReader("");

	BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->mJsonReader->ReadValue(value);
	});
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(0, ex.offset);
}

TYPED_TEST(JsonReaderTest, ReadNullShouldThrowExceptionWhenValueInUpperCase)
{
	for (const auto* testJson : { "NULL", "Null" })
	{
		this->PrepareReader(testJson);
		std::nullptr_t value{};
		BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
			this->mJsonReader->ReadValue(value);
		});
		EXPECT_EQ(1, ex.line);
		EXPECT_EQ(0, ex.offset);
		EXPECT_STREQ("Parsing error: Invalid sequence", ex.what());
	}
}

TYPED_TEST(JsonReaderTest, ReadNullShouldThrowExceptionWhenLiteralIsInvalid)
{
	for (const auto* testJson : { "nul", "nulx", "tru", "fals" })
	{
		this->PrepareReader(testJson);
		std::nullptr_t value{};
		EXPECT_THROW(this->mJsonReader->ReadValue(value), BitSerializer::ParsingException);
	}
}

TYPED_TEST(JsonReaderTest, ReadNullShouldReturnMismatchWhenMismatchedTypes)
{
	for (const auto *testJson : { "true", "123", "[ ]", "{ }" })
	{
		this->PrepareReader(testJson);
		std::nullptr_t value{};
		EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(value));
		EXPECT_FALSE(this->mJsonReader->IsEnd());
	}
}

TYPED_TEST(JsonReaderTest, ReadNullIntoNonNullTargetShouldReturnNull)
{
	this->PrepareReader("null");
	int value = 42;
	EXPECT_EQ(BitSerializer::SerializationResult::Null, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(42, value);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

//-----------------------------------------------------------------------------
// Tests of reading boolean values
//-----------------------------------------------------------------------------
TYPED_TEST(JsonReaderTest, ReadBoolean)
{
	bool value = false;

	this->PrepareReader("\n\t true");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(true, value);

	this->PrepareReader("\n\t false");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(false, value);
}

TYPED_TEST(JsonReaderTest, ReadBooleanShouldThrowExceptionWhenEmptyJson)
{
	bool value;
	this->PrepareReader("");

	BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->mJsonReader->ReadValue(value);
	});
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(0, ex.offset);
}

TYPED_TEST(JsonReaderTest, ReadBooleanShouldThrowExceptionWhenValueInUpperCase)
{
	for (const auto *testJson : { "TRUE", "FALSE", "True", "False" })
	{
		this->PrepareReader(testJson);
		bool value{};
		BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
			this->mJsonReader->ReadValue(value);
		});
		EXPECT_EQ(1, ex.line);
		EXPECT_EQ(0, ex.offset);
		EXPECT_STREQ("Parsing error: Invalid sequence", ex.what());
	}
}

TYPED_TEST(JsonReaderTest, ReadBooleanShouldReturnMismatchWhenMismatchedTypes)
{
	for (const auto *testJson : { "\"true\"", "3.14", "1e0", "{ }", "[ 123 ]" })
	{
		this->PrepareReader(testJson);
		bool value = true;
		EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(value));
		EXPECT_TRUE(value);
		EXPECT_FALSE(this->mJsonReader->IsEnd());
	}
}

TYPED_TEST(JsonReaderTest, ReadBooleanFromZeroAndOne)
{
	bool value = true;

	this->PrepareReader("1");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_TRUE(value);

	this->PrepareReader("0");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_FALSE(value);
}

TYPED_TEST(JsonReaderTest, ReadBooleanShouldReturnMismatchForNumbersOtherThanZeroAndOne)
{
	for (const auto *testJson : { "12", "10", "01", "0.0" })
	{
		this->PrepareReader(testJson);
		bool value = true;
		EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(value));
		EXPECT_TRUE(value);
	}
}

TYPED_TEST(JsonReaderTest, ReadBooleanShouldThrowExceptionWhenLiteralIsInvalid)
{
	for (const auto *testJson : { "tru", "fals" })
	{
		this->PrepareReader(testJson);
		bool value{};
		EXPECT_THROW(this->mJsonReader->ReadValue(value), BitSerializer::ParsingException);
	}
}

//-----------------------------------------------------------------------------
// Tests of reading integral values
//-----------------------------------------------------------------------------
TYPED_TEST(JsonReaderTest, ReadInt8)
{
	int8_t value = -1;

	this->PrepareReader("  -128, ");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(std::numeric_limits<int8_t>::min(), value);

	this->PrepareReader("\n\r\t127");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(std::numeric_limits<int8_t>::max(), value);
}

TYPED_TEST(JsonReaderTest, ReadInt8ShouldReturnOverflow)
{
	for (const auto *testJson : { "-129", "128" })
	{
		this->PrepareReader(testJson);
		int8_t value = 7;
		EXPECT_EQ(BitSerializer::SerializationResult::Overflow, this->mJsonReader->ReadValue(value));
		EXPECT_EQ(7, value);
		EXPECT_FALSE(this->mJsonReader->IsEnd());
	}
}

TYPED_TEST(JsonReaderTest, ReadInt8ShouldReturnMismatchWhenMismatchedTypes)
{
	for (const auto *testJson : { "3.14", "\"123\"", "false", "{ }", "[ 123 ]" })
	{
		this->PrepareReader(testJson);
		int8_t value = 7;
		EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(value));
		EXPECT_EQ(7, value);
	}
}

//-----------------------------------------------------------------------------

TYPED_TEST(JsonReaderTest, ReadUInt8)
{
	uint8_t value = 1;

	this->PrepareReader(" 0, ");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(std::numeric_limits<uint8_t>::min(), value);

	this->PrepareReader("\n\t 255 ");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(std::numeric_limits<uint8_t>::max(), value);
}

TYPED_TEST(JsonReaderTest, ReadUInt8ShouldReturnOverflow)
{
	uint8_t value = 7;
	this->PrepareReader("256");
	EXPECT_EQ(BitSerializer::SerializationResult::Overflow, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(7, value);
}

TYPED_TEST(JsonReaderTest, ReadUInt8ShouldReturnMismatchWhenMismatchedTypes)
{
	for (const auto *testJson : { "-1", "3.14", "\"123\"", "false", "{ }", "[ 123 ]" })
	{
		this->PrepareReader(testJson);
		uint8_t value = 7;
		EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(value));
		EXPECT_EQ(7, value);
	}
}

//-----------------------------------------------------------------------------

TYPED_TEST(JsonReaderTest, ReadInt16)
{
	int16_t value = -1;

	this->PrepareReader("\n\t -32768");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(std::numeric_limits<int16_t>::min(), value);

	this->PrepareReader("\n\t 32767");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(std::numeric_limits<int16_t>::max(), value);
}

TYPED_TEST(JsonReaderTest, ReadInt16ShouldReturnOverflow)
{
	for (const auto *testJson : { "-32769", "32768" })
	{
		this->PrepareReader(testJson);
		int16_t value = 7;
		EXPECT_EQ(BitSerializer::SerializationResult::Overflow, this->mJsonReader->ReadValue(value));
		EXPECT_EQ(7, value);
	}
}

TYPED_TEST(JsonReaderTest, ReadInt16ShouldReturnMismatchWhenMismatchedTypes)
{
	for (const auto *testJson : { "3.14", "\"123\"", "false", "{ }", "[ 123 ]" })
	{
		this->PrepareReader(testJson);
		int16_t value = 7;
		EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(value));
		EXPECT_EQ(7, value);
	}
}

//-----------------------------------------------------------------------------

TYPED_TEST(JsonReaderTest, ReadUInt16)
{
	uint16_t value = 1;
	this->PrepareReader("\n\t 65535");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(std::numeric_limits<uint16_t>::max(), value);
}

TYPED_TEST(JsonReaderTest, ReadUInt16ShouldReturnOverflow)
{
	uint16_t value = 7;
	this->PrepareReader("65536");
	EXPECT_EQ(BitSerializer::SerializationResult::Overflow, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(7, value);
}

TYPED_TEST(JsonReaderTest, ReadUInt16ShouldReturnMismatchWhenMismatchedTypes)
{
	for (const auto *testJson : { "-1", "3.14", "\"123\"", "false", "{ }", "[ 123 ]" })
	{
		this->PrepareReader(testJson);
		uint16_t value = 7;
		EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(value));
		EXPECT_EQ(7, value);
	}
}

//-----------------------------------------------------------------------------

TYPED_TEST(JsonReaderTest, ReadInt32)
{
	int32_t value = -1;

	this->PrepareReader("\n\t -2147483648");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(std::numeric_limits<int32_t>::min(), value);

	this->PrepareReader("\n\t 2147483647");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(std::numeric_limits<int32_t>::max(), value);
}

TYPED_TEST(JsonReaderTest, ReadInt32ShouldReturnOverflow)
{
	for (const auto *testJson : { "-2147483649", "2147483648" })
	{
		this->PrepareReader(testJson);
		int32_t value = 7;
		EXPECT_EQ(BitSerializer::SerializationResult::Overflow, this->mJsonReader->ReadValue(value));
		EXPECT_EQ(7, value);
	}
}

TYPED_TEST(JsonReaderTest, ReadInt32ShouldReturnOverflowWithoutConsuming)
{
	this->PrepareReader("2147483648");
	int32_t value = 42;
	EXPECT_EQ(BitSerializer::SerializationResult::Overflow, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(42, value);
	EXPECT_EQ(0U, this->mJsonReader->GetPosition());

	int64_t wideValue = 0;
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(wideValue));
	EXPECT_EQ(2147483648LL, wideValue);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadInt32ShouldReturnMismatchWhenMismatchedTypes)
{
	for (const auto *testJson : { "3.14", "\"123\"", "false", "{ }", "[ 123 ]" })
	{
		this->PrepareReader(testJson);
		int32_t value = 7;
		EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(value));
		EXPECT_EQ(7, value);
	}
}

//-----------------------------------------------------------------------------

TYPED_TEST(JsonReaderTest, ReadUInt32)
{
	uint32_t value = 1;

	this->PrepareReader(" \n\t 4294967295");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(std::numeric_limits<uint32_t>::max(), value);
}

TYPED_TEST(JsonReaderTest, ReadUInt32ShouldReturnOverflow)
{
	uint32_t value = 7;
	this->PrepareReader("4294967296");
	EXPECT_EQ(BitSerializer::SerializationResult::Overflow, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(7, value);
}

TYPED_TEST(JsonReaderTest, ReadUInt32ShouldReturnMismatchWhenMismatchedType)
{
	for (const auto *testJson : { "-1", "3.14", "\"123\"", "false", "{ }", "[ 123 ]" })
	{
		this->PrepareReader(testJson);
		uint32_t value = 7;
		EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(value));
		EXPECT_EQ(7, value);
	}
}

//-----------------------------------------------------------------------------

TYPED_TEST(JsonReaderTest, ReadInt64)
{
	int64_t value = -1;

	this->PrepareReader("\n\t -9223372036854775808");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(std::numeric_limits<int64_t>::min(), value);

	this->PrepareReader("\n\t 9223372036854775807");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(std::numeric_limits<int64_t>::max(), value);
}

TYPED_TEST(JsonReaderTest, ReadInt64ShouldReturnOverflow)
{
	int64_t value = 7;
	this->PrepareReader("9223372036854775808");
	EXPECT_EQ(BitSerializer::SerializationResult::Overflow, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(7, value);
}

TYPED_TEST(JsonReaderTest, ReadInt64ShouldReturnMismatchWhenMismatchedTypes)
{
	for (const auto *testJson : { "3.14", "\"123\"", "false", "{ }", "[ 123 ]" })
	{
		this->PrepareReader(testJson);
		int64_t value = 7;
		EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(value));
		EXPECT_EQ(7, value);
	}
}

TYPED_TEST(JsonReaderTest, ReadInt64ShouldReturnMismatchWithoutConsuming)
{
	this->PrepareReader("3.14");
	int64_t int64 = 0x1020;
	EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(int64));
	EXPECT_EQ(0x1020, int64);
	EXPECT_EQ(0U, this->mJsonReader->GetPosition());

	double wideValue = 0;
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(wideValue));
	EXPECT_DOUBLE_EQ(3.14, wideValue);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

//-----------------------------------------------------------------------------

TYPED_TEST(JsonReaderTest, ReadUInt64)
{
	uint64_t value = 1;

	this->PrepareReader(" \n\t 18446744073709551615");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(std::numeric_limits<uint64_t>::max(), value);
}

TYPED_TEST(JsonReaderTest, ReadUInt64ShouldReturnOverflow)
{
	uint64_t value = 7;
	this->PrepareReader("18446744073709551616");
	EXPECT_EQ(BitSerializer::SerializationResult::Overflow, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(7, value);
}

TYPED_TEST(JsonReaderTest, ReadUInt64ShouldReturnMismatchWhenMismatchedTypes)
{
	for (const auto *testJson : { "-1", "\"123\"", "false", "{ }", "[ 123 ]" })
	{
		this->PrepareReader(testJson);
		uint64_t value = 7;
		EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(value));
		EXPECT_EQ(7, value);
	}
}

TYPED_TEST(JsonReaderTest, ReadUInt64ShouldReturnMismatchWithoutConsuming)
{
	uint64_t uInt64 = 123;
	this->PrepareReader("3.14");
	EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(uInt64));
	EXPECT_EQ(123, uInt64);
	EXPECT_EQ(0U, this->mJsonReader->GetPosition());

	double wideValue = 0;
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(wideValue));
	EXPECT_DOUBLE_EQ(3.14, wideValue);
}

TYPED_TEST(JsonReaderTest, ReadUInt64ShouldReturnMismatchWhenNegative)
{
	uint64_t uInt64 = 123;
	this->PrepareReader("-1");
	EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(uInt64));
	EXPECT_EQ(123, uInt64);
	EXPECT_EQ(0U, this->mJsonReader->GetPosition());

	int64_t signedValue = 0;
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(signedValue));
	EXPECT_EQ(-1, signedValue);
}

TYPED_TEST(JsonReaderTest, ReadFixedTypeShouldReturnMismatch)
{
	this->PrepareReader("\"text\"");
	long long value = 42;
	EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(42, value);
	EXPECT_FALSE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadUInt64ShouldThrowExceptionWhenEmptyJson)
{
	uint64_t uInt64;
	this->PrepareReader("");

	BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->mJsonReader->ReadValue(uInt64);
	});
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(0, ex.offset);
}

//-----------------------------------------------------------------------------
// Tests of reading char
//-----------------------------------------------------------------------------
TYPED_TEST(JsonReaderTest, ReadChar)
{
	char value{};
	this->PrepareReader("65");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ('A', value);
}

//-----------------------------------------------------------------------------
// Tests of reading floating types
//-----------------------------------------------------------------------------
TYPED_TEST(JsonReaderTest, ReadFloat)
{
	this->PrepareReader("\n\t 3.14");
	float value{};

	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_FLOAT_EQ(3.14f, value);
}

TYPED_TEST(JsonReaderTest, ReadFloatShouldReturnMismatchWhenMismatchedTypes)
{
	for (const auto *testJson : { "\"123\"", "false", "true", "{ }", "[ 123 ]" })
	{
		this->PrepareReader(testJson);
		float value = 7.f;
		EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(value));
		EXPECT_EQ(7.f, value);
	}
}

TYPED_TEST(JsonReaderTest, ReadFloatShouldThrowExceptionWhenEmptyJson)
{
	float value;
	this->PrepareReader("");

	BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->mJsonReader->ReadValue(value);
	});
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(0, ex.offset);
}

//-----------------------------------------------------------------------------

TYPED_TEST(JsonReaderTest, ReadDouble)
{
	this->PrepareReader("\n\t 3.141592654");
	double value{};

	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_DOUBLE_EQ(3.141592654, value);
}

#if BITSERIALIZER_HAS_FLOAT_FROM_CHARS == 0
TYPED_TEST(JsonReaderTest, ReadDoubleShouldUseDotInCommaLocale)
{
	ScopedLocale locale;
	if (!ScopedLocale::TrySetComma()) {
		GTEST_SKIP() << "No locale with a comma decimal separator is available";
	}

	double value{};
	this->PrepareReader("1.5");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_DOUBLE_EQ(1.5, value);
}
#endif

TYPED_TEST(JsonReaderTest, ReadDoubleShouldReturnMismatchWhenMismatchedTypes)
{
	for (const auto *testJson : { "\"123\"", "false", "true", "{ }", "[ 123 ]" })
	{
		this->PrepareReader(testJson);
		double value = 7.0;
		EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(value));
		EXPECT_DOUBLE_EQ(7.0, value);
	}
}

TYPED_TEST(JsonReaderTest, ReadDoubleShouldReturnOverflowWithoutConsuming)
{
	this->PrepareReader("1e400");
	double value = 42.0;
	EXPECT_EQ(BitSerializer::SerializationResult::Overflow, this->mJsonReader->ReadValue(value));
	EXPECT_DOUBLE_EQ(42.0, value);
	EXPECT_EQ(0U, this->mJsonReader->GetPosition());
	EXPECT_FALSE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadDoubleShouldThrowExceptionWhenEmptyJson)
{
	double value;
	this->PrepareReader("");

	BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->mJsonReader->ReadValue(value);
	});
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(0, ex.offset);
}

TYPED_TEST(JsonReaderTest, ReadLongDouble)
{
	long double value{};
	this->PrepareReader("1.5");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	GTestExpectEq(1.5L, value);
}

//-----------------------------------------------------------------------------
// Tests of the strict JSON number grammar (RFC 8259)
//-----------------------------------------------------------------------------
TYPED_TEST(JsonReaderTest, ReadNumber)
{
	this->PrepareReader("1e5");
	double doubleValue{};
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(doubleValue));
	EXPECT_DOUBLE_EQ(100000.0, doubleValue);

	this->PrepareReader("-1.5E-2");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(doubleValue));
	EXPECT_DOUBLE_EQ(-0.015, doubleValue);

	this->PrepareReader("-0");
	int32_t intValue{};
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(intValue));
	EXPECT_EQ(0, intValue);

	this->PrepareReader("2147483647");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(intValue));
	EXPECT_EQ(std::numeric_limits<int32_t>::max(), intValue);
}

TYPED_TEST(JsonReaderTest, ReadIntegerShouldReturnMismatchWhenNumberIsFloat)
{
	for (const auto *testJson : { "1e5", "1E5", "1.0" })
	{
		this->PrepareReader(testJson);
		int32_t value = 7;
		EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(value));
		EXPECT_EQ(7, value);
		EXPECT_FALSE(this->mJsonReader->IsEnd());
	}
}

TYPED_TEST(JsonReaderTest, ReadNumberShouldThrowExceptionWhenMalformed)
{
	const auto expectParsingError = [this](const char* testJson, size_t expectedOffset, auto& value)
	{
		this->PrepareReader(testJson);
		const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
			this->mJsonReader->ReadValue(value);
		});
		EXPECT_EQ(1U, ex.line);
		EXPECT_EQ(expectedOffset, ex.offset);
	};

	int32_t intValue{};
	expectParsingError("0x10", 1, intValue);
	expectParsingError("007", 1, intValue);
	expectParsingError("12abc", 2, intValue);
	expectParsingError("1.x", 2, intValue);
	expectParsingError("1e+x", 3, intValue);
	expectParsingError("-", 1, intValue);
	expectParsingError("+5", 0, intValue);

	double doubleValue{};
	expectParsingError(".5", 0, doubleValue);
	expectParsingError("Infinity", 0, doubleValue);
	expectParsingError("NaN", 0, doubleValue);
	expectParsingError("+5.0", 0, doubleValue);
	expectParsingError("1.", 2, doubleValue);
	expectParsingError("1e", 2, doubleValue);
	expectParsingError("1e+", 3, doubleValue);
	expectParsingError("01.5", 1, doubleValue);
	expectParsingError("1.x", 2, doubleValue);
	expectParsingError("1e+x", 3, doubleValue);
	expectParsingError("0x10", 1, doubleValue);
	expectParsingError("1.2.3", 3, doubleValue);
}

TYPED_TEST(JsonReaderTest, ReadNumberShouldReturnOverflowWhenTooLong)
{
	this->PrepareReader(std::string(100, '9'));
	int32_t value = 7;
	EXPECT_EQ(BitSerializer::SerializationResult::Overflow, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(7, value);
	EXPECT_FALSE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadNumberAtChunkBoundary)
{
	// The stream reader internally reads in 1024-byte chunks; make the number straddle the boundary.
	const std::string testJson = std::string(1022, ' ') + "12345";
	this->PrepareReader(testJson);
	int32_t value{};
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(12345, value);
}

#if BITSERIALIZER_HAS_FLOAT_FROM_CHARS
TYPED_TEST(JsonReaderTest, ReadLongFloatAtChunkBoundary)
{
	const std::string testJson = "1." + std::string(70, '0') + "1";
	this->PrepareReader(testJson);
	double value{};
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_DOUBLE_EQ(1.0, value);
}
#endif

//-----------------------------------------------------------------------------
// Tests of reading strings
//-----------------------------------------------------------------------------
TYPED_TEST(JsonReaderTest, ReadString)
{
	std::string_view actualStr;

	// Empty string
	this->PrepareReader(R"("")");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ("", actualStr);

	// ASCII string with spaces
	this->PrepareReader(R"(	 "  Hello world!  "		)");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ("  Hello world!  ", actualStr);

	// String with digits and symbols
	this->PrepareReader(R"("123!@#$%^&*()_+-=[]{}|;:,.<>?")");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ("123!@#$%^&*()_+-=[]{}|;:,.<>?", actualStr);
}

TYPED_TEST(JsonReaderTest, ReadStringWithEscapedQuotes)
{
	std::string_view actualStr;

	this->PrepareReader(R"("He said \"Hello\"")");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ(R"(He said "Hello")", actualStr);
}

TYPED_TEST(JsonReaderTest, ReadStringWithEscapeSequences)
{
	std::string_view actualStr;

	// Backslashes
	this->PrepareReader(R"("C:\\Windows\\System32")");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ(R"(C:\Windows\System32)", actualStr);

	// Common escape sequences
	this->PrepareReader(R"("Line1\nLine2\tTabbed\rEnd")");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ("Line1\nLine2\tTabbed\rEnd", actualStr);

	// Forward slashes (optional in JSON)
	this->PrepareReader(R"("https:\/\/example.com")");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ("https://example.com", actualStr);

	// Mixed escapes
	this->PrepareReader(R"("\"\\\/\b\f\n\r\t")");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ("\"\\/\b\f\n\r\t", actualStr);
}

TYPED_TEST(JsonReaderTest, ReadStringDirectlyToStdString)
{
	std::string actualStr = "stale value";

	this->PrepareReader(R"("Line1\nLine2\tEnd")");
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ("Line1\nLine2\tEnd", actualStr);
}

TYPED_TEST(JsonReaderTest, ReadUnescapedStringDirectlyToStdString)
{
	std::string actualStr = "stale value";

	this->PrepareReader(R"("plain text")");
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ("plain text", actualStr);
}

TYPED_TEST(JsonReaderTest, ReadStringDirectlyToStdStringShouldReturnMismatchWhenMismatchedTypes)
{
	std::string actualStr = "stale value";
	this->PrepareReader("true");

	EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ("stale value", actualStr);
	EXPECT_FALSE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadStringWithUnicodeEscape)
{
	std::string_view actualStr;

	// ASCII
	this->PrepareReader(R"("\u0041")");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ("A", actualStr);

	// non-ASCII
	this->PrepareReader(R"("\u00E9")");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ(UTF8("é"), actualStr);

	// Multiple unicode escapes
	this->PrepareReader(R"("\u03B1\u03B2\u03B3")");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ(UTF8("αβγ"), actualStr);
}

TYPED_TEST(JsonReaderTest, ReadStringWithLowercaseHexDigitsInUnicodeEscape)
{
	for (const auto format : { BitSerializer::ArchiveType::Json, BitSerializer::ArchiveType::Jsonc })
	{
		SCOPED_TRACE(format == BitSerializer::ArchiveType::Json ? "Json" : "Jsonc");
		std::string_view actualStr;

		this->PrepareReaderWithFeatures(R"("\u007e")", format);
		ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
		EXPECT_EQ("~", actualStr);

		this->PrepareReaderWithFeatures(R"("\u00ff")", format);
		ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
		EXPECT_EQ(UTF8("\u00FF"), actualStr);

		this->PrepareReaderWithFeatures(R"("\u0abc")", format);
		ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
		EXPECT_EQ(UTF8("\u0ABC"), actualStr);

		this->PrepareReaderWithFeatures(R"("\ud83d\ude00")", format);
		ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
		EXPECT_EQ(UTF8("\U0001F600"), actualStr);
	}
}

TYPED_TEST(JsonReaderTest, ReadStringShouldThrowExceptionWhenUnescapedControlCharacter)
{
	for (int code = 0; code < 0x20; ++code)
	{
		std::string json = "\"a";
		json.push_back(static_cast<char>(code));
		json += "b\"";
		this->PrepareReader(json);

		std::string_view actualStr;
		BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
			this->mJsonReader->ReadValue(actualStr);
		});
		// A raw NUL makes the stream encoding detector choose UTF-16/32 (it sees zero bytes),
		// so stream input is rejected earlier with a different error; it must still be rejected.
		if (code != 0)
		{
			EXPECT_EQ(1, ex.line) << "control code: " << code;
			EXPECT_EQ(2, ex.offset) << "control code: " << code;
			EXPECT_STREQ("Parsing error: Unescaped control character in string literal", ex.what());
		}
	}
}

TYPED_TEST(JsonReaderTest, ReadStringShouldThrowExceptionWhenUnescapedControlCharacterAfterEscape)
{
	for (int code = 0; code < 0x20; ++code)
	{
		std::string json = R"("a\n)";
		json.push_back(static_cast<char>(code));
		json += R"(b")";
		this->PrepareReader(json);

		std::string_view actualStr;
		BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
			this->mJsonReader->ReadValue(actualStr);
		});
		// See the comment in the previous test about a raw NUL byte.
		if (code != 0)
		{
			EXPECT_EQ(1, ex.line) << "control code: " << code;
			EXPECT_EQ(4, ex.offset) << "control code: " << code;
			EXPECT_STREQ("Parsing error: Unescaped control character in string literal", ex.what());
		}
	}
}

TYPED_TEST(JsonReaderTest, ReadStringShouldThrowExceptionWhenUnexpectedEndInEscapeSequence)
{
	this->PrepareReader(R"("\)");
	std::string_view actualStr;
	BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->mJsonReader->ReadValue(actualStr);
	});
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(2, ex.offset);
	EXPECT_STREQ("Parsing error: Unexpected end of input in string escape sequence", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadStringShouldThrowExceptionWhenInvalidEscapeSequence)
{
	this->PrepareReader(R"("\w)");
	std::string_view actualStr;
	BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->mJsonReader->ReadValue(actualStr);
	});
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(2, ex.offset);
	EXPECT_STREQ("Parsing error: Invalid escape sequence", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadStringShouldThrowExceptionWhenInvalidUnicodePrefix)
{
	this->PrepareReader(R"("\x00E9")");
	std::string_view actualStr;
	BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->mJsonReader->ReadValue(actualStr);
	});
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(2, ex.offset);
	EXPECT_STREQ("Parsing error: Invalid escape sequence", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadStringShouldThrowExceptionWhenIncompleteUnicodeSequence)
{
	this->PrepareReader(R"("\u00E")");
	std::string_view actualStr;
	BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->mJsonReader->ReadValue(actualStr);
	});
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(6, ex.offset);
	EXPECT_STREQ("Parsing error: Invalid hex digit in \\u escape", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadStringShouldThrowExceptionWhenUnexpectedEndInUnicodeSequence)
{
	this->PrepareReader(R"("\u00E)");
	std::string_view actualStr;
	BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->mJsonReader->ReadValue(actualStr);
	});
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(2, ex.offset);
	EXPECT_STREQ("Parsing error: Unexpected end of input in string escape sequence", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadStringShouldThrowExceptionWhenInvalidInvalidHexDigit)
{
	this->PrepareReader(R"("\u00EG")");
	std::string_view actualStr;
	BitSerializer::ParsingException ex2 = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->mJsonReader->ReadValue(actualStr);
	});
	EXPECT_EQ(1, ex2.line);
	EXPECT_EQ(6, ex2.offset);
	EXPECT_STREQ("Parsing error: Invalid hex digit in \\u escape", ex2.what());
}

TYPED_TEST(JsonReaderTest, ReadStringWithSurrogatePairs)
{
	std::string_view actualStr;
	this->PrepareReader(R"("\uD83D\uDE00test\uD83D\uDE00")");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ(UTF8("😀test😀"), actualStr);
}

TYPED_TEST(JsonReaderTest, ReadStringWithMultipleSurrogatePairs)
{
	std::string_view actualStr;
	this->PrepareReader(R"("\uD83D\uDE00\uD83D\uDE01\uD83D\uDE02")");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ(UTF8("😀😁😂"), actualStr);
}

TYPED_TEST(JsonReaderTest, ReadStringWithSurrogatePairAndEscapes)
{
	std::string_view actualStr;
	this->PrepareReader(R"("hello\n\uD83D\uDE00\tworld")");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ(UTF8("hello\n😀\tworld"), actualStr);
}

TYPED_TEST(JsonReaderTest, ReadStringWithHighBmpUnicodeEscape)
{
	std::string_view actualStr;
	this->PrepareReader(R"("\uFFFD")");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ(UTF8("\uFFFD"), actualStr);
}

TYPED_TEST(JsonReaderTest, ReadStringWithBomUnicodeEscape)
{
	std::string_view actualStr;
	this->PrepareReader(R"("\uFEFF")");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ(UTF8("\uFEFF"), actualStr);
}

TYPED_TEST(JsonReaderTest, ReadStringWithNullUnicodeEscape)
{
	std::string_view actualStr;
	this->PrepareReader(R"("\u0000")");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ(std::string_view("\0", 1), actualStr);
}

TYPED_TEST(JsonReaderTest, ReadStringShouldThrowExceptionWhenLoneLowSurrogate)
{
	std::string_view actualStr;
	BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->PrepareReader(R"("\uDC00test")");
		this->mJsonReader->ReadValue(actualStr);
	});
	EXPECT_STREQ("Parsing error: Invalid surrogate pair", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadStringShouldThrowExceptionWhenHighSurrogateFollowedByHigh)
{
	std::string_view actualStr;
	BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->PrepareReader(R"("\uD800\uD800")");
		this->mJsonReader->ReadValue(actualStr);
	});
	EXPECT_STREQ("Parsing error: Invalid low surrogate", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadStringShouldThrowExceptionWhenHighSurrogateNotFollowedByUnicode)
{
	std::string_view actualStr;
	BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->PrepareReader(R"("\uD800test")");
		this->mJsonReader->ReadValue(actualStr);
	});
	EXPECT_STREQ("Parsing error: Incomplete surrogate pair", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadStringShouldThrowExceptionWhenHighSurrogateFollowedByLongNonUnicodeText)
{
	std::string_view actualStr;
	BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->PrepareReader(R"("\uD800x12345678")");
		this->mJsonReader->ReadValue(actualStr);
	});
	EXPECT_STREQ("Parsing error: Incomplete surrogate pair", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadStringShouldThrowExceptionWhenHighSurrogateAtEndOfString)
{
	std::string_view actualStr;
	BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->PrepareReader(R"("\uD800")");
		this->mJsonReader->ReadValue(actualStr);
	});
	EXPECT_STREQ("Parsing error: Incomplete surrogate pair", ex.what());
}

//-----------------------------------------------------------------------------
// Tests of reading long strings (larger than the internal read chunk)
//-----------------------------------------------------------------------------
constexpr size_t chunkSize = BitSerializer::Convert::Utf::EncodedStreamReader<char>::DefaultChunkSize;

TYPED_TEST(JsonReaderTest, ReadLongString)
{
	const std::string expectedValue = this->GenTestString(chunkSize * 5);
	std::string_view actualStr;
	this->PrepareReader("\"" + expectedValue + "\"");
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ(expectedValue, actualStr);
}

TYPED_TEST(JsonReaderTest, ReadLongStringWithEscapeAtChunkBoundary)
{
	// Place an escape sequence exactly on the boundary of the internal read chunk
	const std::string prefix = this->GenTestString(chunkSize - 4);
	std::string testJson = "\"" + prefix + "\\u0041" + this->GenTestString(chunkSize) + "\"";
	std::string_view actualStr;
	this->PrepareReader(testJson);
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ(prefix + "A" + this->GenTestString(chunkSize), actualStr);
}

TYPED_TEST(JsonReaderTest, ReadLongStringWithSurrogatePairAtChunkBoundary)
{
	const std::string prefix = this->GenTestString(chunkSize - 4);
	std::string testJson = "\"" + prefix + "\\uD83D\\uDE00" + this->GenTestString(chunkSize) + "\"";
	std::string_view actualStr;
	this->PrepareReader(testJson);
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ(prefix + UTF8("😀") + this->GenTestString(chunkSize), actualStr);
}

TYPED_TEST(JsonReaderTest, ReadLongStringWithEscapedQuoteAtChunkBoundary)
{
	// The escaped quote starts at the very last byte of the internal read chunk
	const std::string prefix = this->GenTestString(chunkSize - 2);
	std::string testJson = "\"" + prefix + "\\\"" + this->GenTestString(chunkSize) + "\"";
	std::string_view actualStr;
	this->PrepareReader(testJson);
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ(prefix + "\"" + this->GenTestString(chunkSize), actualStr);
}

TYPED_TEST(JsonReaderTest, ReadLongStringWithMultipleEscapes)
{
	std::string testJson = "\"";
	std::string expected;
	for (int i = 0; i < 10; ++i)
	{
		const std::string part = this->GenTestString(300);
		testJson += part + "\\n\\u0041";
		expected += part + "\n" + "A";
	}
	testJson += "\"";
	std::string_view actualStr;
	this->PrepareReader(testJson);
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ(expected, actualStr);
}

TYPED_TEST(JsonReaderTest, ReadLongEscapedStringDirectlyToStdStringAtChunkBoundary)
{
	const std::string prefix = this->GenTestString(chunkSize - 4);
	const std::string suffix = this->GenTestString(chunkSize);
	std::string actualStr = "stale value";

	this->PrepareReader("\"" + prefix + "\\u0041" + suffix + "\"");
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ(prefix + "A" + suffix, actualStr);
}

TYPED_TEST(JsonReaderTest, ReadLongStringShouldThrowExceptionWhenNoCloseQuotes)
{
	const std::string testJson = "\"" + this->GenTestString(chunkSize * 5);
	this->PrepareReader(testJson);
	std::string_view actualStr;
	BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->mJsonReader->ReadValue(actualStr);
	});
	EXPECT_STREQ("Parsing error: Unterminated string literal", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadStringShouldThrowExceptionWhenEndsAfterEscapeSequence)
{
	this->PrepareReader("\"a\\n");
	std::string_view actualStr;
	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->mJsonReader->ReadValue(actualStr);
	});
	EXPECT_STREQ("Parsing error: Unterminated string literal", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadLongStringShouldThrowExceptionWhenNoCloseQuoteAfterEscape)
{
	const std::string testJson = "\"a\\n" + this->GenTestString(chunkSize * 2);
	this->PrepareReader(testJson);
	std::string_view actualStr;
	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->mJsonReader->ReadValue(actualStr);
	});
	EXPECT_STREQ("Parsing error: Unterminated string literal", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadStringShouldThrowExceptionWhenEmptyJson)
{
	std::string_view actualStr;
	this->PrepareReader("");

	BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
		this->mJsonReader->ReadValue(actualStr);
	});
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(0, ex.offset);
	EXPECT_STREQ("Parsing error: No more values to read", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadStringShouldReturnMismatchWhenMismatchedTypes)
{
	for (const auto *testJson : { "123", "false", "true", "{ }", "[ 123 ]" })
	{
		this->PrepareReader(testJson);
		std::string_view actualStr = "stale";
		EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->ReadValue(actualStr));
		EXPECT_EQ("stale", actualStr);
		EXPECT_FALSE(this->mJsonReader->IsEnd());
	}
}

TYPED_TEST(JsonReaderTest, ReadStringShouldReturnNullForNull)
{
	this->PrepareReader("null");
	std::string_view actualStr = "stale";
	EXPECT_EQ(BitSerializer::SerializationResult::Null, this->mJsonReader->ReadValue(actualStr));
	EXPECT_EQ("stale", actualStr);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

//-----------------------------------------------------------------------------
// Tests of reading arrays
//-----------------------------------------------------------------------------
TYPED_TEST(JsonReaderTest, ReadArrayWithEmptySize)
{
	this->PrepareReader("[]");
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
	EXPECT_TRUE(this->mJsonReader->IsArrayEnd());
	this->mJsonReader->CloseArray(true);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadArrayWithPrimitives)
{
	std::string testJson = R"([true, false, 123456789, 3.14, "text", null])";
	this->PrepareReader(testJson);
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
	ASSERT_FALSE(this->mJsonReader->IsArrayEnd());
	ASSERT_FALSE(this->mJsonReader->IsEnd());

	// Read boolean
	bool boolean = false;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(boolean));
	EXPECT_TRUE(boolean);
	this->mJsonReader->ReadValueSeparator();
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(boolean));
	EXPECT_FALSE(boolean);
	ASSERT_FALSE(this->mJsonReader->IsArrayEnd());
	this->mJsonReader->ReadValueSeparator();

	// Read integer
	int64_t integer = 0;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(integer));
	EXPECT_EQ(123456789, integer);
	ASSERT_FALSE(this->mJsonReader->IsArrayEnd());
	this->mJsonReader->ReadValueSeparator();

	// Read floating
	float number = 0.f;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(number));
	EXPECT_EQ(3.14f, number);
	ASSERT_FALSE(this->mJsonReader->IsArrayEnd());
	this->mJsonReader->ReadValueSeparator();

	// Read string
	std::string_view str;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(str));
	EXPECT_EQ("text", str);
	ASSERT_FALSE(this->mJsonReader->IsArrayEnd());
	this->mJsonReader->ReadValueSeparator();

	// Read null value
	std::nullptr_t nullValue;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(nullValue));

	// Check for correct handling of the end of array
	ASSERT_TRUE(this->mJsonReader->IsArrayEnd());
	this->mJsonReader->CloseArray(true);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadArrayOfArrays)
{
	std::string testJson = R"([
	[1, "test"],
	[true]
])";
	this->PrepareReader(testJson);
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());

	// Read 1st element - child array
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
	int64_t integer = 0;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(integer));
	this->mJsonReader->ReadValueSeparator();
	EXPECT_EQ(1, integer);

	std::string_view str;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(str));
	EXPECT_EQ("test", str);
	this->mJsonReader->CloseArray(true);

	// Read 2nd element - child array
	this->mJsonReader->ReadValueSeparator();
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
	bool boolean = false;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(boolean));
	EXPECT_TRUE(boolean);
	this->mJsonReader->CloseArray(true);

	// Check for correct handling of the end of array
	this->mJsonReader->CloseArray(true);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
	EXPECT_EQ(4, this->mJsonReader->GetLineNumber());
}

TYPED_TEST(JsonReaderTest, ReadArrayOfObjects)
{
	std::string testJson = R"([
	{},
	{
		"key1": 1,
		"key2": "test"
	}
])";
	this->PrepareReader(testJson);
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
	ASSERT_FALSE(this->mJsonReader->IsArrayEnd());

	// Read 1st element - object (empty)
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
	ASSERT_TRUE(this->mJsonReader->IsObjectEnd());
	this->mJsonReader->CloseObject(true);
	this->mJsonReader->ReadValueSeparator();

	// Read 2nd element - object with two key/value pairs
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
	std::string_view key;
	this->mJsonReader->ReadKey(key);
	EXPECT_EQ("key1", key);
	int integer = 0;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(integer));
	EXPECT_EQ(1, integer);

	this->mJsonReader->ReadValueSeparator();
	this->mJsonReader->ReadKey(key);
	EXPECT_EQ("key2", key);
	std::string_view value;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ("test", value);
	this->mJsonReader->CloseObject(true);

	// Check for correct handling of the end of array
	ASSERT_TRUE(this->mJsonReader->IsArrayEnd());
	this->mJsonReader->CloseArray(false);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, OpenArrayShouldThrowExceptionWhenEmptyJson)
{
	this->PrepareReader("");
	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::OpenArray, this->mJsonReader);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(0, ex.offset);
	EXPECT_STREQ("Parsing error: No more values to read", ex.what());
}

TYPED_TEST(JsonReaderTest, OpenArrayShouldReturnMismatchWhenMismatchedTypes)
{
	for (const auto *testJson : { "true", "3.14", "{ }" })
	{
		this->PrepareReader(testJson);
		EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->OpenArray());
		EXPECT_EQ(0U, this->mJsonReader->GetPosition());
	}
}

TYPED_TEST(JsonReaderTest, OpenArrayShouldReturnMismatchWithoutConsuming)
{
	this->PrepareReader(R"({"key": "value"})");
	EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->OpenArray());
	EXPECT_EQ(0U, this->mJsonReader->GetPosition());
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
}

TYPED_TEST(JsonReaderTest, CloseArrayShouldSkipRemainingElements)
{
	std::string testJson = R"([true, 123456789, 3.14, "text", null])";
	this->PrepareReader(testJson);
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
	this->mJsonReader->CloseArray(false);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, CloseArrayShouldThrowExceptionWhenMissingCloseBracket)
{
	this->PrepareReader("[");
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::CloseArray, this->mJsonReader, false);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(1, ex.offset);
	EXPECT_STREQ("Parsing error: Missing closing bracket ']' at end of source JSON", ex.what());
}

TYPED_TEST(JsonReaderTest, CloseArrayShouldThrowExceptionWhenRedundantCommaBeforeBracket)
{
	this->PrepareReader("[,]");
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::CloseArray, this->mJsonReader, false);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(1, ex.offset);
	EXPECT_STREQ("Parsing error: Unexpected character while skipping value", ex.what());
}

TYPED_TEST(JsonReaderTest, CloseArrayShouldThrowExceptionWhenMissingCommaBetweenElements)
{
	this->PrepareReader(R"([
	true
	false
])");
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::CloseArray, this->mJsonReader, false);
	EXPECT_EQ(3, ex.line);
	EXPECT_EQ(9, ex.offset);
	EXPECT_STREQ("Parsing error: Missing a comma between elements", ex.what());
}

TYPED_TEST(JsonReaderTest, IsArrayEndShouldThrowExceptionWhenMissingCloseBracket)
{
	this->PrepareReader("[");
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::IsArrayEnd, this->mJsonReader);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(1, ex.offset);
	EXPECT_STREQ("Parsing error: Missing closing bracket ']' at end of array JSON", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadValueSeparatorShouldThrowExceptionWhenMissingComma)
{
	this->PrepareReader("[true false]");
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
	bool value;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::ReadValueSeparator, this->mJsonReader);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(6, ex.offset);
	EXPECT_STREQ("Parsing error: Missing a comma between elements", ex.what());
}

//-----------------------------------------------------------------------------
// Tests of reading objects
//-----------------------------------------------------------------------------
TYPED_TEST(JsonReaderTest, ReadObjectWithEmptySize)
{
	this->PrepareReader("{}");
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
	EXPECT_TRUE(this->mJsonReader->IsObjectEnd());
	this->mJsonReader->CloseObject(true);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadObjectWithPrimitives)
{
	std::string testJson = R"({
	"key1": true,
	"key2": -123456789,
	"key3": 3.14,
	"key4": "text",
	"key5": null
})";
	this->PrepareReader(testJson);
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
	ASSERT_FALSE(this->mJsonReader->IsObjectEnd());
	ASSERT_FALSE(this->mJsonReader->IsEnd());

	// Read boolean
	std::string_view key;
	this->mJsonReader->ReadKey(key);
	EXPECT_EQ("key1", key);
	bool boolean = false;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(boolean));
	EXPECT_TRUE(boolean);
	ASSERT_FALSE(this->mJsonReader->IsObjectEnd());
	this->mJsonReader->ReadValueSeparator();

	// Read integer
	this->mJsonReader->ReadKey(key);
	EXPECT_EQ("key2", key);
	int64_t integer;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(integer));
	EXPECT_EQ(-123456789, integer);
	ASSERT_FALSE(this->mJsonReader->IsObjectEnd());
	this->mJsonReader->ReadValueSeparator();

	// Read floating
	this->mJsonReader->ReadKey(key);
	EXPECT_EQ("key3", key);
	float number;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(number));
	EXPECT_EQ(3.14f, number);
	ASSERT_FALSE(this->mJsonReader->IsObjectEnd());
	this->mJsonReader->ReadValueSeparator();

	// Read string
	this->mJsonReader->ReadKey(key);
	EXPECT_EQ("key4", key);
	std::string_view str;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(str));
	EXPECT_EQ("text", str);
	ASSERT_FALSE(this->mJsonReader->IsObjectEnd());
	this->mJsonReader->ReadValueSeparator();

	// Read null value
	this->mJsonReader->ReadKey(key);
	EXPECT_EQ("key5", key);
	std::nullptr_t nullValue;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(nullValue));

	// Check for correct handling of the end of object
	ASSERT_TRUE(this->mJsonReader->IsObjectEnd());
	this->mJsonReader->CloseObject(true);
	EXPECT_EQ(7, this->mJsonReader->GetLineNumber());
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadObjectWithChildArray)
{
	std::string testJson = R"({
	"key1": true,
	"key2": [1, 2]
})";
	this->PrepareReader(testJson);
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
	ASSERT_FALSE(this->mJsonReader->IsObjectEnd());
	ASSERT_FALSE(this->mJsonReader->IsEnd());

	// Read boolean
	std::string_view key;
	this->mJsonReader->ReadKey(key);
	EXPECT_EQ("key1", key);
	bool boolean = false;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(boolean));
	EXPECT_TRUE(boolean);
	ASSERT_FALSE(this->mJsonReader->IsObjectEnd());

	// Read child array
	this->mJsonReader->ReadValueSeparator();
	this->mJsonReader->ReadKey(key);
	EXPECT_EQ("key2", key);
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
	int integer;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(integer));
	EXPECT_EQ(1, integer);
	this->mJsonReader->ReadValueSeparator();
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(integer));
	EXPECT_EQ(2, integer);
	this->mJsonReader->CloseArray(false);

	// Check for correct handling of the end of object
	ASSERT_TRUE(this->mJsonReader->IsObjectEnd());
	this->mJsonReader->CloseObject(true);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadObjectWithChildObject)
{
	std::string testJson = R"({
	"key1": {
		"k1": true,
		"k2": -1
	},
	"key2": "test"
})";
	this->PrepareReader(testJson);
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
	ASSERT_FALSE(this->mJsonReader->IsObjectEnd());

	// Read child object
	std::string_view key;
	this->mJsonReader->ReadKey(key);
	EXPECT_EQ("key1", key);
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());

	// Read boolean
	ASSERT_FALSE(this->mJsonReader->IsObjectEnd());
	this->mJsonReader->ReadKey(key);
	EXPECT_EQ("k1", key);
	bool boolean;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(boolean));
	EXPECT_TRUE(boolean);
	this->mJsonReader->ReadValueSeparator();

	// Read integer
	ASSERT_FALSE(this->mJsonReader->IsObjectEnd());
	this->mJsonReader->ReadKey(key);
	EXPECT_EQ("k2", key);
	int integer = 0;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(integer));
	EXPECT_EQ(-1, integer);

	// Check for correct handling of the end of child object
	ASSERT_TRUE(this->mJsonReader->IsObjectEnd());
	this->mJsonReader->CloseObject(true);

	// Read string from root object
	ASSERT_FALSE(this->mJsonReader->IsObjectEnd());
	this->mJsonReader->ReadValueSeparator();
	this->mJsonReader->ReadKey(key);
	EXPECT_EQ("key2", key);
	std::string_view str;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(str));
	EXPECT_EQ("test", str);

	// Check for correct handling of the end of object
	ASSERT_TRUE(this->mJsonReader->IsObjectEnd());
	this->mJsonReader->CloseObject(true);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, OpenObjectShouldThrowExceptionEmptyJson)
{
	this->PrepareReader("");

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::OpenObject, this->mJsonReader);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(0, ex.offset);
	EXPECT_STREQ("Parsing error: No more values to read", ex.what());
}

TYPED_TEST(JsonReaderTest, OpenObjectShouldReturnMismatchWhenMismatchedTypes)
{
	for (const auto *testJson : { "true", "3.14", "[ ]" })
	{
		this->PrepareReader(testJson);
		EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->OpenObject());
		EXPECT_EQ(0U, this->mJsonReader->GetPosition());
	}
}

TYPED_TEST(JsonReaderTest, OpenObjectShouldReturnMismatchWithoutConsuming)
{
	this->PrepareReader(R"([1,2,3])");
	EXPECT_EQ(BitSerializer::SerializationResult::Mismatch, this->mJsonReader->OpenObject());
	EXPECT_EQ(0U, this->mJsonReader->GetPosition());
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
}

TYPED_TEST(JsonReaderTest, OpenObjectKeyShouldThrowExceptionWhenInvalidKey)
{
	this->PrepareReader(R"({ key: "value"})");
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
	std::string_view key;

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::ReadKey, this->mJsonReader, key);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(2, ex.offset);
	EXPECT_STREQ("Parsing error: Expected string for JSON object key", ex.what());
}

TYPED_TEST(JsonReaderTest, OpenObjectKeyShouldThrowExceptionWhenMissingColon)
{
	this->PrepareReader(R"({ "key" "value"})");
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
	std::string_view key;

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::ReadKey, this->mJsonReader, key);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(8, ex.offset);
	EXPECT_STREQ("Parsing error: Missing a colon between key and value", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadObjectKeyShouldThrowExceptionWhenIsNotString)
{
	this->PrepareReader(R"({ 1: "value"})");
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
	std::string_view key;

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::ReadKey, this->mJsonReader, key);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(2, ex.offset);
	EXPECT_STREQ("Parsing error: Expected string for JSON object key", ex.what());
}

TYPED_TEST(JsonReaderTest, CloseObjectShouldSkipRemainingElements)
{
	std::string testJson = R"({
	"key1": true,
	"key2": -123456789,
	"key3": 3.14,
	"key4": "text",
	"key5": null
})";
	this->PrepareReader(testJson);
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
	this->mJsonReader->CloseObject(false);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, CloseObjectShouldThrowExceptionWhenMissingCloseBracket)
{
	this->PrepareReader("{");
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::CloseObject, this->mJsonReader, false);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(1, ex.offset);
	EXPECT_STREQ("Parsing error: Missing closing bracket '}' at end of source JSON", ex.what());
}

TYPED_TEST(JsonReaderTest, CloseObjectShouldThrowExceptionWhenRedundantCommaBeforeBracket)
{
	this->PrepareReader("{,}");
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::CloseObject, this->mJsonReader, false);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(1, ex.offset);
	EXPECT_STREQ("Parsing error: Unexpected character while skipping value", ex.what());
}

TYPED_TEST(JsonReaderTest, CloseObjectShouldThrowExceptionWhenMissingCommaBetweenKeyValuePairs)
{
	this->PrepareReader(R"({
	"key1": true
	"key2": -123456789
})");
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::CloseObject, this->mJsonReader, false);
	EXPECT_EQ(3, ex.line);
	EXPECT_EQ(17, ex.offset);
	EXPECT_STREQ("Parsing error: Missing a comma between elements", ex.what());
}

TYPED_TEST(JsonReaderTest, CloseObjectShouldThrowExceptionWhenMissingColonBetweenKeyValue)
{
	this->PrepareReader(R"({
	"key1" true
})");
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::CloseObject, this->mJsonReader, false);
	EXPECT_EQ(2, ex.line);
	EXPECT_EQ(10, ex.offset);
	EXPECT_STREQ("Parsing error: Missing a colon between key and value", ex.what());
}

TYPED_TEST(JsonReaderTest, IsObjectEndShouldThrowExceptionWhenMissingCloseBracket)
{
	this->PrepareReader("{");
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::IsObjectEnd, this->mJsonReader);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(1, ex.offset);
	EXPECT_STREQ("Parsing error: Missing closing bracket '}' at end of source JSON", ex.what());
}

//-----------------------------------------------------------------------------
// Tests of get/set positions
//-----------------------------------------------------------------------------
TYPED_TEST(JsonReaderTest, GetPosition)
{
	std::string testJson = R"([true, 1234])";
	this->PrepareReader(testJson);

	EXPECT_EQ(0U, this->mJsonReader->GetPosition());
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
	EXPECT_EQ(1U, this->mJsonReader->GetPosition());

	bool boolean = false;
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(boolean));
	EXPECT_EQ(5U, this->mJsonReader->GetPosition());

	this->mJsonReader->ReadValueSeparator();
	EXPECT_EQ(6U, this->mJsonReader->GetPosition());
	int integer;
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(integer));
	EXPECT_EQ(11U, this->mJsonReader->GetPosition());

	this->mJsonReader->CloseArray(true);
	EXPECT_EQ(12U, this->mJsonReader->GetPosition());
}

TYPED_TEST(JsonReaderTest, SetPosition)
{
	std::string testJson = R"({	"key1": true })";
	this->PrepareReader(testJson);

	bool value = false;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
	const size_t startObjectPos = this->mJsonReader->GetPosition();

	std::string_view key;
	this->mJsonReader->ReadKey(key);
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));

	// Rewind to start of the object and read key/value again
	this->mJsonReader->SetPosition(startObjectPos);
	this->mJsonReader->ReadKey(key);
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
}

TYPED_TEST(JsonReaderTest, SetPositionShouldThrowExceptionWhenInvalidPos)
{
	const std::string testJson = "true";
	this->PrepareReader(testJson);

	const std::invalid_argument ex = GTestExpectException<std::invalid_argument>([this, &testJson] {
		this->mJsonReader->SetPosition(testJson.size() + 1);
	});
	EXPECT_STREQ("Internal error: position is out of range of input data", ex.what());
}

TYPED_TEST(JsonReaderTest, IsEnd)
{
	this->PrepareReader("[true,false]");
	EXPECT_FALSE(this->mJsonReader->IsEnd());

	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
	EXPECT_FALSE(this->mJsonReader->IsEnd());

	bool value = false;
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_FALSE(this->mJsonReader->IsEnd());

	this->mJsonReader->ReadValueSeparator();
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_FALSE(this->mJsonReader->IsEnd());

	this->mJsonReader->CloseArray(true);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

//-----------------------------------------------------------------------------
// Tests for reading value types
//-----------------------------------------------------------------------------
TYPED_TEST(JsonReaderTest, ReadTypeOfNull)
{
	this->PrepareReader("null");
	EXPECT_EQ(BitSerializer::Json::Detail::ValueType::Null, this->mJsonReader->ReadValueType());
}

TYPED_TEST(JsonReaderTest, ReadTypeOfBoolean)
{
	constexpr auto expectedType = BitSerializer::Json::Detail::ValueType::Boolean;
	for (const auto *testJson : { "true", "false" })
	{
		this->PrepareReader({ testJson });
		EXPECT_EQ(expectedType, this->mJsonReader->ReadValueType());
	}
}

TYPED_TEST(JsonReaderTest, ReadTypeOfSignedInt)
{
	this->PrepareReader("-1");
	EXPECT_EQ(BitSerializer::Json::Detail::ValueType::SignedInteger, this->mJsonReader->ReadValueType());

	this->PrepareReader("-12345");
	EXPECT_EQ(BitSerializer::Json::Detail::ValueType::SignedInteger, this->mJsonReader->ReadValueType());
}

TYPED_TEST(JsonReaderTest, ReadTypeOfUnsignedInt)
{
	this->PrepareReader("1");
	EXPECT_EQ(BitSerializer::Json::Detail::ValueType::UnsignedInteger, this->mJsonReader->ReadValueType());

	this->PrepareReader("12345");
	EXPECT_EQ(BitSerializer::Json::Detail::ValueType::UnsignedInteger, this->mJsonReader->ReadValueType());
}

TYPED_TEST(JsonReaderTest, ReadTypeOfNumberWithTrailingTerminator)
{
	this->PrepareReader("[-123,456]");
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
	EXPECT_EQ(BitSerializer::Json::Detail::ValueType::SignedInteger, this->mJsonReader->ReadValueType());
}

TYPED_TEST(JsonReaderTest, ReadTypeOfFloat)
{
	this->PrepareReader("1.0");
	EXPECT_EQ(BitSerializer::Json::Detail::ValueType::Float, this->mJsonReader->ReadValueType());

	this->PrepareReader("-3.141592654");
	EXPECT_EQ(BitSerializer::Json::Detail::ValueType::Float, this->mJsonReader->ReadValueType());
}

TYPED_TEST(JsonReaderTest, ReadTypeOfString)
{
	this->PrepareReader(R"("string")");
	EXPECT_EQ(BitSerializer::Json::Detail::ValueType::String, this->mJsonReader->ReadValueType());
}

TYPED_TEST(JsonReaderTest, ReadTypeOfObject)
{
	this->PrepareReader("{}");
	EXPECT_EQ(BitSerializer::Json::Detail::ValueType::Object, this->mJsonReader->ReadValueType());
}

TYPED_TEST(JsonReaderTest, ReadTypeOfArray)
{
	this->PrepareReader("[]");
	EXPECT_EQ(BitSerializer::Json::Detail::ValueType::Array, this->mJsonReader->ReadValueType());
}

TYPED_TEST(JsonReaderTest, ReadTypeShouldThrowExceptionWhenInvalidSequence)
{
	this->PrepareReader("//");

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::ReadValueType, this->mJsonReader);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(0, ex.offset);
	EXPECT_STREQ("Parsing error: Invalid sequence", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadTypeShouldThrowExceptionWhenEmptyJson)
{
	this->PrepareReader("");

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::ReadValueType, this->mJsonReader);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(0, ex.offset);
	EXPECT_STREQ("Parsing error: No more values to read", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadTypeShouldThrowExceptionWhenUnexpectedEnd)
{
	this->PrepareReader("-");	// Minus without specifying the actual number

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::ReadValueType, this->mJsonReader);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(0, ex.offset);
	EXPECT_STREQ("Parsing error: Unexpected end of input archive", ex.what());
}

//-----------------------------------------------------------------------------
// Tests for skip values
//-----------------------------------------------------------------------------
TYPED_TEST(JsonReaderTest, SkipRootPrimitives)
{
	for (std::string testJson : {"true", "false", "123456789", "3.14", "\"text\"", "null"})
	{
		this->PrepareReader(testJson);
		this->mJsonReader->SkipValue();
		EXPECT_TRUE(this->mJsonReader->IsEnd());
	}
}

TYPED_TEST(JsonReaderTest, SkipValueShouldThrowExceptionWhenEmptyJson)
{
	this->PrepareReader("");

	BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::ReadValueType, this->mJsonReader);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(0, ex.offset);
	EXPECT_STREQ("Parsing error: No more values to read", ex.what());
}

TYPED_TEST(JsonReaderTest, SkipValueShouldThrowExceptionWhenInvalidSequence)
{
	for (const auto *testJson : { "//", "()", "#", "True", "Null" })
	{
		this->PrepareReader(testJson);
		BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::ReadValueType, this->mJsonReader);
		EXPECT_EQ(1, ex.line);
		EXPECT_EQ(0, ex.offset);
		EXPECT_STREQ("Parsing error: Invalid sequence", ex.what());
	}
}

TYPED_TEST(JsonReaderTest, SkipValueShouldThrowExceptionWhenEmptyInput)
{
	this->PrepareReader("");
	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::SkipValue, this->mJsonReader);
	EXPECT_STREQ("Parsing error: No more values to read", ex.what());
}

TYPED_TEST(JsonReaderTest, SkipValueShouldThrowExceptionWhenLiteralIsInvalid)
{
	for (const auto *testJson : { "tru", "xyz" })
	{
		this->PrepareReader(testJson);
		const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::SkipValue, this->mJsonReader);
		EXPECT_STREQ("Parsing error: Expected true, false, or null", ex.what());
	}
}

TYPED_TEST(JsonReaderTest, SkipValueWithEmptyArrayAndObject)
{
	for (const auto *testJson : { "[]", "{}" })
	{
		this->PrepareReader(testJson);
		this->mJsonReader->SkipValue();
		EXPECT_TRUE(this->mJsonReader->IsEnd());
	}
}

TYPED_TEST(JsonReaderTest, SkipStringShouldThrowExceptionWhenEndsWithBackslash)
{
	this->PrepareReader("\"abc\\");
	EXPECT_THROW(this->mJsonReader->SkipValue(), BitSerializer::ParsingException);
}

TYPED_TEST(JsonReaderTest, SkipStringWithEscapedCharacters)
{
	this->PrepareReader(R"("\"\\\/\b\f\n\r\t")");
	this->mJsonReader->SkipValue();
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, SkipStringWithUnicodeCharacters)
{
	this->PrepareReader(R"("\u03B1\u03B2\u03B3")");
	this->mJsonReader->SkipValue();
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, SkipStringShouldThrowExceptionWhenNoCloseQuotes)
{
	this->PrepareReader(R"("text)");

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::SkipValue, this->mJsonReader);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(5, ex.offset);
	EXPECT_STREQ("Parsing error: Unterminated string literal", ex.what());
}

TYPED_TEST(JsonReaderTest, SkipLongString)
{
	const std::string testJson = "\"" + this->GenTestString(chunkSize * 5) + "\"";
	this->PrepareReader(testJson);
	this->mJsonReader->SkipValue();
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, SkipLongStringWithEscapedQuoteAtChunkBoundary)
{
	// The backslash starts at the very last byte of the internal read chunk
	const std::string testJson = "\"" + this->GenTestString(chunkSize - 2) + "\\\"" + this->GenTestString(chunkSize) + "\"";
	this->PrepareReader(testJson);
	this->mJsonReader->SkipValue();
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, SkipLongStringWithEscapes)
{
	const std::string testJson = "\"" + this->GenTestString(chunkSize * 3) + R"(\"\u0041)" + this->GenTestString(chunkSize * 3) + "\"";
	this->PrepareReader(testJson);
	this->mJsonReader->SkipValue();
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, SkipLongNumber)
{
	const std::string testJson(chunkSize * 5, '1');
	this->PrepareReader(testJson);
	this->mJsonReader->SkipValue();
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

//-----------------------------------------------------------------------------

TYPED_TEST(JsonReaderTest, SkipArrayWithPrimitives)
{
	std::string testJson = R"([true, false, 123456789, 3.14, "text", null])";
	this->PrepareReader(testJson);
	this->mJsonReader->SkipValue();
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, SkipArrayWithChildArray)
{
	std::string testJson = R"([
	[ true, false ],
	[ 1, 2, 3],
	[ 3.14 ],
	[ "text" ],
	[ null ]
])";
	this->PrepareReader(testJson);
	this->mJsonReader->SkipValue();
	EXPECT_EQ(7, this->mJsonReader->GetLineNumber());
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, SkipArrayWithChildObjects)
{
	std::string testJson = R"([
	{
		"key1": true,
		"key2": false,
		"key3": 1234
	},
	{
		"key4": 3.14,
		"key5": "text",
		"key6": null
	}
])";
	this->PrepareReader(testJson);
	this->mJsonReader->SkipValue();
	EXPECT_EQ(12, this->mJsonReader->GetLineNumber());
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, SkipElementOfArray)
{
	std::string testJson = R"([
	{
		"key1": true,
		"key2": 1,
		"key3": "text"
	},
	"test"
])";
	this->PrepareReader(testJson);

	// Skip first element (object)
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
	this->mJsonReader->SkipValue();
	this->mJsonReader->ReadValueSeparator();
	EXPECT_EQ(6, this->mJsonReader->GetLineNumber());

	// Read second element
	std::string_view str;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(str));
	EXPECT_EQ("test", str);
	EXPECT_EQ(7, this->mJsonReader->GetLineNumber());
}

TYPED_TEST(JsonReaderTest, SkipArrayShouldThrowExceptionWhenMissingComma)
{
	std::string testJson = "[1 true]";
	this->PrepareReader(testJson);

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::SkipValue, this->mJsonReader);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(3, ex.offset);
	EXPECT_STREQ("Parsing error: Expected ',' or ']' in array", ex.what());
}

TYPED_TEST(JsonReaderTest, SkipArrayShouldThrowExceptionWhenMissingClosingBracket)
{
	std::string testJson = "[1, 2 ";
	this->PrepareReader(testJson);

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::SkipValue, this->mJsonReader);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(6, ex.offset);
	EXPECT_STREQ("Parsing error: Expected ',' or ']' in array", ex.what());
}

//-----------------------------------------------------------------------------

TYPED_TEST(JsonReaderTest, SkipObjectWithPrimitives)
{
	std::string testJson = R"({
	"key1": true,
	"key2": false,
	"key3": 1234,
	"key4": 3.14,
	"key5": "text",
	"key6": null
})";
	this->PrepareReader(testJson);
	this->mJsonReader->SkipValue();
	EXPECT_EQ(8, this->mJsonReader->GetLineNumber());
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, SkipObjectWithChildObject)
{
	std::string testJson = R"({
	"key1": {
		"key1": true,
		"key2": 1,
		"key3": "text"
	},
	"key2": false
})";
	this->PrepareReader(testJson);
	this->mJsonReader->SkipValue();
	EXPECT_EQ(8, this->mJsonReader->GetLineNumber());
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, SkipObjectWithChildArray)
{
	std::string testJson = R"({
	"key1": [true, false, 123456789, 3.14, "text", null],
	"key2": false
})";
	this->PrepareReader(testJson);
	this->mJsonReader->SkipValue();
	EXPECT_EQ(4, this->mJsonReader->GetLineNumber());
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, SkipKeyValueInObject)
{
	std::string testJson = R"({
	"key1": [true, false, 123456789, 3.14, "text", null],
	"key2": "test"
})";
	this->PrepareReader(testJson);

	// Skip first key/value (array)
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
	std::string_view key;
	this->mJsonReader->ReadKey(key);
	this->mJsonReader->SkipValue();
	EXPECT_EQ(2, this->mJsonReader->GetLineNumber());
	this->mJsonReader->ReadValueSeparator();

	// Read second key/value
	this->mJsonReader->ReadKey(key);
	std::string_view str;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(str));
	EXPECT_EQ("test", str);
	EXPECT_EQ(3, this->mJsonReader->GetLineNumber());
}

TYPED_TEST(JsonReaderTest, SkipObjectWithEscapeSequences)
{
	std::string testJson = R"({
	"\u03B1\u03B2\u03B3": "\u03B1\u03B2\u03B3",
	"\"\\\/\b\f\n\r\t": "\"\\\/\b\f\n\r\t"
})";
	this->PrepareReader(testJson);

	// Skip whole object
	this->mJsonReader->SkipValue();
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, SkipObjectShouldThrowExceptionWhenMissingColon)
{
	std::string testJson = R"({	"key1" true })";
	this->PrepareReader(testJson);

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::SkipValue, this->mJsonReader);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(9, ex.offset);
	EXPECT_STREQ("Parsing error: Expected ':' in object", ex.what());
}

TYPED_TEST(JsonReaderTest, SkipObjectShouldThrowExceptionWhenMissingComma)
{
	std::string testJson = R"({
	"key1": true
	"key2": false
})";
	this->PrepareReader(testJson);

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::SkipValue, this->mJsonReader);
	EXPECT_EQ(3, ex.line);
	EXPECT_EQ(17, ex.offset);
	EXPECT_STREQ("Parsing error: Expected ',' or '}' in object", ex.what());
}

TYPED_TEST(JsonReaderTest, SkipObjectShouldThrowExceptionWhenMissingClosingBracket)
{
	std::string testJson = R"({	"key1": true )";
	this->PrepareReader(testJson);

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::SkipValue, this->mJsonReader);
	EXPECT_EQ(1, ex.line);
	EXPECT_EQ(15, ex.offset);
	EXPECT_STREQ("Parsing error: Expected ',' or '}' in object", ex.what());
}

//-----------------------------------------------------------------------------
// Tests of reading from UTF encoded strings/streams
//-----------------------------------------------------------------------------
TYPED_TEST(JsonReaderTest, ReadFromStringWithBomShouldThrowException)
{
	if constexpr (!TypeParam::is_stream_based)
	{
		std::string sourceStr = std::string(
			BitSerializer::Convert::Utf::Utf8::bom, sizeof(BitSerializer::Convert::Utf::Utf8::bom)) + R"({"key":"value"})";
		this->PrepareReader(std::move(sourceStr));
		BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([&] {
			this->mJsonReader->OpenObject();
		});
		EXPECT_EQ(1, ex.line);
		EXPECT_EQ(0, ex.offset);
		EXPECT_STREQ("Parsing error: Invalid sequence", ex.what());
	}
}

TYPED_TEST(JsonReaderTest, ReadFromUtf8StreamWithBom)
{
	if constexpr (TypeParam::is_stream_based)
	{
		std::string sourceStr = std::string(
			BitSerializer::Convert::Utf::Utf8::bom, sizeof(BitSerializer::Convert::Utf::Utf8::bom)) + R"({"key":"value"})";
		this->PrepareStreamReader(std::move(sourceStr));
		this->AssertReadKeyValue("key", "value");
	}
}

TYPED_TEST(JsonReaderTest, ReadFromUtf16LeStream)
{
	if constexpr (TypeParam::is_stream_based)
	{
		auto json = NativeStringToLittleEndian(u"{\"key\":\"value\"}");
		this->PrepareStreamReader(std::string(reinterpret_cast<const char*>(json.data()), json.size() * sizeof(char16_t)));
		this->AssertReadKeyValue("key", "value");
	}
}

TYPED_TEST(JsonReaderTest, ReadFromUtf16LeStreamWithBom)
{
	if constexpr (TypeParam::is_stream_based)
	{
		std::string sourceStr = std::string(BitSerializer::Convert::Utf::Utf16Le::bom, sizeof(BitSerializer::Convert::Utf::Utf16Le::bom));
		auto json = NativeStringToLittleEndian(u"{\"key\":\"value\"}");
		sourceStr.append(reinterpret_cast<const char*>(json.data()), json.size() * sizeof(char16_t));
		this->PrepareStreamReader(std::move(sourceStr));
		this->AssertReadKeyValue("key", "value");
	}
}

TYPED_TEST(JsonReaderTest, ReadFromUtf16BeStream)
{
	if constexpr (TypeParam::is_stream_based)
	{
		auto json = NativeStringToBigEndian(u"{\"key\":\"value\"}");
		this->PrepareStreamReader(std::string(reinterpret_cast<const char*>(json.data()), json.size() * sizeof(char16_t)));
		this->AssertReadKeyValue("key", "value");
	}
}

TYPED_TEST(JsonReaderTest, ReadFromUtf32LeStream)
{
	if constexpr (TypeParam::is_stream_based)
	{
		auto json = NativeStringToLittleEndian(U"{\"key\":\"value\"}");
		this->PrepareStreamReader(std::string(reinterpret_cast<const char*>(json.data()), json.size() * sizeof(char32_t)));
		this->AssertReadKeyValue("key", "value");
	}
}

TYPED_TEST(JsonReaderTest, ReadFromUtf32BeStream)
{
	if constexpr (TypeParam::is_stream_based)
	{
		auto json = NativeStringToBigEndian(U"{\"key\":\"value\"}");
		this->PrepareStreamReader(std::string(reinterpret_cast<const char*>(json.data()), json.size() * sizeof(char32_t)));
		this->AssertReadKeyValue("key", "value");
	}
}

TYPED_TEST(JsonReaderTest, ReadFromUtf16LeStreamWithSurrogatePair)
{
	if constexpr (TypeParam::is_stream_based)
	{
		// JSON: {"msg":"Hi😀"} where 😀 = U+1F600 = surrogate pair 0xD83D, 0xDE00
		auto json = NativeStringToLittleEndian(u"{\"msg\":\"Hi😀\"}");
		std::string sourceStr(reinterpret_cast<const char*>(json.data()), json.size() * sizeof(char16_t));
		this->PrepareStreamReader(std::move(sourceStr));
		this->AssertReadKeyValue("msg", std::string("Hi\xF0\x9F\x98\x80", 6));
	}
}

TYPED_TEST(JsonReaderTest, ReadFromUtf16BeStreamWithSurrogatePair)
{
	if constexpr (TypeParam::is_stream_based)
	{
		// JSON: {"msg":"Hi😀"} as UTF-16BE
		auto json = NativeStringToBigEndian(u"{\"msg\":\"Hi😀\"}");
		std::string sourceStr(reinterpret_cast<const char*>(json.data()), json.size() * sizeof(char16_t));
		this->PrepareStreamReader(std::move(sourceStr));
		this->AssertReadKeyValue("msg", std::string("Hi\xF0\x9F\x98\x80", 6));
	}
}

//-----------------------------------------------------------------------------
// Tests of raw values, error offsets and truncated UTF tails
//-----------------------------------------------------------------------------
TYPED_TEST(JsonReaderTest, ReadRawValue)
{
	this->PrepareReader(R"({"payload": [1, 2, 3]})");
	std::string rawValue;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadRawValue(rawValue));
	EXPECT_EQ(R"({"payload": [1, 2, 3]})", rawValue);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadRawValueFromEncodedStreams)
{
	if constexpr (TypeParam::is_stream_based)
	{
		const auto verifyEncoded = [this](auto sourceTag, bool withBom)
		{
			using TSourceUtf = typename decltype(sourceTag)::type;
			const auto prepare = [this, withBom](const std::string& json) {
				this->PrepareStreamReader(EncodeUtf8ToEncodedStream<TSourceUtf>(json, withBom));
			};

			prepare(UTF8("{\"id\":\"msg-1\",\"payload\":[\"Привет😀\",1,2,3]}"));
			std::string rawValue;
			std::string_view key;
			ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
			this->mJsonReader->ReadKey(key);
			EXPECT_EQ("id", key);
			ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadRawValue(rawValue));
			EXPECT_EQ(R"("msg-1")", rawValue);
			this->mJsonReader->ReadValueSeparator();
			this->mJsonReader->ReadKey(key);
			EXPECT_EQ("payload", key);
			ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadRawValue(rawValue));
			EXPECT_EQ(UTF8("[\"Привет😀\",1,2,3]"), rawValue);
			EXPECT_TRUE(this->mJsonReader->IsObjectEnd());
			this->mJsonReader->CloseObject(true);
			EXPECT_TRUE(this->mJsonReader->IsEnd());

			prepare(UTF8("[\"Привет😀\",{\"k\":[1,2,3]}]"));
			ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
			ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadRawValue(rawValue));
			EXPECT_EQ(UTF8("\"Привет😀\""), rawValue);
			this->mJsonReader->ReadValueSeparator();
			ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadRawValue(rawValue));
			EXPECT_EQ(R"({"k":[1,2,3]})", rawValue);
			EXPECT_TRUE(this->mJsonReader->IsArrayEnd());
			this->mJsonReader->CloseArray(true);
			EXPECT_TRUE(this->mJsonReader->IsEnd());
		};

		for (const bool withBom : { false, true })
		{
			verifyEncoded(UtfSourceTag<BitSerializer::Convert::Utf::Utf16Le>{}, withBom);
			verifyEncoded(UtfSourceTag<BitSerializer::Convert::Utf::Utf16Be>{}, withBom);
			verifyEncoded(UtfSourceTag<BitSerializer::Convert::Utf::Utf32Le>{}, withBom);
			verifyEncoded(UtfSourceTag<BitSerializer::Convert::Utf::Utf32Be>{}, withBom);
		}
	}
}

TYPED_TEST(JsonReaderTest, ParsingExceptionOffsetUsesByteOffset)
{
	const std::string missingCommaJson = UTF8("{\"msg\":\"Привет😀\", \"x\": true \"y\": 1}");
	const std::string controlCharJson = UTF8("{\"msg\":\"Привет😀\x01\"}");
	const std::string invalidNumberJson = UTF8("{\"msg\":\"Привет😀\",\"x\":12abc}");
	const std::string nestedEscapeJson = UTF8("{\"msg\":\"Привет😀\",\"x\":\"bad\\w\"}");
	const std::string nestedHexJson = UTF8("{\"msg\":\"Привет😀\",\"x\":\"\\u00EG\"}");
	const std::string unterminatedStringJson = UTF8("{\"msg\":\"Привет😀\",\"x\":\"abc");
#if BITSERIALIZER_HAS_FLOAT_FROM_CHARS == 0
	const std::string fallbackNumberJson = UTF8("{\"msg\":\"Привет😀\",\"x\":1.5x}");
#endif

	const auto verifyAll = [&](auto&& prepare, auto&& prefixByteOffset)
	{
		const auto expectedOffset = [&](const std::string& json, size_t utf8ErrorIndex) {
			return prefixByteOffset(std::string_view(json).substr(0, utf8ErrorIndex));
		};

		prepare(missingCommaJson);
		const auto missingCommaEx = GTestExpectException<BitSerializer::ParsingException>([this] {
			this->mJsonReader->SkipValue();
		});
		EXPECT_EQ(1U, missingCommaEx.line);
		EXPECT_EQ(expectedOffset(missingCommaJson, missingCommaJson.find("\"y\"")), missingCommaEx.offset);
		EXPECT_STREQ("Parsing error: Expected ',' or '}' in object", missingCommaEx.what());

		prepare(controlCharJson);
		ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
		std::string_view key;
		this->mJsonReader->ReadKey(key);
		EXPECT_EQ("msg", key);
		std::string value;
		const auto controlCharEx = GTestExpectException<BitSerializer::ParsingException>([this, &value] {
			this->mJsonReader->ReadValue(value);
		});
		EXPECT_EQ(1U, controlCharEx.line);
		EXPECT_EQ(expectedOffset(controlCharJson, controlCharJson.find(static_cast<char>(0x01))), controlCharEx.offset);
		EXPECT_STREQ("Parsing error: Unescaped control character in string literal", controlCharEx.what());

		prepare(invalidNumberJson);
		ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
		this->mJsonReader->ReadKey(key);
		EXPECT_EQ("msg", key);
		this->mJsonReader->SkipValue();
		this->mJsonReader->ReadValueSeparator();
		this->mJsonReader->ReadKey(key);
		EXPECT_EQ("x", key);
		int32_t number = 0;
		const auto numberEx = GTestExpectException<BitSerializer::ParsingException>([this, &number] {
			this->mJsonReader->ReadValue(number);
		});
		EXPECT_EQ(1U, numberEx.line);
		EXPECT_EQ(expectedOffset(invalidNumberJson, invalidNumberJson.find("abc")), numberEx.offset);
		EXPECT_STREQ("Parsing error: Invalid JSON number", numberEx.what());

		prepare(nestedEscapeJson);
		ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
		this->mJsonReader->ReadKey(key);
		EXPECT_EQ("msg", key);
		this->mJsonReader->SkipValue();
		this->mJsonReader->ReadValueSeparator();
		this->mJsonReader->ReadKey(key);
		EXPECT_EQ("x", key);
		const auto nestedEscapeEx = GTestExpectException<BitSerializer::ParsingException>([this, &value] {
			this->mJsonReader->ReadValue(value);
		});
		EXPECT_EQ(1U, nestedEscapeEx.line);
		EXPECT_EQ(expectedOffset(nestedEscapeJson, nestedEscapeJson.find("\\w") + 1), nestedEscapeEx.offset);
		EXPECT_STREQ("Parsing error: Invalid escape sequence", nestedEscapeEx.what());

		prepare(nestedHexJson);
		ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
		this->mJsonReader->ReadKey(key);
		EXPECT_EQ("msg", key);
		this->mJsonReader->SkipValue();
		this->mJsonReader->ReadValueSeparator();
		this->mJsonReader->ReadKey(key);
		EXPECT_EQ("x", key);
		const auto nestedHexEx = GTestExpectException<BitSerializer::ParsingException>([this, &value] {
			this->mJsonReader->ReadValue(value);
		});
		EXPECT_EQ(1U, nestedHexEx.line);
		EXPECT_EQ(expectedOffset(nestedHexJson, nestedHexJson.find('G')), nestedHexEx.offset);
		EXPECT_STREQ("Parsing error: Invalid hex digit in \\u escape", nestedHexEx.what());

		prepare(unterminatedStringJson);
		ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
		this->mJsonReader->ReadKey(key);
		EXPECT_EQ("msg", key);
		this->mJsonReader->SkipValue();
		this->mJsonReader->ReadValueSeparator();
		this->mJsonReader->ReadKey(key);
		EXPECT_EQ("x", key);
		const auto unterminatedEx = GTestExpectException<BitSerializer::ParsingException>([this, &value] {
			this->mJsonReader->ReadValue(value);
		});
		EXPECT_EQ(1U, unterminatedEx.line);
		EXPECT_EQ(expectedOffset(unterminatedStringJson, unterminatedStringJson.size()), unterminatedEx.offset);
		EXPECT_STREQ("Parsing error: Unterminated string literal", unterminatedEx.what());

#if BITSERIALIZER_HAS_FLOAT_FROM_CHARS == 0
		prepare(fallbackNumberJson);
		ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
		this->mJsonReader->ReadKey(key);
		EXPECT_EQ("msg", key);
		this->mJsonReader->SkipValue();
		this->mJsonReader->ReadValueSeparator();
		this->mJsonReader->ReadKey(key);
		EXPECT_EQ("x", key);
		long double longDoubleValue = 0;
		const auto fallbackNumberEx = GTestExpectException<BitSerializer::ParsingException>([this, &longDoubleValue] {
			this->mJsonReader->ReadValue(longDoubleValue);
		});
		EXPECT_EQ(1U, fallbackNumberEx.line);
		EXPECT_EQ(expectedOffset(fallbackNumberJson, fallbackNumberJson.find("1.5x") + 3), fallbackNumberEx.offset);
		EXPECT_STREQ("Parsing error: Invalid JSON number", fallbackNumberEx.what());
#endif
	};

	if constexpr (TypeParam::is_stream_based)
	{
		const auto verifySource = [this, &verifyAll](auto sourceTag, bool withBom)
		{
			using TSourceUtf = typename decltype(sourceTag)::type;
			verifyAll(
				[this, withBom](const std::string& json) {
					this->PrepareStreamReader(EncodeUtf8ToEncodedStream<TSourceUtf>(json, withBom));
				},
				[withBom](std::string_view prefix) {
					return EncodeUtf8ToEncodedStream<TSourceUtf>(prefix, withBom).size();
				});
		};
		for (const bool withBom : { false, true })
		{
			verifySource(UtfSourceTag<BitSerializer::Convert::Utf::Utf16Le>{}, withBom);
			verifySource(UtfSourceTag<BitSerializer::Convert::Utf::Utf16Be>{}, withBom);
			verifySource(UtfSourceTag<BitSerializer::Convert::Utf::Utf32Le>{}, withBom);
			verifySource(UtfSourceTag<BitSerializer::Convert::Utf::Utf32Be>{}, withBom);
		}
		verifySource(UtfSourceTag<BitSerializer::Convert::Utf::Utf8>{}, true);
	}
	else
	{
		verifyAll(
			[this](const std::string& json) { this->PrepareReader(json); },
			[](std::string_view prefix) { return prefix.size(); });
	}
}

TYPED_TEST(JsonReaderTest, ParsingExceptionOffsetForUnterminatedBlockComment)
{
	const std::string json = UTF8("/* Привет😀\n second");
	const auto expectError = [this](size_t expectedOffset)
	{
		const auto ex = GTestExpectException<BitSerializer::ParsingException>([this] {
			this->mJsonReader->SkipValue();
		});
		EXPECT_EQ(2U, ex.line);
		EXPECT_EQ(expectedOffset, ex.offset);
		EXPECT_STREQ("Parsing error: Unterminated block comment", ex.what());
	};
	this->PrepareReaderWithFeatures(json, BitSerializer::ArchiveType::Jsonc);
	expectError(json.size());

	if constexpr (TypeParam::is_stream_based)
	{
		const auto verifySource = [this, &expectError, &json](auto sourceTag, bool withBom)
		{
			using TSourceUtf = typename decltype(sourceTag)::type;
			const std::string source = EncodeUtf8ToEncodedStream<TSourceUtf>(json, withBom);
			this->PrepareStreamReaderWithFeatures(source, BitSerializer::ArchiveType::Jsonc);
			expectError(source.size());
		};
		for (const bool withBom : { false, true })
		{
			verifySource(UtfSourceTag<BitSerializer::Convert::Utf::Utf16Le>{}, withBom);
			verifySource(UtfSourceTag<BitSerializer::Convert::Utf::Utf16Be>{}, withBom);
			verifySource(UtfSourceTag<BitSerializer::Convert::Utf::Utf32Le>{}, withBom);
			verifySource(UtfSourceTag<BitSerializer::Convert::Utf::Utf32Be>{}, withBom);
		}
		verifySource(UtfSourceTag<BitSerializer::Convert::Utf::Utf8>{}, true);
	}
}

TYPED_TEST(JsonReaderTest, ShouldNotHangOnTruncatedUtf16TailAfterRootValue)
{
	// Skip replaces the truncated tail with an error mark; VerifyEnd reports it as trailing content.
	if constexpr (TypeParam::is_stream_based)
	{
		std::string source = EncodeUtf8ToEncodedStream<BitSerializer::Convert::Utf::Utf16Le>(R"({"a":1})", false);
		source.push_back(static_cast<char>(0x3D));
		source.push_back(static_cast<char>(0xD8));
		this->PrepareStreamReader(std::move(source));

		ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
		std::string_view key;
		this->mJsonReader->ReadKey(key);
		EXPECT_EQ("a", key);
		int32_t value = 0;
		ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
		EXPECT_EQ(1, value);
		EXPECT_TRUE(this->mJsonReader->IsObjectEnd());
		this->mJsonReader->CloseObject(true);

		const auto ex = GTestExpectException<BitSerializer::ParsingException>([this] {
			this->mJsonReader->VerifyEnd();
		});
		EXPECT_EQ(1U, ex.line);
		EXPECT_EQ(14U, ex.offset);
		EXPECT_STREQ("Parsing error: Unexpected trailing characters after the root value", ex.what());
	}
}

//-----------------------------------------------------------------------------
// Tests of reading JSONC (comments and trailing commas)
//-----------------------------------------------------------------------------
namespace
{
	using ArchiveType = BitSerializer::ArchiveType;
}

TYPED_TEST(JsonReaderTest, ReadValueWithLineComment)
{
	this->PrepareReaderWithFeatures("// leading comment\n42", ArchiveType::Jsonc);
	int32_t value = 0;
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(42, value);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadValueWithBlockComment)
{
	this->PrepareReaderWithFeatures("/* leading\n comment */ -3.14", ArchiveType::Jsonc);
	double value = 0;
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_DOUBLE_EQ(-3.14, value);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadValueWithLongLineComment)
{
	const std::string comment(chunkSize * 2, 'x');
	this->PrepareReaderWithFeatures("//" + comment + "\n42", ArchiveType::Jsonc);
	int32_t value = 0;
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(42, value);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadValueWithLongBlockComment)
{
	const std::string comment(chunkSize * 2, 'x');
	this->PrepareReaderWithFeatures("/*" + comment + "*/ 42", ArchiveType::Jsonc);
	int32_t value = 0;
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(42, value);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadValueWithBlockCommentClosingAtChunkBoundary)
{
	// The '*' is the last byte of the initial buffer window, '/' lands in the next chunk
	const std::string comment(chunkSize - 3, 'x');
	this->PrepareReaderWithFeatures("/*" + comment + "*/ 42", ArchiveType::Jsonc);
	int32_t value = 0;
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(42, value);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadValueTypeWithLeadingComment)
{
	this->PrepareReaderWithFeatures("/* comment */ true", ArchiveType::Jsonc);
	EXPECT_EQ(BitSerializer::Json::Detail::ValueType::Boolean, this->mJsonReader->ReadValueType());
}

TYPED_TEST(JsonReaderTest, ReadStringShouldNotTreatCommentMarkersInsideStringAsComments)
{
	this->PrepareReaderWithFeatures(R"("http://example.com/*not a comment*/")", ArchiveType::Jsonc);
	std::string_view value;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ("http://example.com/*not a comment*/", value);
}

TYPED_TEST(JsonReaderTest, ReadArrayWithCommentsBetweenElements)
{
	this->PrepareReaderWithFeatures(R"([
		1, // first
		/* second
		   value */ 2,
		3 // third
	])", ArchiveType::Jsonc);

	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
	int32_t value = 0;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(1, value);
	EXPECT_FALSE(this->mJsonReader->IsArrayEnd());
	this->mJsonReader->ReadValueSeparator();
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(2, value);
	this->mJsonReader->ReadValueSeparator();
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(3, value);
	EXPECT_TRUE(this->mJsonReader->IsArrayEnd());
	this->mJsonReader->CloseArray(true);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadObjectWithCommentsAroundTokens)
{
	this->PrepareReaderWithFeatures(R"({
		/* key */ "key" /* colon */ : /* value */ "value"
	})", ArchiveType::Jsonc);

	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
	std::string_view key, value;
	this->mJsonReader->ReadKey(key);
	EXPECT_EQ("key", key);
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ("value", value);
	EXPECT_TRUE(this->mJsonReader->IsObjectEnd());
	this->mJsonReader->CloseObject(true);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, SkipValueWithComments)
{
	this->PrepareReaderWithFeatures(R"({
		// array
		"key": [1, /* two */ 2, 3]
	})", ArchiveType::Jsonc);
	this->mJsonReader->SkipValue();
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadValueWithTrailingBlockComment)
{
	this->PrepareReaderWithFeatures("42 /* trailing comment */", ArchiveType::Jsonc);
	int32_t value = 0;
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(42, value);
}

TYPED_TEST(JsonReaderTest, ReadShouldThrowExceptionWhenBlockCommentIsUnterminated)
{
	this->PrepareReaderWithFeatures("/* comment 42", ArchiveType::Jsonc);

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([this] { this->mJsonReader->SkipValue(); });
	EXPECT_STREQ("Parsing error: Unterminated block comment", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadShouldThrowExceptionWhenLoneSlashIsAtEndOfInput)
{
	this->PrepareReaderWithFeatures("/", ArchiveType::Jsonc);

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::ReadValueType, this->mJsonReader);
	EXPECT_STREQ("Parsing error: Invalid sequence", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadShouldThrowExceptionWhenLoneSlashIsBeforeValue)
{
	this->PrepareReaderWithFeatures("/x", ArchiveType::Jsonc);

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>(&BitSerializer::Json::Detail::IJsonReader::ReadValueType, this->mJsonReader);
	EXPECT_STREQ("Parsing error: Invalid sequence", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadValueWithBlockCommentContainingAsterisk)
{
	this->PrepareReaderWithFeatures("/* one * two */ 42", ArchiveType::Jsonc);
	int32_t value = 0;
	EXPECT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(42, value);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadShouldThrowExceptionWhenBlockCommentEndsWithAsterisk)
{
	this->PrepareReaderWithFeatures("/* comment *", ArchiveType::Jsonc);

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([this] { this->mJsonReader->SkipValue(); });
	EXPECT_STREQ("Parsing error: Unterminated block comment", ex.what());
}

TYPED_TEST(JsonReaderTest, IsArrayEndShouldRejectCommaAtEndOfInput)
{
	this->PrepareReaderWithFeatures("[1,", ArchiveType::Jsonc);

	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
	int32_t value = 0;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(1, value);
	EXPECT_FALSE(this->mJsonReader->IsArrayEnd());
}

TYPED_TEST(JsonReaderTest, IsArrayEndShouldRejectLoneSlashAfterComma)
{
	this->PrepareReaderWithFeatures("[1, /x]", ArchiveType::Jsonc);

	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
	int32_t value = 0;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(1, value);
	EXPECT_FALSE(this->mJsonReader->IsArrayEnd());
}

TYPED_TEST(JsonReaderTest, StrictJsonShouldRejectComments)
{
	this->PrepareReaderWithFeatures("/* comment */ 42", ArchiveType::Json);

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([this] { this->mJsonReader->SkipValue(); });
	EXPECT_STREQ("Parsing error: Unexpected character while skipping value", ex.what());
}

TYPED_TEST(JsonReaderTest, ReadArrayWithTrailingComma)
{
	this->PrepareReaderWithFeatures("[1, 2, ]", ArchiveType::Jsonc);

	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
	int32_t value = 0;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(1, value);
	this->mJsonReader->ReadValueSeparator();
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(2, value);
	EXPECT_TRUE(this->mJsonReader->IsArrayEnd()) << "A trailing comma must be treated as the end of the array";
	this->mJsonReader->CloseArray(true);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, CloseArrayShouldSkipTrailingComma)
{
	this->PrepareReaderWithFeatures("[1, ]", ArchiveType::Jsonc);

	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
	int32_t value = 0;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(1, value);
	this->mJsonReader->CloseArray(true);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, ReadObjectWithTrailingComma)
{
	this->PrepareReaderWithFeatures(R"({ "key1": 1, "key2": 2, })", ArchiveType::Jsonc);

	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
	std::string_view key;
	int32_t value = 0;
	this->mJsonReader->ReadKey(key);
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(1, value);
	this->mJsonReader->ReadValueSeparator();
	this->mJsonReader->ReadKey(key);
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_EQ(2, value);
	EXPECT_TRUE(this->mJsonReader->IsObjectEnd()) << "A trailing comma must be treated as the end of the object";
	this->mJsonReader->CloseObject(true);
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, SkipValueWithTrailingCommas)
{
	this->PrepareReaderWithFeatures(R"({ "key": [1, 2, 3, ], })", ArchiveType::Jsonc);
	this->mJsonReader->SkipValue();
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

TYPED_TEST(JsonReaderTest, StrictJsonShouldRejectTrailingComma)
{
	this->PrepareReaderWithFeatures("[1, 2, ]", ArchiveType::Json);

	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenArray());
	int32_t value = 0;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	this->mJsonReader->ReadValueSeparator();
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_FALSE(this->mJsonReader->IsArrayEnd());
	this->mJsonReader->ReadValueSeparator();
	EXPECT_THROW(this->mJsonReader->ReadValue(value), BitSerializer::SerializationException);
}

TYPED_TEST(JsonReaderTest, ReadWithCommentsAndTrailingCommas)
{
	this->PrepareReaderWithFeatures(R"({
		// first element
		"key": [ 1, /* two */ 2, ],
	})", ArchiveType::Jsonc);
	this->mJsonReader->SkipValue();
	EXPECT_TRUE(this->mJsonReader->IsEnd());
}

//-----------------------------------------------------------------------------
// Tests of verifying the end of the root value
//-----------------------------------------------------------------------------
TYPED_TEST(JsonReaderTest, VerifyEndShouldAllowTrailingWhitespace)
{
	this->PrepareReader("42 \n\t ");
	int32_t value = 0;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_NO_THROW(this->mJsonReader->VerifyEnd());
}

TYPED_TEST(JsonReaderTest, VerifyEndShouldThrowExceptionOnTrailingGarbage)
{
	this->PrepareReader("42 1");
	int32_t value = 0;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([this] {
		this->mJsonReader->VerifyEnd();
	});
	EXPECT_EQ(1U, ex.line);
	EXPECT_EQ(3U, ex.offset);
	EXPECT_STREQ("Parsing error: Unexpected trailing characters after the root value", ex.what());
}

TYPED_TEST(JsonReaderTest, VerifyEndShouldAllowTrailingCommentsForJsonc)
{
	this->PrepareReaderWithFeatures("42 /* block */ // line", ArchiveType::Jsonc);
	int32_t value = 0;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));
	EXPECT_NO_THROW(this->mJsonReader->VerifyEnd());
}

TYPED_TEST(JsonReaderTest, VerifyEndShouldRejectTrailingCommentForStrictJson)
{
	this->PrepareReaderWithFeatures("42 /* block */", ArchiveType::Json);
	int32_t value = 0;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(value));

	const BitSerializer::ParsingException ex = GTestExpectException<BitSerializer::ParsingException>([this] {
		this->mJsonReader->VerifyEnd();
	});
	EXPECT_EQ(1U, ex.line);
	EXPECT_EQ(3U, ex.offset);
}

//-----------------------------------------------------------------------------
// Tests of key buffer lifetime for escaped nested keys
//-----------------------------------------------------------------------------
TYPED_TEST(JsonReaderTest, EscapedParentKeysShouldStayValidAcrossNestedReads)
{
	const std::string testJson = R"({"a\/b":{"c\u007Ed":{"\u0041":"in\u006Eer","plain":"text"},"second":2},"after":3})";
	for (const auto format : { ArchiveType::Json, ArchiveType::Jsonc })
	{
		SCOPED_TRACE(format == ArchiveType::Json ? "Json" : "Jsonc");
		this->PrepareReaderWithFeatures(testJson, format);

		ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
		std::string_view outerKey;
		this->mJsonReader->ReadKey(outerKey);
		EXPECT_EQ("a/b", outerKey);

		ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
		std::string_view middleKey;
		this->mJsonReader->ReadKey(middleKey);
		EXPECT_EQ("c~d", middleKey);

		ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->OpenObject());
		std::string_view innerKey, innerValue;
		this->mJsonReader->ReadKey(innerKey);
		EXPECT_EQ("A", innerKey);
		ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(innerValue));
		EXPECT_EQ("inner", innerValue);
		EXPECT_EQ("a/b", outerKey);
		EXPECT_EQ("c~d", middleKey);

		this->mJsonReader->ReadValueSeparator();
		this->mJsonReader->ReadKey(innerKey);
		EXPECT_EQ("plain", innerKey);
		ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(innerValue));
		EXPECT_EQ("text", innerValue);
		EXPECT_EQ("a/b", outerKey);
		EXPECT_EQ("c~d", middleKey);

		ASSERT_TRUE(this->mJsonReader->IsObjectEnd());
		this->mJsonReader->CloseObject(true);

		this->mJsonReader->ReadValueSeparator();
		std::string_view secondKey;
		this->mJsonReader->ReadKey(secondKey);
		EXPECT_EQ("second", secondKey);
		int32_t secondValue = 0;
		ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(secondValue));
		EXPECT_EQ(2, secondValue);
		EXPECT_EQ("a/b", outerKey);

		this->mJsonReader->CloseObject(true);
		EXPECT_EQ("a/b", outerKey);

		this->mJsonReader->ReadValueSeparator();
		std::string_view afterKey;
		this->mJsonReader->ReadKey(afterKey);
		EXPECT_EQ("after", afterKey);
		int32_t afterValue = 0;
		ASSERT_EQ(BitSerializer::SerializationResult::Value, this->mJsonReader->ReadValue(afterValue));
		EXPECT_EQ(3, afterValue);

		ASSERT_TRUE(this->mJsonReader->IsObjectEnd());
		this->mJsonReader->CloseObject(true);
		EXPECT_TRUE(this->mJsonReader->IsEnd());
	}
}

#pragma warning(pop)
