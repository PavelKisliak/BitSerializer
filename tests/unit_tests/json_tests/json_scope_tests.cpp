/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include <istream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include "gtest/gtest.h"
#include "bitserializer/json_archive.h"
#include "bitserializer/types/std/optional.h"

namespace
{
	template <BitSerializer::ArchiveType TFormat, typename TInput>
	void AssertVisitKeysWithEmptyKeyReadingValues(TInput&& input,
		const std::vector<std::pair<std::string, int>>& expected)
	{
		const BitSerializer::SerializationOptions options;
		BitSerializer::SerializationContext context(options);
		typename BitSerializer::Json::JsonArchiveWith<TFormat>::input_archive_type inputArchive(input, context);
		auto objectScope = inputArchive.OpenObjectScope(0);
		ASSERT_TRUE(objectScope.IsOpened());

		std::vector<std::pair<std::string, int>> actual;
		ASSERT_NO_THROW(objectScope.VisitKeys([&objectScope, &actual](auto&& key)
		{
			const std::string currentKey(key);
			int value = 0;
			EXPECT_EQ(BitSerializer::SerializationResult::Value, objectScope.SerializeValue(currentKey, value));
			actual.emplace_back(currentKey, value);
		}));
		EXPECT_EQ(expected, actual);
	}

	template <BitSerializer::ArchiveType TFormat, typename TInput>
	void AssertVisitKeysWithEmptyKeySkippingValues(TInput&& input,
		const std::vector<std::string>& expectedKeys)
	{
		const BitSerializer::SerializationOptions options;
		BitSerializer::SerializationContext context(options);
		typename BitSerializer::Json::JsonArchiveWith<TFormat>::input_archive_type inputArchive(input, context);
		auto objectScope = inputArchive.OpenObjectScope(0);
		ASSERT_TRUE(objectScope.IsOpened());

		std::vector<std::string> actualKeys;
		ASSERT_NO_THROW(objectScope.VisitKeys([&actualKeys](auto&& key)
		{
			actualKeys.emplace_back(key);
		}));
		EXPECT_EQ(expectedKeys, actualKeys);
	}

	template <BitSerializer::ArchiveType TFormat, typename TInput>
	void AssertVisitKeysCanRewind(TInput&& input, const std::vector<std::string>& expectedKeys)
	{
		const BitSerializer::SerializationOptions options;
		BitSerializer::SerializationContext context(options);
		typename BitSerializer::Json::JsonArchiveWith<TFormat>::input_archive_type inputArchive(input, context);
		auto objectScope = inputArchive.OpenObjectScope(0);
		ASSERT_TRUE(objectScope.IsOpened());

		const auto collectKeys = [&objectScope](std::vector<std::string>& keys)
		{
			objectScope.VisitKeys([&keys](auto&& key)
			{
				keys.emplace_back(key);
			});
		};

		std::vector<std::string> firstPassKeys;
		std::vector<std::string> secondPassKeys;
		ASSERT_NO_THROW(collectKeys(firstPassKeys));
		ASSERT_NO_THROW(collectKeys(secondPassKeys));
		EXPECT_EQ(expectedKeys, firstPassKeys);
		EXPECT_EQ(expectedKeys, secondPassKeys);
	}

	template <BitSerializer::ArchiveType TFormat, typename TInput>
	void AssertVisitKeysAfterPartialRead(TInput&& input, const std::vector<std::string>& expectedKeys)
	{
		const BitSerializer::SerializationOptions options;
		BitSerializer::SerializationContext context(options);
		typename BitSerializer::Json::JsonArchiveWith<TFormat>::input_archive_type inputArchive(input, context);
		auto objectScope = inputArchive.OpenObjectScope(0);
		ASSERT_TRUE(objectScope.IsOpened());

		const std::string firstKey = "a";
		int firstValue = 0;
		ASSERT_EQ(BitSerializer::SerializationResult::Value, objectScope.SerializeValue(firstKey, firstValue));
		EXPECT_EQ(1, firstValue);

		std::vector<std::string> actualKeys;
		ASSERT_NO_THROW(objectScope.VisitKeys([&actualKeys](auto&& key)
		{
			actualKeys.emplace_back(key);
		}));
		EXPECT_EQ(expectedKeys, actualKeys);
	}

	template <BitSerializer::ArchiveType TFormat, typename TInput>
	void AssertSerializeValue(TInput&& input, const std::string& key, bool expectedFound, int expectedValue)
	{
		const BitSerializer::SerializationOptions options;
		BitSerializer::SerializationContext context(options);
		typename BitSerializer::Json::JsonArchiveWith<TFormat>::input_archive_type inputArchive(input, context);
		auto objectScope = inputArchive.OpenObjectScope(0);
		ASSERT_TRUE(objectScope.IsOpened());

		int actualValue = 0;
		const auto actualResult = objectScope.SerializeValue(key, actualValue);
		EXPECT_EQ(expectedFound ? BitSerializer::SerializationResult::Value : BitSerializer::SerializationResult::Absent, actualResult);
		if (expectedFound)
		{
			EXPECT_EQ(expectedValue, actualValue);
		}
	}

	template <BitSerializer::ArchiveType TFormat, typename TInput>
	void AssertNestedReadScopesPropagateTraits(TInput&& input)
	{
		using JsonArchiveType = BitSerializer::Json::JsonArchiveWith<TFormat>;
		using TRaw = typename JsonArchiveType::raw_type;

		const BitSerializer::SerializationOptions options;
		BitSerializer::SerializationContext context(options);
		typename JsonArchiveType::input_archive_type inputArchive(input, context);

		auto rootScope = inputArchive.OpenObjectScope(0);
		ASSERT_TRUE(rootScope.IsOpened());
		using TRootScope = std::remove_reference_t<decltype(rootScope)>;
		static_assert(TRootScope::archive_type == TFormat);
		static_assert(std::is_same_v<typename TRootScope::string_view_type, typename JsonArchiveType::string_view_type>);
		static_assert(std::is_same_v<typename TRootScope::raw_type, TRaw>);

		{
			auto objectScope = rootScope.OpenObjectScope("nested", 0);
			ASSERT_TRUE(objectScope.IsOpened());
			using TObjectScope = std::remove_reference_t<decltype(objectScope)>;
			static_assert(TObjectScope::archive_type == TFormat);
			static_assert(std::is_same_v<typename TObjectScope::string_view_type, typename JsonArchiveType::string_view_type>);
			static_assert(std::is_same_v<typename TObjectScope::raw_type, TRaw>);

			typename TObjectScope::raw_type raw;
			EXPECT_EQ(BitSerializer::SerializationResult::Value, objectScope.SerializeValue("value", raw));
			EXPECT_EQ(R"({"x":1})", raw.Get());
		}

		{
			auto arrayScope = rootScope.OpenArrayScope("items", 0);
			ASSERT_TRUE(arrayScope.IsOpened());
			using TArrayScope = std::remove_reference_t<decltype(arrayScope)>;
			static_assert(TArrayScope::archive_type == TFormat);
			static_assert(std::is_same_v<typename TArrayScope::string_view_type, typename JsonArchiveType::string_view_type>);
			static_assert(std::is_same_v<typename TArrayScope::raw_type, TRaw>);

			typename TArrayScope::raw_type raw;
			EXPECT_EQ(BitSerializer::SerializationResult::Value, arrayScope.SerializeValue(raw));
			EXPECT_EQ(R"([1,2])", raw.Get());
		}
	}

	template <BitSerializer::ArchiveType TFormat>
	void AssertNestedReadScopesPropagateTraits()
	{
		const std::string json = R"({"nested":{"value":{"x":1}},"items":[[1,2]]})";
		AssertNestedReadScopesPropagateTraits<TFormat>(json);
		std::istringstream stream(json);
		AssertNestedReadScopesPropagateTraits<TFormat>(stream);
	}

	template <BitSerializer::ArchiveType TFormat, typename TInput>
	void AssertObjectPathEscapesTokens(TInput&& input)
	{
		using JsonArchiveType = BitSerializer::Json::JsonArchiveWith<TFormat>;

		const BitSerializer::SerializationOptions options;
		BitSerializer::SerializationContext context(options);
		typename JsonArchiveType::input_archive_type inputArchive(input, context);

		auto rootScope = inputArchive.OpenObjectScope(0);
		ASSERT_TRUE(rootScope.IsOpened());

		auto objectScope = rootScope.OpenObjectScope("a/b", 0);
		ASSERT_TRUE(objectScope.IsOpened());
		EXPECT_EQ("/a~1b", objectScope.GetPath().ToString());

		std::vector<std::string> actualPaths;
		ASSERT_NO_THROW(objectScope.VisitKeys([&objectScope, &actualPaths](auto&& key)
		{
			const std::string currentKey(key);
			actualPaths.emplace_back(objectScope.GetPath().ToString());
			int value = 0;
			EXPECT_EQ(BitSerializer::SerializationResult::Value, objectScope.SerializeValue(currentKey, value));
		}));

		const std::vector<std::string> expectedPaths{ "/a~1b/c~0d", "/a~1b/" };
		EXPECT_EQ(expectedPaths, actualPaths);
	}
}

//-----------------------------------------------------------------------------
// Tests of visiting object keys with an empty key
//-----------------------------------------------------------------------------
TEST(JsonReadObjectScope, ShouldVisitKeysWithEmptyKeyWhenReadingValues)
{
	const std::vector<std::pair<std::string, std::vector<std::pair<std::string, int>>>> testCases{
		{ R"({"": 1, "a": 2})", { {"", 1}, {"a", 2} } },
		{ R"({"a": 1, "": 2, "b": 3})", { {"a", 1}, {"", 2}, {"b", 3} } },
		{ R"({"a": 1, "": 2})", { {"a", 1}, {"", 2} } },
		{ R"({"": 1})", { {"", 1} } }
	};

	for (const auto& [json, expected] : testCases)
	{
		SCOPED_TRACE(json);
		AssertVisitKeysWithEmptyKeyReadingValues<BitSerializer::ArchiveType::Json>(json, expected);
	}

	const std::string json = R"({"": 1, "a": 2})";
	const std::vector<std::pair<std::string, int>> expected{ {"", 1}, {"a", 2} };
	std::istringstream stream(json);
	AssertVisitKeysWithEmptyKeyReadingValues<BitSerializer::ArchiveType::Json>(stream, expected);
	AssertVisitKeysWithEmptyKeyReadingValues<BitSerializer::ArchiveType::Jsonc>(json, expected);
}

TEST(JsonReadObjectScope, ShouldVisitKeysWithEmptyKeyWhenSkippingValues)
{
	const std::vector<std::pair<std::string, std::vector<std::string>>> testCases{
		{ R"({"": 1, "a": 2})", { "", "a" } },
		{ R"({"a": 1, "": 2, "b": 3})", { "a", "", "b" } },
		{ R"({"a": 1, "": 2})", { "a", "" } },
		{ R"({"": 1})", { "" } }
	};

	for (const auto& [json, expectedKeys] : testCases)
	{
		SCOPED_TRACE(json);
		AssertVisitKeysWithEmptyKeySkippingValues<BitSerializer::ArchiveType::Json>(json, expectedKeys);
	}

	const std::string json = R"({"": 1, "a": 2})";
	const std::vector<std::string> expectedKeys{ "", "a" };
	std::istringstream stream(json);
	AssertVisitKeysWithEmptyKeySkippingValues<BitSerializer::ArchiveType::Json>(stream, expectedKeys);
	AssertVisitKeysWithEmptyKeySkippingValues<BitSerializer::ArchiveType::Jsonc>(json, expectedKeys);
}

//-----------------------------------------------------------------------------
// Tests of VisitKeys rewind
//-----------------------------------------------------------------------------
TEST(JsonReadObjectScope, ShouldVisitKeysAfterRewind)
{
	const std::string json = R"({"": 1, "a": 2, "b": 3})";
	const std::vector<std::string> expectedKeys{ "", "a", "b" };
	AssertVisitKeysCanRewind<BitSerializer::ArchiveType::Json>(json, expectedKeys);
	std::istringstream stream(json);
	AssertVisitKeysCanRewind<BitSerializer::ArchiveType::Json>(stream, expectedKeys);
}

TEST(JsonReadObjectScope, ShouldVisitKeysAfterPartialRead)
{
	const std::string json = R"({"a": 1, "": 2, "b": 3})";
	const std::vector<std::string> expectedKeys{ "a", "", "b" };
	AssertVisitKeysAfterPartialRead<BitSerializer::ArchiveType::Json>(json, expectedKeys);
	std::istringstream stream(json);
	AssertVisitKeysAfterPartialRead<BitSerializer::ArchiveType::Json>(stream, expectedKeys);
}

//-----------------------------------------------------------------------------
// Tests of reading values by key with an empty key
//-----------------------------------------------------------------------------
TEST(JsonReadObjectScope, ShouldSkipEmptyKeyWhenFindingValue)
{
	const std::string json = R"({"": 7, "a": 2})";
	AssertSerializeValue<BitSerializer::ArchiveType::Json>(json, "a", true, 2);
	std::istringstream stream(json);
	AssertSerializeValue<BitSerializer::ArchiveType::Json>(stream, "a", true, 2);
}

TEST(JsonReadObjectScope, ShouldFindValueByEmptyKey)
{
	const std::string json = R"({"a": 1, "": 7, "b": 3})";
	AssertSerializeValue<BitSerializer::ArchiveType::Json>(json, "", true, 7);
	AssertSerializeValue<BitSerializer::ArchiveType::Json>(json, "b", true, 3);
	AssertSerializeValue<BitSerializer::ArchiveType::Jsonc>(json, "", true, 7);
	std::istringstream stream(json);
	AssertSerializeValue<BitSerializer::ArchiveType::Json>(stream, "", true, 7);
}

TEST(JsonReadObjectScope, ShouldReturnFalseWhenKeyIsMissingAfterEmptyKey)
{
	const std::string json = R"({"": 7})";
	AssertSerializeValue<BitSerializer::ArchiveType::Json>(json, "a", false, 0);
	std::istringstream stream(json);
	AssertSerializeValue<BitSerializer::ArchiveType::Json>(stream, "a", false, 0);
}

//-----------------------------------------------------------------------------
// Tests of GetPath with an empty key
//-----------------------------------------------------------------------------
TEST(JsonReadObjectScope, ShouldIncludeEmptyKeyInPath)
{
	const std::string json = R"({"": 1, "a": 2})";
	const BitSerializer::SerializationOptions options;
	BitSerializer::SerializationContext context(options);
	BitSerializer::Json::JsonArchive::input_archive_type inputArchive(json, context);
	auto objectScope = inputArchive.OpenObjectScope(0);
	ASSERT_TRUE(objectScope.IsOpened());

	std::vector<std::string> actualPaths;
	std::vector<int> actualValues;
	std::vector<std::string> pathsAfterReading;
	ASSERT_NO_THROW(objectScope.VisitKeys([&objectScope, &actualPaths, &actualValues, &pathsAfterReading](auto&& key)
	{
		const std::string currentKey(key);
		actualPaths.push_back(objectScope.GetPath().ToString());
		int value = 0;
		EXPECT_EQ(BitSerializer::SerializationResult::Value, objectScope.SerializeValue(currentKey, value));
		actualValues.push_back(value);
		pathsAfterReading.push_back(objectScope.GetPath().ToString());
	}));

	const std::vector<std::string> expectedPaths{ "/", "/a" };
	const std::vector<int> expectedValues{ 1, 2 };
	const std::vector<std::string> expectedPathsAfterReading{ "", "" };
	EXPECT_EQ(expectedPaths, actualPaths);
	EXPECT_EQ(expectedValues, actualValues);
	EXPECT_EQ(expectedPathsAfterReading, pathsAfterReading);
}

TEST(JsonReadObjectScope, ShouldIncludeEmptyKeyInNestedPath)
{
	const std::string json = R"({"outer": {"a": 1, "": 2}})";
	const BitSerializer::SerializationOptions options;
	BitSerializer::SerializationContext context(options);
	BitSerializer::Json::JsonArchive::input_archive_type inputArchive(json, context);
	auto rootScope = inputArchive.OpenObjectScope(0);
	ASSERT_TRUE(rootScope.IsOpened());

	std::vector<std::string> actualPaths;
	std::vector<int> actualValues;
	std::vector<std::string> pathsAfterReading;
	{
		const std::string outerKey = "outer";
		auto outerScope = rootScope.OpenObjectScope(outerKey, 0);
		ASSERT_TRUE(outerScope.IsOpened());
		EXPECT_EQ("/outer", outerScope.GetPath().ToString());

		ASSERT_NO_THROW(outerScope.VisitKeys([&outerScope, &actualPaths, &actualValues, &pathsAfterReading](auto&& key)
		{
			const std::string currentKey(key);
			actualPaths.push_back(outerScope.GetPath().ToString());
			int value = 0;
			EXPECT_EQ(BitSerializer::SerializationResult::Value, outerScope.SerializeValue(currentKey, value));
			actualValues.push_back(value);
			pathsAfterReading.push_back(outerScope.GetPath().ToString());
		}));
	}

	const std::vector<std::string> expectedPaths{ "/outer/a", "/outer/" };
	const std::vector<int> expectedValues{ 1, 2 };
	const std::vector<std::string> expectedPathsAfterReading{ "/outer", "/outer" };
	EXPECT_EQ(expectedPaths, actualPaths);
	EXPECT_EQ(expectedValues, actualValues);
	EXPECT_EQ(expectedPathsAfterReading, pathsAfterReading);
	EXPECT_EQ("", rootScope.GetPath().ToString());
}

//-----------------------------------------------------------------------------
// Tests of cleanup when a callback throws
//-----------------------------------------------------------------------------
TEST(JsonReadObjectScope, ShouldCleanUpStateWhenVisitKeysCallbackThrows)
{
	const std::string json = R"({"": 1, "a": 2})";
	const BitSerializer::SerializationOptions options;
	BitSerializer::SerializationContext context(options);
	BitSerializer::Json::JsonArchive::input_archive_type inputArchive(json, context);

	auto objectScope = inputArchive.OpenObjectScope(0);
	ASSERT_TRUE(objectScope.IsOpened());
	EXPECT_THROW(objectScope.VisitKeys([](auto&&)
	{
		throw std::runtime_error("test");
	}), std::runtime_error);
	EXPECT_EQ("/", objectScope.GetPath().ToString());

	std::vector<std::string> actualKeys;
	ASSERT_NO_THROW(objectScope.VisitKeys([&actualKeys](auto&& key)
	{
		actualKeys.emplace_back(key);
	}));
	const std::vector<std::string> expectedKeys{ "", "a" };
	EXPECT_EQ(expectedKeys, actualKeys);
}

//-----------------------------------------------------------------------------
// Tests of archive traits propagation to nested read scopes
//-----------------------------------------------------------------------------
TEST(JsonReadScope, ShouldPropagateArchiveTraitsToNestedScopes)
{
	AssertNestedReadScopesPropagateTraits<BitSerializer::ArchiveType::Json>();
	AssertNestedReadScopesPropagateTraits<BitSerializer::ArchiveType::Jsonc>();
}

TEST(JsonReadScope, ShouldEscapeKeysInPath)
{
	const std::string json = R"({"a/b":{"c~d":1,"":2}})";
	AssertObjectPathEscapesTokens<BitSerializer::ArchiveType::Json>(json);
	std::istringstream stream(json);
	AssertObjectPathEscapesTokens<BitSerializer::ArchiveType::Json>(stream);
	AssertObjectPathEscapesTokens<BitSerializer::ArchiveType::Jsonc>(json);
	std::istringstream jsoncStream(json);
	AssertObjectPathEscapesTokens<BitSerializer::ArchiveType::Jsonc>(jsoncStream);
}
