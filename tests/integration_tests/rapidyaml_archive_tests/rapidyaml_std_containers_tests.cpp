/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include "testing_tools/common_test_methods.h"
#include "bitserializer/rapidyaml_archive.h"

// STD containers
#include "bitserializer/types/std/array.h"
#include "bitserializer/types/std/vector.h"
#include "bitserializer/types/std/deque.h"
#include "bitserializer/types/std/bitset.h"
#include "bitserializer/types/std/list.h"
#include "bitserializer/types/std/forward_list.h"
#include "bitserializer/types/std/queue.h"
#include "bitserializer/types/std/stack.h"
#include "bitserializer/types/std/set.h"
#include "bitserializer/types/std/unordered_set.h"
#include "bitserializer/types/std/map.h"
#include "bitserializer/types/std/unordered_map.h"
#include "bitserializer/types/std/valarray.h"

// STD containers (test fixtures)
#include "testing_tools/auto_fixture/std/all.h"

using BitSerializer::Yaml::RapidYaml::YamlArchive;

//-----------------------------------------------------------------------------
// Smoke tests of STD container serialization (more detailed tests in "unit_tests/std_types_tests")
//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, SerializeStdContainers)
{
	TestSerializeType<YamlArchive, std::array<int, 7>>();
	TestSerializeType<YamlArchive, std::vector<int>>();
	TestSerializeType<YamlArchive, std::deque<int>>();
	TestSerializeType<YamlArchive, std::bitset<10>>();
	TestSerializeType<YamlArchive, std::forward_list<int>>();
	TestSerializeType<YamlArchive, std::queue<float>>();
	TestSerializeType<YamlArchive, std::priority_queue<float>>();
	TestSerializeType<YamlArchive, std::stack<float>>();
	TestSerializeType<YamlArchive, std::set<std::string>>();
	TestSerializeType<YamlArchive, std::unordered_set<std::string>>();
	TestSerializeType<YamlArchive, std::unordered_multiset<std::string>>();
	TestSerializeType<YamlArchive, std::multiset<std::string>>();
	TestSerializeType<YamlArchive, std::map<int, int>>();
	TestSerializeType<YamlArchive, std::multimap<long, long>>();
	TestSerializeType<YamlArchive, std::unordered_map<int, int>>();
	TestSerializeType<YamlArchive, std::unordered_multimap<size_t, size_t>>();
	TestSerializeType<YamlArchive, std::valarray<int>>();
}

TEST(RapidYamlArchive, ShouldSerializeMapWithEmptyKey)
{
	TestSerializeMapWithEmptyKey<YamlArchive>();
}

//-----------------------------------------------------------------------------
// Tests of serialization for std::map as a YAML dictionary (MapAsDictionary)
//-----------------------------------------------------------------------------
TEST(RapidYamlArchive, SerializeMapAsDictionary)
{
	const std::map<std::string, int> srcMap{ {"a", 1}, {"b", 2}, {"c", 3} };
	const auto outputArchive = BitSerializer::SaveObject<YamlArchive>(BitSerializer::MapAsDictionary(srcMap));

	// A dictionary is emitted as a sequence of single-key objects
	EXPECT_NE(std::string::npos, outputArchive.find("- a: 1"));
	EXPECT_NE(std::string::npos, outputArchive.find("- b: 2"));

	std::map<std::string, int> actualMap;
	BitSerializer::LoadObject<YamlArchive>(BitSerializer::MapAsDictionary(actualMap), outputArchive);
	EXPECT_EQ(srcMap, actualMap);
}

TEST(RapidYamlArchive, SerializeMultimapAsDictionaryKeepsDuplicateKeys)
{
	const std::multimap<std::string, int> srcMap{ {"a", 1}, {"a", 2}, {"b", 3} };
	const auto outputArchive = BitSerializer::SaveObject<YamlArchive>(BitSerializer::MapAsDictionary(srcMap));
	std::multimap<std::string, int> actualMap;
	BitSerializer::LoadObject<YamlArchive>(BitSerializer::MapAsDictionary(actualMap), outputArchive);
	EXPECT_EQ(srcMap, actualMap);
}

TEST(RapidYamlArchive, SerializeMultimapAsDictionaryByDefault)
{
	const std::multimap<std::string, int> srcMap{ {"a", 1}, {"a", 2}, {"b", 3} };
	// The default multimap representation is a dictionary (a sequence of single-key objects)
	const auto outputArchive = BitSerializer::SaveObject<YamlArchive>(srcMap);
	EXPECT_NE(std::string::npos, outputArchive.find("- a: 1"));
	EXPECT_NE(std::string::npos, outputArchive.find("- a: 2"));

	std::multimap<std::string, int> actualMap;
	BitSerializer::LoadObject<YamlArchive>(actualMap, outputArchive);
	EXPECT_EQ(srcMap, actualMap);
}

TEST(RapidYamlArchive, SerializeMultimapAsPairs)
{
	const std::multimap<std::string, int> srcMap{ {"a", 1}, {"b", 2} };
	const auto outputArchive = BitSerializer::SaveObject<YamlArchive>(BitSerializer::MapAsPairs(srcMap));
	EXPECT_NE(std::string::npos, outputArchive.find("- key: a"));
	EXPECT_NE(std::string::npos, outputArchive.find("value: 1"));

	std::multimap<std::string, int> actualMap;
	BitSerializer::LoadObject<YamlArchive>(BitSerializer::MapAsPairs(actualMap), outputArchive);
	EXPECT_EQ(srcMap, actualMap);
}
