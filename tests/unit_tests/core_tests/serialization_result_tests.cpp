/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include <atomic>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <gtest/gtest.h>
#include "bitserializer/bit_serializer.h"
#include "bitserializer/types/std/atomic.h"
#include "bitserializer/types/std/memory.h"
#include "bitserializer/types/std/optional.h"
#include "bitserializer/types/std/variant.h"
#include "testing_tools/archive_stub.h"

using namespace BitSerializer;
using namespace BitSerializer::Detail;

namespace
{
	using StubConfig = ArchiveStubTextConfig;
	using StubRoot = TestIoDataRoot<StubConfig>;

	template <typename TConfig>
	TestIoDataObjectPtr<TConfig> GetOrCreateObject(TestIoDataRoot<TConfig>& root)
	{
		if (std::holds_alternative<TestIoDataObjectPtr<TConfig>>(*root.data)) {
			return std::get<TestIoDataObjectPtr<TConfig>>(*root.data);
		}
		auto object = std::make_shared<TestIoDataObject<TConfig>>();
		root.data->template emplace<TestIoDataObjectPtr<TConfig>>(object);
		return object;
	}

	template <typename TConfig, typename TValue>
	void AddObjectField(TestIoDataRoot<TConfig>& root, const typename TConfig::key_type& key, TValue&& value)
	{
		const auto object = GetOrCreateObject(root);
		auto field = std::make_shared<TestIoData<TConfig>>();
		field->template emplace<std::decay_t<TValue>>(std::forward<TValue>(value));
		(*object)[key] = std::move(field);
	}

	template <typename TConfig>
	void MakeEmptyObjectRoot(TestIoDataRoot<TConfig>& root)
	{
		root.data->template emplace<TestIoDataObjectPtr<TConfig>>(std::make_shared<TestIoDataObject<TConfig>>());
	}
}

//-----------------------------------------------------------------------------
// Tests of status propagation to nullable wrappers
//-----------------------------------------------------------------------------
TEST(SerializationResult, PropagatesStatusToOptional)
{
	SerializationContext context(DefaultOptions);

	// Null into optional resets the value
	{
		StubRoot root;
		AddObjectField(root, L"field", nullptr);
		const StubRoot& inputRoot = root;
		ArchiveStub::input_archive_type archive(inputRoot, context);
		auto scope = archive.OpenObjectScope(0);

		std::optional<int> value = 42;
		EXPECT_EQ(SerializationResult::Null, Serialize(scope, std::wstring(L"field"), value));
		EXPECT_FALSE(value.has_value());
	}

	// Value into optional loads the value
	{
		StubRoot root;
		AddObjectField(root, L"field", int64_t{42});
		const StubRoot& inputRoot = root;
		ArchiveStub::input_archive_type archive(inputRoot, context);
		auto scope = archive.OpenObjectScope(0);

		std::optional<int> value;
		EXPECT_EQ(SerializationResult::Value, Serialize(scope, std::wstring(L"field"), value));
		ASSERT_TRUE(value.has_value());
		EXPECT_EQ(42, *value); // NOLINT(bugprone-unchecked-optional-access) - The test checks has_value() above.
	}

	// Missing key into optional
	{
		StubRoot root;
		MakeEmptyObjectRoot(root);
		const StubRoot& inputRoot = root;
		ArchiveStub::input_archive_type archive(inputRoot, context);
		auto scope = archive.OpenObjectScope(0);

		std::optional<int> value = 42;
		EXPECT_EQ(SerializationResult::Absent, Serialize(scope, std::wstring(L"field"), value));
		EXPECT_FALSE(value.has_value());
	}

	// Mismatched value into optional
	{
		SerializationOptions skipOptions;
		skipOptions.mismatchedTypesPolicy = MismatchedTypesPolicy::Skip;
		SerializationContext skipContext(skipOptions);
		StubRoot root;
		AddObjectField(root, L"field", std::wstring(L"text"));
		const StubRoot& inputRoot = root;
		ArchiveStub::input_archive_type archive(inputRoot, skipContext);
		auto scope = archive.OpenObjectScope(0);

		std::optional<int> value = 42;
		EXPECT_EQ(SerializationResult::Mismatch, Serialize(scope, std::wstring(L"field"), value));
		EXPECT_FALSE(value.has_value());
	}
}

TEST(SerializationResult, PropagatesStatusToSmartPointersAndMonostate)
{
	SerializationContext context(DefaultOptions);

	// Null into unique_ptr/shared_ptr resets them
	{
		StubRoot root;
		AddObjectField(root, L"nullField", nullptr);
		AddObjectField(root, L"valueField", int64_t{42});
		const StubRoot& inputRoot = root;
		ArchiveStub::input_archive_type archive(inputRoot, context);
		auto scope = archive.OpenObjectScope(0);

		auto uniqueValue = std::make_unique<int>(1);
		EXPECT_EQ(SerializationResult::Null, Serialize(scope, std::wstring(L"nullField"), uniqueValue));
		EXPECT_FALSE(uniqueValue);
		EXPECT_EQ(SerializationResult::Value, Serialize(scope, std::wstring(L"valueField"), uniqueValue));
		ASSERT_TRUE(uniqueValue);
		EXPECT_EQ(42, *uniqueValue);

		auto sharedValue = std::make_shared<int>(1);
		EXPECT_EQ(SerializationResult::Null, Serialize(scope, std::wstring(L"nullField"), sharedValue));
		EXPECT_FALSE(sharedValue);
		EXPECT_EQ(SerializationResult::Value, Serialize(scope, std::wstring(L"valueField"), sharedValue));
		ASSERT_TRUE(sharedValue);
		EXPECT_EQ(42, *sharedValue);

		EXPECT_EQ(SerializationResult::Absent, Serialize(scope, std::wstring(L"missing"), uniqueValue));
		EXPECT_FALSE(uniqueValue);
		EXPECT_EQ(SerializationResult::Absent, Serialize(scope, std::wstring(L"missing"), sharedValue));
		EXPECT_FALSE(sharedValue);
	}

	// Mismatched value into unique_ptr/shared_ptr resets them
	{
		SerializationOptions skipOptions;
		skipOptions.mismatchedTypesPolicy = MismatchedTypesPolicy::Skip;
		SerializationContext skipContext(skipOptions);
		StubRoot root;
		AddObjectField(root, L"field", std::wstring(L"text"));
		const StubRoot& inputRoot = root;
		ArchiveStub::input_archive_type archive(inputRoot, skipContext);
		auto scope = archive.OpenObjectScope(0);

		auto uniqueValue = std::make_unique<int>(1);
		EXPECT_EQ(SerializationResult::Mismatch, Serialize(scope, std::wstring(L"field"), uniqueValue));
		EXPECT_FALSE(uniqueValue);
		auto sharedValue = std::make_shared<int>(1);
		EXPECT_EQ(SerializationResult::Mismatch, Serialize(scope, std::wstring(L"field"), sharedValue));
		EXPECT_FALSE(sharedValue);
	}

	// Monostate delegates to nullptr_t
	{
		StubRoot root;
		AddObjectField(root, L"nullField", nullptr);
		const StubRoot& inputRoot = root;
		ArchiveStub::input_archive_type archive(inputRoot, context);
		auto scope = archive.OpenObjectScope(0);

		std::monostate value;
		EXPECT_EQ(SerializationResult::Value, Serialize(scope, std::wstring(L"nullField"), value));
		EXPECT_EQ(SerializationResult::Absent, Serialize(scope, std::wstring(L"missing"), value));
	}
}

//-----------------------------------------------------------------------------
// Tests of status propagation to standard types
//-----------------------------------------------------------------------------
TEST(SerializationResult, AtomicKeepsValueUnlessLoaded)
{
	SerializationContext context(DefaultOptions);

	// Missing key
	{
		StubRoot root;
		MakeEmptyObjectRoot(root);
		const StubRoot& inputRoot = root;
		ArchiveStub::input_archive_type archive(inputRoot, context);
		auto scope = archive.OpenObjectScope(0);
		std::atomic<int> value{ 42 };
		EXPECT_EQ(SerializationResult::Absent, Serialize(scope, std::wstring(L"field"), value));
		EXPECT_EQ(42, value.load());
	}

	// Null value
	{
		StubRoot root;
		AddObjectField(root, L"field", nullptr);
		const StubRoot& inputRoot = root;
		ArchiveStub::input_archive_type archive(inputRoot, context);
		auto scope = archive.OpenObjectScope(0);
		std::atomic<int> value{ 42 };
		EXPECT_EQ(SerializationResult::Null, Serialize(scope, std::wstring(L"field"), value));
		EXPECT_EQ(42, value.load());
	}

	// Value
	{
		StubRoot root;
		AddObjectField(root, L"field", int64_t{7});
		const StubRoot& inputRoot = root;
		ArchiveStub::input_archive_type archive(inputRoot, context);
		auto scope = archive.OpenObjectScope(0);
		std::atomic<int> value{ 42 };
		EXPECT_EQ(SerializationResult::Value, Serialize(scope, std::wstring(L"field"), value));
		EXPECT_EQ(7, value.load());
	}

	// Mismatched value
	{
		SerializationOptions skipOptions;
		skipOptions.mismatchedTypesPolicy = MismatchedTypesPolicy::Skip;
		SerializationContext skipContext(skipOptions);
		StubRoot root;
		AddObjectField(root, L"field", std::wstring(L"text"));
		const StubRoot& inputRoot = root;
		ArchiveStub::input_archive_type archive(inputRoot, skipContext);
		auto scope = archive.OpenObjectScope(0);
		std::atomic<int> value{ 42 };
		EXPECT_EQ(SerializationResult::Mismatch, Serialize(scope, std::wstring(L"field"), value));
		EXPECT_EQ(42, value.load());
	}
}

TEST(SerializationResult, PropagatesStatusToVariant)
{
	SerializationContext context(DefaultOptions);

	// Variant value loads through its nested object
	{
		StubRoot root;
		const auto rootObject = GetOrCreateObject(root);
		auto variantField = std::make_shared<TestIoData<StubConfig>>();
		auto variantObject = std::make_shared<TestIoDataObject<StubConfig>>();
		auto indexField = std::make_shared<TestIoData<StubConfig>>();
		indexField->emplace<int64_t>(0);
		(*variantObject)[L"index"] = indexField;
		auto valueField = std::make_shared<TestIoData<StubConfig>>();
		valueField->emplace<int64_t>(42);
		(*variantObject)[L"value"] = valueField;
		variantField->emplace<TestIoDataObjectPtr<StubConfig>>(variantObject);
		(*rootObject)[L"variant"] = variantField;

		const StubRoot& inputRoot = root;
		ArchiveStub::input_archive_type archive(inputRoot, context);
		auto scope = archive.OpenObjectScope(0);

		std::variant<int, std::string> value = std::string("old");
		EXPECT_EQ(SerializationResult::Value, Serialize(scope, std::wstring(L"variant"), value));
		ASSERT_TRUE(std::holds_alternative<int>(value));
		EXPECT_EQ(42, std::get<int>(value));
	}

	// Missing/null/mismatched variant keeps its value and returns the scope status
	{
		StubRoot root;
		MakeEmptyObjectRoot(root);
		const StubRoot& inputRoot = root;
		ArchiveStub::input_archive_type archive(inputRoot, context);
		auto scope = archive.OpenObjectScope(0);

		std::variant<int, std::string> value = std::string("old");
		EXPECT_EQ(SerializationResult::Absent, Serialize(scope, std::wstring(L"missing"), value));
		ASSERT_TRUE(std::holds_alternative<std::string>(value));
		EXPECT_EQ("old", std::get<std::string>(value));
	}
	{
		StubRoot root;
		AddObjectField(root, L"nullField", nullptr);
		const StubRoot& inputRoot = root;
		ArchiveStub::input_archive_type archive(inputRoot, context);
		auto scope = archive.OpenObjectScope(0);

		std::variant<int, std::string> value = 7;
		EXPECT_EQ(SerializationResult::Null, Serialize(scope, std::wstring(L"nullField"), value));
		ASSERT_TRUE(std::holds_alternative<int>(value));
		EXPECT_EQ(7, std::get<int>(value));
	}
	{
		SerializationOptions skipOptions;
		skipOptions.mismatchedTypesPolicy = MismatchedTypesPolicy::Skip;
		SerializationContext skipContext(skipOptions);
		StubRoot root;
		AddObjectField(root, L"field", std::wstring(L"text"));
		const StubRoot& inputRoot = root;
		ArchiveStub::input_archive_type archive(inputRoot, skipContext);
		auto scope = archive.OpenObjectScope(0);

		std::variant<int, std::string> value = 7;
		EXPECT_EQ(SerializationResult::Mismatch, Serialize(scope, std::wstring(L"field"), value));
		ASSERT_TRUE(std::holds_alternative<int>(value));
		EXPECT_EQ(7, std::get<int>(value));
	}

	// Saving a variant returns the status of its object scope
	{
		StubRoot outputRoot;
		ArchiveStub::output_archive_type archive(outputRoot, context);
		auto scope = archive.OpenObjectScope(0);
		std::variant<int, std::string> value = 7;
		EXPECT_EQ(SerializationResult::Value, Serialize(scope, std::wstring(L"variant"), value));
		EXPECT_EQ(1U, GetOrCreateObject(outputRoot)->count(L"variant"));
	}
}

//-----------------------------------------------------------------------------
// Tests of OmitIfNull save and load statuses
//-----------------------------------------------------------------------------
TEST(SerializationResult, OmitIfNullAndNullableSaveStatuses)
{
	SerializationContext context(DefaultOptions);

	// Saving: empty nullable values are written as null (Value), OmitIfNull omits them (Absent)
	{
		StubRoot outputRoot;
		ArchiveStub::output_archive_type archive(outputRoot, context);
		auto scope = archive.OpenObjectScope(0);
		ASSERT_EQ(SerializationResult::Value, scope.GetResult());

		std::optional<int> emptyOptional;
		EXPECT_EQ(SerializationResult::Value, Serialize(scope, std::wstring(L"optional"), emptyOptional));
		EXPECT_EQ(SerializationResult::Absent, Serialize(scope, std::wstring(L"omitOptional"), OmitIfNull(emptyOptional)));

		std::unique_ptr<int> emptyUnique;
		EXPECT_EQ(SerializationResult::Value, Serialize(scope, std::wstring(L"unique"), emptyUnique));
		EXPECT_EQ(SerializationResult::Absent, Serialize(scope, std::wstring(L"omitUnique"), OmitIfNull(emptyUnique)));

		std::shared_ptr<int> emptyShared;
		EXPECT_EQ(SerializationResult::Value, Serialize(scope, std::wstring(L"shared"), emptyShared));
		EXPECT_EQ(SerializationResult::Absent, Serialize(scope, std::wstring(L"omitShared"), OmitIfNull(emptyShared)));

		const auto object = GetOrCreateObject(outputRoot);
		EXPECT_EQ(1U, object->count(L"optional"));
		EXPECT_EQ(0U, object->count(L"omitOptional"));
		EXPECT_EQ(1U, object->count(L"unique"));
		EXPECT_EQ(0U, object->count(L"omitUnique"));
		EXPECT_EQ(1U, object->count(L"shared"));
		EXPECT_EQ(0U, object->count(L"omitShared"));
		EXPECT_TRUE(std::holds_alternative<std::nullptr_t>(*object->at(L"optional")));
		EXPECT_TRUE(std::holds_alternative<std::nullptr_t>(*object->at(L"unique")));
		EXPECT_TRUE(std::holds_alternative<std::nullptr_t>(*object->at(L"shared")));
	}

	// Loading: OmitIfNull forwards Absent/Null and leaves the nullable empty
	{
		StubRoot root;
		MakeEmptyObjectRoot(root);
		const StubRoot& inputRoot = root;
		ArchiveStub::input_archive_type archive(inputRoot, context);
		auto scope = archive.OpenObjectScope(0);

		std::optional<int> value = 42;
		EXPECT_EQ(SerializationResult::Absent, Serialize(scope, std::wstring(L"missing"), OmitIfNull(value)));
		EXPECT_FALSE(value.has_value());
	}
	{
		StubRoot root;
		AddObjectField(root, L"field", nullptr);
		const StubRoot& inputRoot = root;
		ArchiveStub::input_archive_type archive(inputRoot, context);
		auto scope = archive.OpenObjectScope(0);

		std::optional<int> value = 42;
		EXPECT_EQ(SerializationResult::Null, Serialize(scope, std::wstring(L"field"), OmitIfNull(value)));
		EXPECT_FALSE(value.has_value());
	}
}

