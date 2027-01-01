/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include "bitserializer/csv_archive.h"
#include "csv_reader_fixture.h"


using testing::Types;
typedef Types<BitSerializer::Csv::Detail::CsvStringReader, BitSerializer::Csv::Detail::CsvStreamReader> Implementations;

// Tests for all implementations of ICsvReader
TYPED_TEST_SUITE(CsvReaderTest, Implementations, );

//------------------------------------------------------------------------------


TYPED_TEST(CsvReaderTest, ShouldReturnZeroCurrentIndexAtTheBeginning)
{
	// Arrange
	const std::string csv = "Value1,Value2";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	EXPECT_EQ(0U, this->mCsvReader->GetCurrentIndex());
}

TYPED_TEST(CsvReaderTest, ShouldNoParseWhenInputStringIsEmpty)
{
	// Arrange
	const std::string csv;
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	EXPECT_FALSE(this->mCsvReader->ParseNextRow());
}

TYPED_TEST(CsvReaderTest, ShouldReadHeaders)
{
	// Arrange
	const std::string csv = R"(Column1,Column2,Column3
Value1,Value2,Value3)";
	this->PrepareCsvReader(csv, true);

	// Act / Assert
	ASSERT_EQ(3U, this->mCsvReader->GetHeadersCount());
	EXPECT_TRUE(this->mCsvReader->ParseNextRow());

	std::string_view header1, header3;
	ASSERT_TRUE(this->mCsvReader->SeekToHeader(0, header1));
	EXPECT_EQ("Column1", header1);
	ASSERT_TRUE(this->mCsvReader->SeekToHeader(2, header3));
	EXPECT_EQ("Column3", header3);

	std::string_view value3;
	this->mCsvReader->ReadValue(value3);
	EXPECT_EQ("Value3", value3);
}

TYPED_TEST(CsvReaderTest, ShouldReturnCurrentIndexWhenUsedHeader)
{
	// Arrange
	const std::string csv = R"(Column1,Column2,Column3
Value1,Value2,Value3
Value1,Value2,Value3
)";
	this->PrepareCsvReader(csv, true);

	// Act / Assert
	EXPECT_EQ(0U, this->mCsvReader->GetCurrentIndex());
	EXPECT_TRUE(this->mCsvReader->ParseNextRow());
	EXPECT_EQ(0U, this->mCsvReader->GetCurrentIndex());
	EXPECT_TRUE(this->mCsvReader->ParseNextRow());
	EXPECT_EQ(1U, this->mCsvReader->GetCurrentIndex());
}

TYPED_TEST(CsvReaderTest, ShouldReturnCurrentLineNumber)
{
	// Arrange
	const std::string csv = R"(Column1,Column2,Column3
Value1,Value2,Value3
Value1,Value2,Value3
)";
	this->PrepareCsvReader(csv, true);

	// Act / Assert
	EXPECT_EQ(1U, this->mCsvReader->GetCurrentLine());
	EXPECT_TRUE(this->mCsvReader->ParseNextRow());
	EXPECT_EQ(2U, this->mCsvReader->GetCurrentLine());
	EXPECT_TRUE(this->mCsvReader->ParseNextRow());
	EXPECT_EQ(3U, this->mCsvReader->GetCurrentLine());
}

TYPED_TEST(CsvReaderTest, ShouldReturnCurrentIndexWhenHeaderisNotUsed)
{
	// Arrange
	const std::string csv = R"(Value1,Value2
Value1,Value2
)";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	EXPECT_TRUE(this->mCsvReader->ParseNextRow());
	EXPECT_EQ(0U, this->mCsvReader->GetCurrentIndex());
	EXPECT_TRUE(this->mCsvReader->ParseNextRow());
	EXPECT_EQ(1U, this->mCsvReader->GetCurrentIndex());
}

TYPED_TEST(CsvReaderTest, ShouldReturnFalseWhenNotAllLinesParsed)
{
	// Arrange
	const std::string csv = R"(Column1,Column2,Column3
Value1,Value2,Value3
)";
	this->PrepareCsvReader(csv, true);

	// Act / Assert
	EXPECT_FALSE(this->mCsvReader->IsEnd());
}

TYPED_TEST(CsvReaderTest, ShouldReturnTrueWhenFileIsEmpty)
{
	// Arrange
	this->PrepareCsvReader("", false);

	// Act / Assert
	EXPECT_TRUE(this->mCsvReader->IsEnd());
}

TYPED_TEST(CsvReaderTest, ShouldThrowExceptionWhenExpectedHeaderButFileIsEmpty)
{
	// Arrange / Act / Assert
	EXPECT_THROW(this->PrepareCsvReader("", true), BitSerializer::ParsingException);
}

TYPED_TEST(CsvReaderTest, ShouldReturnTrueWhenEndOfFile)
{
	// Arrange
	const std::string csv = R"(Value1,Value2
)";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	EXPECT_TRUE(this->mCsvReader->ParseNextRow());
	EXPECT_TRUE(this->mCsvReader->IsEnd());
}

TYPED_TEST(CsvReaderTest, ShouldReturnTrueWhenEndOfFileWithoutLastCrLf)
{
	// Arrange
	const std::string csv = "Value1,Value2";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	EXPECT_TRUE(this->mCsvReader->ParseNextRow());
	EXPECT_TRUE(this->mCsvReader->IsEnd());
}

TYPED_TEST(CsvReaderTest, ShouldReturnTrueWhenSuccessParsedRow)
{
	// Arrange
	const std::string csv = R"(Column1
Value1
)";
	this->PrepareCsvReader(csv, true);

	// Act / Assert
	EXPECT_TRUE(this->mCsvReader->ParseNextRow());
}

TYPED_TEST(CsvReaderTest, ShouldReturnFalseWhenNoMoreRows)
{
	// Arrange
	const std::string csv = R"(Column1
Row1
)";
	this->PrepareCsvReader(csv, true);

	// Act / Assert
	EXPECT_TRUE(this->mCsvReader->ParseNextRow());
	EXPECT_FALSE(this->mCsvReader->ParseNextRow());
}

TYPED_TEST(CsvReaderTest, ShouldReturnFalseWhenNoAnyRows)
{
	// Arrange
	const std::string csv = R"(Column1)";
	this->PrepareCsvReader(csv, true);

	// Act / Assert
	EXPECT_FALSE(this->mCsvReader->ParseNextRow());
}

TYPED_TEST(CsvReaderTest, ShouldReadValueByHeaderName)
{
	// Arrange
	const std::string csv = R"(Column1,Column2,Column3
Value1,Value2,Value3
)";
	this->PrepareCsvReader(csv, true);

	// Act
	std::string_view actual;
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	EXPECT_TRUE(this->mCsvReader->ReadValue("Column2", actual));

	// Assert
	EXPECT_EQ("Value2", actual);
}

TYPED_TEST(CsvReaderTest, ShouldReturnFalseWhenKeyNotFound)
{
	// Arrange
	const std::string csv = R"(Column1,Column2
Value1,Value2
)";
	this->PrepareCsvReader(csv, true);

	// Act
	std::string_view actual = "not empty";
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());

	// Assert
	EXPECT_FALSE(this->mCsvReader->ReadValue("UnknownColumn", actual));
	EXPECT_TRUE(actual.empty());
}

TYPED_TEST(CsvReaderTest, ShouldReturnFalseWhenReadKeyedValueWithoutHeader)
{
	// Arrange
	const std::string csv = "Value1,Value2";
	this->PrepareCsvReader(csv, false);

	// Act
	std::string_view actual = "not empty";
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());

	// Assert
	EXPECT_FALSE(this->mCsvReader->ReadValue("Column1", actual));
	EXPECT_EQ("not empty", actual);
}

TYPED_TEST(CsvReaderTest, ShouldThrowExceptionWhenUnescapedDoubleQuotesInsideValue)
{
	// Arrange
	const std::string csv = R"("a"b"c")";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	EXPECT_THROW(this->mCsvReader->ParseNextRow(), BitSerializer::ParsingException);
}

TYPED_TEST(CsvReaderTest, ShouldReturnFalseWhenSeekToInvalidHeader)
{
	// Arrange
	const std::string csv = R"(Column1,Column2
Value1,Value2
)";
	this->PrepareCsvReader(csv, true);

	// Act
	std::string_view header;

	// Assert
	EXPECT_FALSE(this->mCsvReader->SeekToHeader(2, header));

	this->PrepareCsvReader(csv, false);
	EXPECT_FALSE(this->mCsvReader->SeekToHeader(0, header));
}

TYPED_TEST(CsvReaderTest, ShouldParseWithCustomSeparator)
{
	// Arrange
	const std::string csv = R"(Column1;Column2;Column3
Value1;Value2;Value3
)";
	this->PrepareCsvReader(csv, true, ';');

	// Act
	std::string_view actual;
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	EXPECT_TRUE(this->mCsvReader->ReadValue("Column2", actual));

	// Assert
	EXPECT_EQ("Value2", actual);
}

TYPED_TEST(CsvReaderTest, ShouldParseWithSpaceAsCustomSeparator)
{
	// Arrange
	const std::string csv = R"(Column1 Column2 Column3
Value1 Value2 Value3
)";
	this->PrepareCsvReader(csv, true, ' ');

	// Act
	std::string_view actual;
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	EXPECT_TRUE(this->mCsvReader->ReadValue("Column2", actual));

	// Assert
	EXPECT_EQ("Value2", actual);
}

TYPED_TEST(CsvReaderTest, ShouldReadValuesWithoutHeaders)
{
	// Arrange
	const std::string csv = R"(Value1,Value2)";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	std::string_view value1, value2;
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(value1);
	EXPECT_EQ("Value1", value1);
	this->mCsvReader->ReadValue(value2);
	EXPECT_EQ("Value2", value2);
}

TYPED_TEST(CsvReaderTest, ShouldParseMultipleRowsWithHeader)
{
	// Arrange
	const std::string csv = R"(Column1,Column2
Row1Col1,Row1Col2
Row2Col1,Row2Col2
)";
	this->PrepareCsvReader(csv, true);

	// Act / Assert
	std::string_view row1col1, row2col2;
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	EXPECT_TRUE(this->mCsvReader->ReadValue("Column1", row1col1));
	EXPECT_EQ("Row1Col1", row1col1);

	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue("Column2", row2col2);
	EXPECT_EQ("Row2Col2", row2col2);
}

TYPED_TEST(CsvReaderTest, ShouldParseMultipleRowsWithoutHeader)
{
	// Arrange
	const std::string csv = R"(Row1Col1,Row1Col2
Row2Col1,Row2Col2
)";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	std::string_view row1col1, row2col1, row2col2;
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(row1col1);
	EXPECT_EQ("Row1Col1", row1col1);
	
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(row2col1);
	this->mCsvReader->ReadValue(row2col2);
	EXPECT_EQ("Row2Col1", row2col1);
	EXPECT_EQ("Row2Col2", row2col2);
}

TYPED_TEST(CsvReaderTest, ShouldParseRowsWithEmptyValues)
{
	// Arrange
	const std::string csv = "Row1\n\n\nRow4\n";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	std::string_view row1, row2, row3, row4;
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(row1);
	EXPECT_EQ("Row1", row1);

	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(row2);
	EXPECT_EQ("", row2);

	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(row3);
	EXPECT_EQ("", row3);

	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(row4);
	EXPECT_EQ("Row4", row4);

	EXPECT_FALSE(this->mCsvReader->ParseNextRow());
}

TYPED_TEST(CsvReaderTest, ShouldParseLastRowWithEmptyValue)
{
	// Arrange
	const std::string csv = "Row1\n\n";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	std::string_view row1, row2;
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(row1);
	EXPECT_EQ("Row1", row1);

	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(row2);
	EXPECT_EQ("", row2);

	EXPECT_FALSE(this->mCsvReader->ParseNextRow());
}

TYPED_TEST(CsvReaderTest, ShouldParseRowWithoutLastLfCode)
{
	// Arrange
	const std::string csv = "Column1\r\nValue1";
	this->PrepareCsvReader(csv, true);

	// Act / Assert
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	std::string_view value1;
	this->mCsvReader->ReadValue("Column1", value1);
	EXPECT_EQ("Value1", value1);
}

TYPED_TEST(CsvReaderTest, ShouldParseRowsWithCrLfCodes)
{
	// Arrange
	const std::string csv = "Row1\r\nRow2\r\n";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	std::string_view row1, row2;
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(row1);
	EXPECT_EQ("Row1", row1);

	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(row2);
	EXPECT_EQ("Row2", row2);
}

TYPED_TEST(CsvReaderTest, ShouldParseRowsWithOnlyLfCode)
{
	// Arrange
	const std::string csv = "Row1\nRow2\n";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	std::string_view row1, row2;
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(row1);
	EXPECT_EQ("Row1", row1);
	
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(row2);
	EXPECT_EQ("Row2", row2);
}

TYPED_TEST(CsvReaderTest, ShouldParseRowsWithOnlyCrCode)
{
	// Arrange
	const std::string csv = "Row1\rRow2\r";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	std::string_view row1, row2;
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(row1);
	EXPECT_EQ("Row1", row1);

	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(row2);
	EXPECT_EQ("Row2", row2);
}

TYPED_TEST(CsvReaderTest, ShouldParseRowsWhenCrAtTheEndOfChunk)
{
	// This test is for CsvStreamReader only
	if constexpr (std::is_same_v<TypeParam, BitSerializer::Csv::Detail::CsvStreamReader>)
	{
		// Arrange
		constexpr size_t chunkSize = BitSerializer::Convert::Utf::EncodedStreamReader<char>::DefaultChunkSize;
		const std::string expectedFirstRow(chunkSize - 1, 'a');
		const std::string csv = expectedFirstRow + "\rRow2\r";
		this->PrepareCsvReader(csv, false);

		// Act / Assert
		std::string_view row1, row2;
		ASSERT_TRUE(this->mCsvReader->ParseNextRow());
		this->mCsvReader->ReadValue(row1);
		EXPECT_EQ(expectedFirstRow, row1);

		ASSERT_TRUE(this->mCsvReader->ParseNextRow());
		this->mCsvReader->ReadValue(row2);
		EXPECT_EQ("Row2", row2);
	}
}

TYPED_TEST(CsvReaderTest, ShouldParseRowsWhenCrLfInSeparateChunks)
{
	// This test is for CsvStreamReader only
	if constexpr (std::is_same_v<TypeParam, BitSerializer::Csv::Detail::CsvStreamReader>)
	{
		// Arrange
		constexpr size_t chunkSize = BitSerializer::Convert::Utf::EncodedStreamReader<char>::DefaultChunkSize;
		const std::string expectedRow1(chunkSize - 1, 'a');
		const std::string csv = expectedRow1 + "\r\nRow2\r\n";
		this->PrepareCsvReader(csv, false);

		// Act / Assert
		std::string_view row1, row2;
		ASSERT_TRUE(this->mCsvReader->ParseNextRow());
		this->mCsvReader->ReadValue(row1);
		EXPECT_EQ(expectedRow1, row1);

		ASSERT_TRUE(this->mCsvReader->ParseNextRow());
		this->mCsvReader->ReadValue(row2);
		EXPECT_EQ("Row2", row2);
	}
}

TYPED_TEST(CsvReaderTest, ShouldParseRowsWhenFileEndsWithCrAndSizeEqualToChunk)
{
	// This test is for CsvStreamReader only
	if constexpr (std::is_same_v<TypeParam, BitSerializer::Csv::Detail::CsvStreamReader>)
	{
		// Arrange
		constexpr size_t chunkSize = BitSerializer::Convert::Utf::EncodedStreamReader<char>::DefaultChunkSize;
		const std::string expectedFirstRow(chunkSize - 1, 'a');
		const std::string csv = expectedFirstRow + "\r";
		this->PrepareCsvReader(csv, false);

		// Act / Assert
		std::string_view row1;
		ASSERT_TRUE(this->mCsvReader->ParseNextRow());
		this->mCsvReader->ReadValue(row1);
		EXPECT_EQ(expectedFirstRow, row1);
		ASSERT_FALSE(this->mCsvReader->ParseNextRow());
	}
}

TYPED_TEST(CsvReaderTest, ShouldParseRowsWhenValuesInSeparateChunks)
{
	// This test is for CsvStreamReader only
	if constexpr (std::is_same_v<TypeParam, BitSerializer::Csv::Detail::CsvStreamReader>)
	{
		// Arrange
		constexpr size_t chunkSize = BitSerializer::Convert::Utf::EncodedStreamReader<char>::DefaultChunkSize;
		const std::string expectedValue1(chunkSize - 1, 'a');
		const std::string expectedValue2(chunkSize - 1, 'b');
		const std::string csv = expectedValue1 + "," + expectedValue2 + "\r";
		this->PrepareCsvReader(csv, false);

		// Act / Assert
		std::string_view value1, value2;
		ASSERT_TRUE(this->mCsvReader->ParseNextRow());
		this->mCsvReader->ReadValue(value1);
		EXPECT_EQ(expectedValue1, value1);
		this->mCsvReader->ReadValue(value2);
		EXPECT_EQ(expectedValue2, value2);
	}
}

TYPED_TEST(CsvReaderTest, ShouldReadValueWithEscapedDoubleQuotes)
{
	// Arrange
	const std::string csv = R"("Value""1""","Value""2")";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	std::string_view value1, value2;
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(value1);
	EXPECT_EQ(R"(Value"1")", value1);
	this->mCsvReader->ReadValue(value2);
	EXPECT_EQ(R"(Value"2)", value2);
}

TYPED_TEST(CsvReaderTest, ShouldReadEmptyQuotedValues)
{
	// Arrange
	const std::string csv = R"("","")";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	std::string_view value1, value2;
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(value1);
	EXPECT_EQ("", value1);
	this->mCsvReader->ReadValue(value2);
	EXPECT_EQ("", value2);
}

TYPED_TEST(CsvReaderTest, ShouldReadQuotedLineBreaksInValue)
{
	// Arrange
	const std::string csv = "Value1,\"Multi\r\nline\nvalue2\"";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	std::string_view value1, value2;
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(value1);
	EXPECT_EQ("Value1", value1);
	this->mCsvReader->ReadValue(value2);
	EXPECT_EQ("Multi\r\nline\nvalue2", value2);
}

TYPED_TEST(CsvReaderTest, ShouldReadQuotedSeparatorInValue)
{
	// Arrange
	const std::string csv = R"("Escaped separator: 1,2,3,4,5",Value2)";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	std::string_view value1;
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(value1);
	EXPECT_EQ("Escaped separator: 1,2,3,4,5", value1);
}

TYPED_TEST(CsvReaderTest, ShouldReadQuotedValuesWithHeader)
{
	// Arrange
	const std::string csv = R"(Column1,Column2
Value1,"Quoted:""1,2,3,4,5""")";
	this->PrepareCsvReader(csv, true);

	// Act / Assert
	std::string_view value1, value2;
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue("Column2", value2);
	EXPECT_EQ(R"(Quoted:"1,2,3,4,5")", value2);
	this->mCsvReader->ReadValue("Column1", value1);
	EXPECT_EQ("Value1", value1);
}

TYPED_TEST(CsvReaderTest, ShouldReadLargeValues)
{
	// Arrange
	constexpr size_t TestValSize = 10000;
	std::string expectedVal1(TestValSize, '_'), expectedVal2(TestValSize, '_');
	for (size_t i = 0; i < TestValSize; ++i) {
		expectedVal1[i] = static_cast<char>('A' + i % 26);
		expectedVal2[i] = static_cast<char>('a' + i % 26);
	}
	const std::string csv = "Column1,Column2\r\n" + expectedVal1 + "," + expectedVal2;
	this->PrepareCsvReader(csv, true);

	// Act / Assert
	std::string_view value1, value2;
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue("Column1", value1);
	EXPECT_EQ(expectedVal1, value1);
	this->mCsvReader->ReadValue("Column2", value2);
	EXPECT_EQ(expectedVal2, value2);
}

TYPED_TEST(CsvReaderTest, ShouldThrowExceptionWhenReadMoreValuesThanExistsInRow)
{
	// Arrange
	const std::string csv = "Value1,Value2";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	std::string_view value;
	ASSERT_TRUE(this->mCsvReader->ParseNextRow());
	this->mCsvReader->ReadValue(value);
	this->mCsvReader->ReadValue(value);
	EXPECT_THROW(this->mCsvReader->ReadValue(value), BitSerializer::SerializationException);
}

TYPED_TEST(CsvReaderTest, ShouldThrowExceptionWhenOnlyOneDoubleQuotes)
{
	// Arrange
	const std::string csv = R"(")";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	EXPECT_THROW(this->mCsvReader->ParseNextRow(), BitSerializer::ParsingException);
}

TYPED_TEST(CsvReaderTest, ShouldThrowExceptionWhenMissedStartDoubleQuotes)
{
	// Arrange
	const std::string csv = R"(Value1",Value2")";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	EXPECT_THROW(this->mCsvReader->ParseNextRow(), BitSerializer::ParsingException);
}

TYPED_TEST(CsvReaderTest, ShouldThrowExceptionWhenMissedEndDoubleQuotes)
{
	// Arrange
	const std::string csv = R"("Value1,"Value2)";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	EXPECT_THROW(this->mCsvReader->ParseNextRow(), BitSerializer::ParsingException);
}

TYPED_TEST(CsvReaderTest, ShouldThrowExceptionWhenSpaceInNotInDoubleQuotes)
{
	// Arrange
	const std::string csv = R"(Value1, "Value2")";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	EXPECT_THROW(this->mCsvReader->ParseNextRow(), BitSerializer::ParsingException);
}

TYPED_TEST(CsvReaderTest, ShouldThrowExceptionWhenNotEscapedDoubleQuotes)
{
	// Arrange
	const std::string csv = R"("Value1","Value"2")";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	EXPECT_THROW(this->mCsvReader->ParseNextRow(), BitSerializer::ParsingException);
}

TYPED_TEST(CsvReaderTest, ShouldThrowExceptionWhenNotEscapedMultipleDoubleQuotes)
{
	// Arrange
	const std::string csv = R"(Value1,Value" "2)";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	EXPECT_THROW(this->mCsvReader->ParseNextRow(), BitSerializer::ParsingException);
}

TYPED_TEST(CsvReaderTest, ShouldThrowExceptionWhenMismatchNumberOfHeadersAndValues)
{
	// Arrange
	const std::string csv = R"(Column1,Column2
Value1,Value2,Value3
)";
	this->PrepareCsvReader(csv, true);

	// Act / Assert
	EXPECT_THROW(this->mCsvReader->ParseNextRow(), BitSerializer::ParsingException);
}

TYPED_TEST(CsvReaderTest, ShouldThrowExceptionWhenMismatchNumberOfValuesInRows)
{
	// Arrange
	const std::string csv = R"(Value1,Value2,Value3
Value1,Value2,Value3,Value4
)";
	this->PrepareCsvReader(csv, false);

	// Act / Assert
	EXPECT_TRUE(this->mCsvReader->ParseNextRow());
	EXPECT_THROW(this->mCsvReader->ParseNextRow(), BitSerializer::ParsingException);
}

TYPED_TEST(CsvReaderTest, ShouldThrowParsingExceptionOnInvalidUtfWhenPolicyThrowError)
{
	// This test is for CsvStreamReader only (CsvStringReader doesn't decode UTF)
	if constexpr (std::is_same_v<TypeParam, BitSerializer::Csv::Detail::CsvStreamReader>)
	{
		// Arrange: UTF-16LE (triggers non-raw mode) with lone high surrogate
		const char utf16Data[] = {
			'\xFF', '\xFE',                   // BOM
			'A', '\x00', '\n', '\x00',         // "A\n" in UTF-16LE (valid first row)
			'\x00', '\xD8'                     // lone high surrogate (invalid)
		};
		const std::string inputData(utf16Data, sizeof(utf16Data));

		// Act / Assert: error is detected during first ParseNextLine() in constructor
		bool thrown = false;
		try
		{
			std::istringstream s(inputData);
			BitSerializer::Csv::Detail::CsvStreamReader(s, true, ',',
				BitSerializer::Convert::Utf::UtfEncodingErrorPolicy::ThrowError);
		}
		catch (const BitSerializer::ParsingException&)
		{
			thrown = true;
		}
		EXPECT_TRUE(thrown);
	}
}

TYPED_TEST(CsvReaderTest, ShouldReadTruncatedUtf16TailAsReplacementWhenPolicySkip)
{
	if constexpr (std::is_same_v<TypeParam, BitSerializer::Csv::Detail::CsvStreamReader>)
	{
		// UTF-16LE with a valid header row and a lone high surrogate at the end of the stream
		const char utf16Data[] = {
			'\xFF', '\xFE',
			'A', '\x00', '\n', '\x00',
			'\x00', '\xD8'
		};
		const std::string inputData(utf16Data, sizeof(utf16Data));
		this->PrepareCsvReader(inputData, true, ',', BitSerializer::Convert::Utf::UtfEncodingErrorPolicy::Skip);

		ASSERT_EQ(1U, this->mCsvReader->GetHeadersCount());
		std::string_view header;
		ASSERT_TRUE(this->mCsvReader->SeekToHeader(0, header));
		EXPECT_EQ("A", header);

		ASSERT_TRUE(this->mCsvReader->ParseNextRow());
		std::string_view value;
		this->mCsvReader->ReadValue(value);
		EXPECT_EQ("\xEF\xBF\xBD", value);
		EXPECT_FALSE(this->mCsvReader->ParseNextRow());
	}
}
