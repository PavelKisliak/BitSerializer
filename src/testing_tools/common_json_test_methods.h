/*******************************************************************************
* Copyright (C) 2018-2025 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <array>
#include <sstream>
#include <vector>
#include "gtest/gtest.h"
#include "common_test_entities.h"

// NOLINTBEGIN(bugprone-unchecked-optional-access)

/**
 * @brief Tests that the archive correctly returns the current path within an object scope during loading.
 */
template <typename TArchive>
void TestGetPathInJsonObjectScopeWhenLoading()
{
	// Arrange
	TestClassWithSubType<TestPointClass> testObj;
	::BuildFixture(testObj);
	using OutputFormat = typename TArchive::preferred_output_type;
	OutputFormat outputData;
	BitSerializer::SaveObject<TArchive>(testObj, outputData);

	// Act / Assert
	BitSerializer::SerializationOptions options;
	BitSerializer::SerializationContext context(options);
	typename TArchive::input_archive_type inputArchive(static_cast<const OutputFormat&>(outputData), context);
	ASSERT_EQ(inputArchive.GetPath().ToString(), "");
	size_t mapSize = 0;
	auto objScope = inputArchive.OpenObjectScope(mapSize);
	ASSERT_TRUE(objScope.IsOpened());
	ASSERT_EQ(objScope.GetPath().ToString(), "");

	const auto objectKey = BitSerializer::Convert::To<typename TArchive::key_type>("TestValue");
	const auto expectedObjectPath = TArchive::path_separator + std::string("TestValue");
	auto subScope = objScope.OpenObjectScope(objectKey, 0);
	ASSERT_TRUE(subScope.IsOpened());
	ASSERT_EQ(subScope.GetPath().ToString(), expectedObjectPath);
}

/**
 * @brief Tests that object keys are escaped in paths according to JSON Pointer (RFC 6901).
 */
template <typename TArchive>
void TestGetPathEscapesKeysInObjectScope()
{
	const std::vector<std::pair<std::string, std::string>> testCases{
		{ "a/b", "/a~1b" },
		{ "/", "/~1" },
		{ "a~b", "/a~0b" },
		{ "~1", "/~01" },
		{ "", "/" }
	};

	for (const auto& [key, expectedPath] : testCases)
	{
		SCOPED_TRACE(key);
		// Arrange
		TestClassWithDynamicKey<TestPointClass> testObj(key);
		::BuildFixture(testObj.Value);
		using OutputFormat = typename TArchive::preferred_output_type;
		OutputFormat outputData;
		BitSerializer::SaveObject<TArchive>(testObj, outputData);

		// Act / Assert
		BitSerializer::SerializationOptions options;
		BitSerializer::SerializationContext context(options);
		typename TArchive::input_archive_type inputArchive(static_cast<const OutputFormat&>(outputData), context);
		auto objScope = inputArchive.OpenObjectScope(0);
		ASSERT_TRUE(objScope.IsOpened());

		const auto objectKey = BitSerializer::Convert::To<typename TArchive::key_type>(key);
		auto subScope = objScope.OpenObjectScope(objectKey, 0);
		ASSERT_TRUE(subScope.IsOpened());
		ASSERT_EQ(subScope.GetPath().ToString(), expectedPath);
	}
}

namespace common_json_path_test_detail
{
	struct NestedSource
	{
		int Value = 1;

		template <typename TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("other", Value);
		}
	};

	struct Source
	{
		std::array<NestedSource, 2> Items;

		template <typename TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("a/b", Items);
		}
	};

	struct NestedTarget
	{
		int Value = 0;

		template <typename TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("c~d", Value, BitSerializer::Validate::Required());
		}
	};

	struct Target
	{
		std::array<NestedTarget, 2> Items;

		template <typename TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("a/b", Items);
		}
	};

	struct MatrixSource
	{
		std::array<std::array<NestedSource, 1>, 2> Items;

		template <typename TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("a/b", Items);
		}
	};

	struct MatrixTarget
	{
		std::array<std::array<NestedTarget, 1>, 2> Items;

		template <typename TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("a/b", Items);
		}
	};
}

/**
 * @brief Tests that validation paths inside nested arrays use 0-based index and escaped keys.
 */
template <typename TArchive>
void TestValidationPathInNestedArray()
{
	using OutputFormat = typename TArchive::preferred_output_type;
	OutputFormat outputData;
	common_json_path_test_detail::Source source;
	BitSerializer::SaveObject<TArchive>(source, outputData);

	common_json_path_test_detail::Target actual;
	const auto ex = GTestExpectException<BitSerializer::ValidationException>([&] {
		BitSerializer::LoadObject<TArchive>(actual, outputData);
	});
	const auto& validationErrors = ex.GetValidationErrors();
	ASSERT_EQ(2U, validationErrors.size());
	EXPECT_NE(validationErrors.cend(), validationErrors.find("/a~1b/0/c~0d"));
	EXPECT_NE(validationErrors.cend(), validationErrors.find("/a~1b/1/c~0d"));

	std::istringstream stream(static_cast<const std::string&>(outputData));
	common_json_path_test_detail::Target streamActual;
	const auto streamEx = GTestExpectException<BitSerializer::ValidationException>([&] {
		BitSerializer::LoadObject<TArchive>(streamActual, stream);
	});
	const auto& streamValidationErrors = streamEx.GetValidationErrors();
	ASSERT_EQ(2U, streamValidationErrors.size());
	EXPECT_NE(streamValidationErrors.cend(), streamValidationErrors.find("/a~1b/0/c~0d"));
	EXPECT_NE(streamValidationErrors.cend(), streamValidationErrors.find("/a~1b/1/c~0d"));

	OutputFormat matrixData;
	common_json_path_test_detail::MatrixSource matrixSource;
	BitSerializer::SaveObject<TArchive>(matrixSource, matrixData);

	common_json_path_test_detail::MatrixTarget matrixActual;
	const auto matrixEx = GTestExpectException<BitSerializer::ValidationException>([&] {
		BitSerializer::LoadObject<TArchive>(matrixActual, matrixData);
	});
	const auto& matrixValidationErrors = matrixEx.GetValidationErrors();
	ASSERT_EQ(2U, matrixValidationErrors.size());
	EXPECT_NE(matrixValidationErrors.cend(), matrixValidationErrors.find("/a~1b/0/0/c~0d"));
	EXPECT_NE(matrixValidationErrors.cend(), matrixValidationErrors.find("/a~1b/1/0/c~0d"));

	std::istringstream matrixStream(static_cast<const std::string&>(matrixData));
	common_json_path_test_detail::MatrixTarget matrixStreamActual;
	const auto matrixStreamEx = GTestExpectException<BitSerializer::ValidationException>([&] {
		BitSerializer::LoadObject<TArchive>(matrixStreamActual, matrixStream);
	});
	const auto& matrixStreamValidationErrors = matrixStreamEx.GetValidationErrors();
	ASSERT_EQ(2U, matrixStreamValidationErrors.size());
	EXPECT_NE(matrixStreamValidationErrors.cend(), matrixStreamValidationErrors.find("/a~1b/0/0/c~0d"));
	EXPECT_NE(matrixStreamValidationErrors.cend(), matrixStreamValidationErrors.find("/a~1b/1/0/c~0d"));
}

/**
 * @brief Tests that the archive correctly returns the current path within an object scope during saving.
 */
template <typename TArchive>
void TestGetPathInJsonObjectScopeWhenSaving()
{
	// Arrange
	using OutputFormat = typename TArchive::preferred_output_type;
	OutputFormat outputData;
	BitSerializer::SerializationOptions options;
	BitSerializer::SerializationContext context(options);
	typename TArchive::output_archive_type outputArchive(outputData, context);

	// Act / Assert
	ASSERT_EQ(outputArchive.GetPath().ToString(), "");
	size_t mapSize = 0;
	auto objScope = outputArchive.OpenObjectScope(mapSize);
	ASSERT_TRUE(objScope.IsOpened());
	ASSERT_EQ(objScope.GetPath().ToString(), "");

	const auto objectKey = BitSerializer::Convert::To<typename TArchive::key_type>("TestValue");
	auto subScope = objScope.OpenObjectScope(objectKey, mapSize);
	ASSERT_TRUE(subScope.IsOpened());
	ASSERT_EQ(subScope.GetPath().ToString(), TArchive::path_separator + BitSerializer::Convert::ToString(objectKey));
}

/**
 * @brief Tests that the archive correctly returns the current path within an array scope during loading.
 */
template <typename TArchive>
void TestGetPathInJsonArrayScopeWhenLoading()
{
	// Arrange
	using TestType = TestClassWithSubTwoDimArray<int>;
	TestType testObj;
	::BuildFixture(testObj);

	using OutputFormat = typename TArchive::preferred_output_type;
	OutputFormat outputData;
	BitSerializer::SaveObject<TArchive>(testObj, outputData);

	// Act / Assert
	BitSerializer::SerializationOptions options;
	BitSerializer::SerializationContext context(options);
	typename TArchive::input_archive_type inputArchive(static_cast<const OutputFormat&>(outputData), context);
	ASSERT_EQ(inputArchive.GetPath().ToString(), "");
	size_t mapSize = 0;
	auto objScope = inputArchive.OpenObjectScope(mapSize);
	ASSERT_TRUE(objScope.IsOpened());
	ASSERT_EQ(objScope.GetPath().ToString(), "");

	const auto arrayKey = BitSerializer::Convert::To<typename TArchive::key_type>("TestTwoDimArray");
	const auto expectedObjectPath = TArchive::path_separator + std::string("TestTwoDimArray");
	auto arrayScope = objScope.OpenArrayScope(arrayKey, TestType::Array1stLevelSize);
	ASSERT_TRUE(arrayScope.IsOpened());
	ASSERT_EQ(arrayScope.GetPath().ToString(), expectedObjectPath + TArchive::path_separator + "0");

	int loadValue;
	for (size_t k = 0; k < TestType::Array1stLevelSize; k++)
	{
		auto subArrayScope = arrayScope.OpenArrayScope(TestType::Array2stLevelSize);
		ASSERT_TRUE(subArrayScope.IsOpened());

		for (size_t i = 0; i < TestType::Array2stLevelSize; i++)
		{
			auto expectedPath = expectedObjectPath
				+ TArchive::path_separator + BitSerializer::Convert::ToString(k)
				+ TArchive::path_separator + BitSerializer::Convert::ToString(i);
			ASSERT_EQ(subArrayScope.GetPath().ToString(), expectedPath);
			ASSERT_EQ(BitSerializer::SerializationResult::Value, subArrayScope.SerializeValue(loadValue));
		}
	}
}

/**
 * @brief Tests that root array scopes return paths for an empty and a non-empty root array.
 */
template <typename TArchive>
void TestGetPathInRootArrayScopeWhenLoading()
{
	using OutputFormat = typename TArchive::preferred_output_type;
	using TestType = TestPointClass;

	BitSerializer::SerializationOptions options;

	std::vector<TestType> emptySource;
	OutputFormat emptyData;
	BitSerializer::SaveObject<TArchive>(emptySource, emptyData);
	BitSerializer::SerializationContext emptyContext(options);
	typename TArchive::input_archive_type emptyArchive(static_cast<const OutputFormat&>(emptyData), emptyContext);
	ASSERT_EQ(emptyArchive.GetPath().ToString(), "");
	auto emptyArrayScope = emptyArchive.OpenArrayScope(0);
	ASSERT_TRUE(emptyArrayScope.IsOpened());
	EXPECT_EQ(emptyArrayScope.GetPath().ToString(), TArchive::path_separator + std::string("0"));
	EXPECT_TRUE(emptyArrayScope.IsEnd());

	std::vector<TestType> sourceItems(1);
	sourceItems[0] = TestType(1, 2);
	OutputFormat data;
	BitSerializer::SaveObject<TArchive>(sourceItems, data);
	BitSerializer::SerializationContext context(options);
	typename TArchive::input_archive_type inputArchive(static_cast<const OutputFormat&>(data), context);
	ASSERT_EQ(inputArchive.GetPath().ToString(), "");
	auto arrayScope = inputArchive.OpenArrayScope(1);
	ASSERT_TRUE(arrayScope.IsOpened());
	EXPECT_EQ(arrayScope.GetPath().ToString(), TArchive::path_separator + std::string("0"));

	auto itemScope = arrayScope.OpenObjectScope(0);
	ASSERT_TRUE(itemScope.IsOpened());
	EXPECT_EQ(itemScope.GetPath().ToString(), TArchive::path_separator + std::string("0"));

	const auto keyX = BitSerializer::Convert::To<typename TArchive::key_type>("x");
	const auto keyY = BitSerializer::Convert::To<typename TArchive::key_type>("y");
	TestType actual;
	ASSERT_EQ(BitSerializer::SerializationResult::Value, itemScope.SerializeValue(keyX, actual.x));
	ASSERT_EQ(BitSerializer::SerializationResult::Value, itemScope.SerializeValue(keyY, actual.y));
	EXPECT_EQ(1, actual.x);
	EXPECT_EQ(2, actual.y);
}

/**
 * @brief Tests that the archive correctly returns the current path within an array scope during saving.
 */
template <typename TArchive>
void TestGetPathInJsonArrayScopeWhenSaving()
{
	// Arrange
	constexpr size_t array1stLevelSize = 3, array2stLevelSize = 5;
	using OutputFormat = typename TArchive::preferred_output_type;
	OutputFormat outputData;
	BitSerializer::SerializationOptions options;
	BitSerializer::SerializationContext context(options);
	typename TArchive::output_archive_type outputArchive(outputData, context);

	// Act / Assert
	ASSERT_EQ(outputArchive.GetPath().ToString(), "");
	auto objScope = outputArchive.OpenObjectScope(1);
	ASSERT_TRUE(objScope.IsOpened());
	ASSERT_EQ(objScope.GetPath().ToString(), "");

	const auto arrayKey = BitSerializer::Convert::To<typename TArchive::key_type>("TestTwoDimArray");
	const auto expectedObjectPath = TArchive::path_separator + std::string("TestTwoDimArray");
	auto arrayScope = objScope.OpenArrayScope(arrayKey, array1stLevelSize);
	ASSERT_TRUE(arrayScope.IsOpened());
	ASSERT_EQ(arrayScope.GetPath().ToString(), expectedObjectPath + TArchive::path_separator + "0");

	int saveValue = 0x10203040;
	for (size_t k = 0; k < array1stLevelSize; k++)
	{
		auto subArrayScope = arrayScope.OpenArrayScope(array2stLevelSize);
		ASSERT_TRUE(subArrayScope.IsOpened());

		for (size_t i = 0; i < array2stLevelSize; i++)
		{
			auto expectedPath = expectedObjectPath
				+ TArchive::path_separator + BitSerializer::Convert::ToString(k)
				+ TArchive::path_separator + BitSerializer::Convert::ToString(i);
			ASSERT_EQ(subArrayScope.GetPath().ToString(), expectedPath);
			subArrayScope.SerializeValue(saveValue);
			const auto expectedPathAfterWrite = expectedObjectPath
				+ TArchive::path_separator + BitSerializer::Convert::ToString(k)
				+ TArchive::path_separator + BitSerializer::Convert::ToString(i + 1);
			ASSERT_EQ(subArrayScope.GetPath().ToString(), expectedPathAfterWrite);
		}
	}
}

/**
 * @brief Tests loading JSON from an encoded stream, with or without a byte order mark (BOM).
 */
template <typename TArchive, typename TUtfTraits>
void TestLoadJsonFromEncodedStream(const bool withBom)
{
	// Arrange
	using char_type = typename TUtfTraits::char_type;
	const std::string testAnsiJson = R"({"TestValue":"Hello world!"})";
	std::string sourceStr;
	// Add Bom (if required)
	if (withBom) {
		sourceStr.append(std::cbegin(TUtfTraits::bom), std::cend(TUtfTraits::bom));
	}

	std::basic_string<char_type> temp(
		BitSerializer::Memory::MakeIteratorAdapter<BitSerializer::Memory::Endian::native>(begin(testAnsiJson)),
		BitSerializer::Memory::MakeIteratorAdapter<BitSerializer::Memory::Endian::native>(cend(testAnsiJson)));

	if constexpr (TUtfTraits::endianness != BitSerializer::Memory::Endian::native) {
		BitSerializer::Memory::Reverse(begin(temp), end(temp));
	}
	sourceStr.append(reinterpret_cast<const char*>(temp.data()), temp.size() * sizeof(char_type));
	std::stringstream inputStream(sourceStr);

	// Act
	TestClassWithSubType<std::string> actual;
	BitSerializer::LoadObject<TArchive>(actual, inputStream);

	// Assert
	EXPECT_EQ("Hello world!", actual.GetValue());
}

/**
 * @brief Tests saving JSON to an encoded stream, with or without a byte order mark (BOM).
 */
template <typename TArchive, typename TUtfTraits>
void TestSaveJsonToEncodedStream(const bool withBom)
{
	// Arrange
	using char_type = typename TUtfTraits::char_type;
	using string_type = std::basic_string<char_type, std::char_traits<char_type>>;
	static_assert(sizeof(TUtfTraits::bom) % sizeof(char_type) == 0);

	const std::string expectedJsonInAnsi = R"({"TestValue":"Hello world!"})";
	const string_type expectedJson(std::cbegin(expectedJsonInAnsi), std::cend(expectedJsonInAnsi));

	std::stringstream outputStream;
	TestClassWithSubType<std::string> testObj("Hello world!");
	BitSerializer::SerializationOptions serializationOptions;
	serializationOptions.streamOptions.writeBom = withBom;
	serializationOptions.streamOptions.encoding = TUtfTraits::utfType;

	// Act
	BitSerializer::SaveObject<TArchive>(testObj, outputStream, serializationOptions);

	// Assert
	const auto data = outputStream.str();
	const char* dataIt = data.data();
	auto dataSize = data.size();
	// Test BOM
	if (withBom)
	{
		EXPECT_TRUE(data.size() > sizeof(TUtfTraits::bom));
		std::vector<char> actualBom(dataIt, dataIt + sizeof(TUtfTraits::bom));
		std::vector<char> expectedBom(std::cbegin(TUtfTraits::bom), std::cend(TUtfTraits::bom));
		dataIt += sizeof(TUtfTraits::bom);
		dataSize -= sizeof(TUtfTraits::bom);
		EXPECT_EQ(expectedBom, actualBom);
	}
	// Simple UTF decoding (just for ANSI range)
	string_type actualJson;
	const typename string_type::size_type targetCharCount = dataSize / sizeof(char_type);
	actualJson.append(reinterpret_cast<const char_type*>(dataIt), targetCharCount);
	if constexpr (TUtfTraits::endianness != BitSerializer::Memory::Endian::native) {
		BitSerializer::Memory::Reverse(actualJson.begin(), actualJson.end());
	}
	// Test JSON
	EXPECT_EQ(expectedJson, actualJson);
}

/**
 * @brief Tests saving JSON with pretty-printing enabled.
 */
template <typename TArchive>
void TestSaveFormattedJson()
{
	// Arrange
	typename TArchive::preferred_output_type outputStr;
	TestClassWithSubType<std::string> testObj("Hello world!");
	BitSerializer::SerializationOptions serializationOptions;
	serializationOptions.formatOptions.enableFormat = true;
	serializationOptions.formatOptions.paddingChar = ' ';
	serializationOptions.formatOptions.paddingCharNum = 2;

	// Act
	BitSerializer::SaveObject<TArchive>(testObj, outputStr, serializationOptions);

	// Assert
	const auto expected = BitSerializer::Convert::To<typename TArchive::preferred_output_type>(
		"{\n"
		"  \"TestValue\": \"Hello world!\"\n"
		"}");
	EXPECT_EQ(expected, outputStr);
}

// NOLINTEND(bugprone-unchecked-optional-access)
