/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include <gtest/gtest.h>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include "bitserializer/bit_serializer.h"
#include "bitserializer/nullable.h"
#include "bitserializer/serialization_detail/nullable_traits.h"
#include "testing_tools/archive_stub.h"
#include "testing_tools/auto_fixture.h"
#include "testing_tools/gtest_asserts.h"

using namespace BitSerializer;

// The tests check nullable values explicitly before accessing them.
// NOLINTBEGIN(bugprone-unchecked-optional-access)

//-----------------------------------------------------------------------------
// Custom optional-like types for testing the generic nullable protocol
//-----------------------------------------------------------------------------
struct TestNullableLike
{
	int value = 0;

	explicit operator bool() const noexcept { return true; }
	int& operator*() noexcept { return value; }
	const int& operator*() const noexcept { return value; }
};

struct TestWithBoolConversionOnly
{
	explicit operator bool() const noexcept { return true; }
};

struct TestWithDereferenceOnly
{
	int value = 0;

	int& operator*() noexcept { return value; }
};

struct TestWithNonNullDereference
{
	int value = 0;

	explicit operator bool() const noexcept { return true; }
	int& operator*() noexcept { return value; }
};

struct TestWithThrowingDereference
{
	int value = 0;

	explicit operator bool() const noexcept { return true; }
	int& operator*() { throw std::runtime_error("dereference"); }
	const int& operator*() const { throw std::runtime_error("dereference"); }
};

struct TestWithByValueDereference
{
	explicit operator bool() const noexcept { return true; }
	int operator*() { return 0; }
	int operator*() const { return 0; }
};

struct TestWithThrowingBoolConversion
{
	int value = 0;

	explicit operator bool() const { throw std::runtime_error("bool conversion"); }
	int& operator*() { return value; }
	const int& operator*() const { return value; }
};

namespace NullableTestTypes
{
	// A custom nullable type with an ADL `Serialize()` overload.
	struct TestOptionalLike
	{
		std::optional<std::string> value;

		explicit operator bool() const noexcept { return value.has_value(); }
		std::string& operator*() noexcept { return *value; }
		const std::string& operator*() const noexcept { return *value; }
	};

	template <class TArchive, class TKey>
	static SerializationResult Serialize(TArchive& archive, TKey&& key, TestOptionalLike& value)
	{
		if constexpr (TArchive::IsLoading())
		{
			std::string temp;
			const auto result = BitSerializer::Serialize(archive, std::forward<TKey>(key), temp);
			if (result == SerializationResult::Value) {
				value.value = std::move(temp);
				return result;
			}
			value.value.reset();
			return result;
		}
		else
		{
			return BitSerializer::Serialize(archive, std::forward<TKey>(key), value.value.value());
		}
	}

	class TestClassWithCustomNullable
	{
	public:
		template <class TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("value", BitSerializer::OmitIfNull(value));
		}

		TestOptionalLike value;
	};

	class TestClassWithCustomValidatedNullable
	{
	public:
		template <class TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("value", BitSerializer::OmitIfNull(value),
				BitSerializer::Validate::MinSize(2));
		}

		TestOptionalLike value;
	};

	// A custom nullable type which is serialized through a `NullableSerializer` specialization.
	struct TestSpecializedNullable
	{
		std::optional<int> value;

		explicit operator bool() const noexcept { return value.has_value(); }
		int& operator*() noexcept { return *value; }
		const int& operator*() const noexcept { return *value; }
	};

	class TestClassWithSpecializedNullable
	{
	public:
		template <class TArchive>
		void Serialize(TArchive& archive)
		{
			archive << BitSerializer::KeyValue("value", BitSerializer::OmitIfNull(value));
		}

		TestSpecializedNullable value;
	};
}

namespace BitSerializer::Detail
{
	template <>
	struct NullableSerializer<NullableTestTypes::TestSpecializedNullable>
	{
		template <class TArchive, class TKey>
		static SerializationResult Serialize(TArchive& archive, TKey&& key, NullableTestTypes::TestSpecializedNullable& value)
		{
			if constexpr (TArchive::IsLoading())
			{
				int temp = 0;
				const auto result = BitSerializer::Serialize(archive, std::forward<TKey>(key), temp);
				if (result == SerializationResult::Value) {
					value.value = temp;
					return result;
				}
				value.value.reset();
				return result;
			}
			else
			{
				return BitSerializer::Serialize(archive, std::forward<TKey>(key), value.value.value());
			}
		}
	};
}

using NullableTestTypes::TestClassWithCustomNullable;
using NullableTestTypes::TestClassWithCustomValidatedNullable;
using NullableTestTypes::TestClassWithSpecializedNullable;
using NullableTestTypes::TestOptionalLike;

//-----------------------------------------------------------------------------
// Tests for nullable traits
//-----------------------------------------------------------------------------
TEST(NullableTraits, ShouldDetectNullableTypes)
{
	EXPECT_TRUE(Detail::is_nullable_v<std::optional<int>>);
	EXPECT_TRUE(Detail::is_nullable_v<std::unique_ptr<int>>);
	EXPECT_TRUE(Detail::is_nullable_v<std::shared_ptr<int>>);
	EXPECT_TRUE(Detail::is_nullable_v<TestNullableLike>);

	EXPECT_FALSE(Detail::is_nullable_v<int>);
	EXPECT_FALSE(Detail::is_nullable_v<int*>);
	EXPECT_FALSE(Detail::is_nullable_v<std::weak_ptr<int>>);
	EXPECT_FALSE(Detail::is_nullable_v<TestWithBoolConversionOnly>);
	EXPECT_FALSE(Detail::is_nullable_v<TestWithDereferenceOnly>);
	EXPECT_FALSE(Detail::is_nullable_v<TestWithNonNullDereference>);
	EXPECT_TRUE(Detail::is_nullable_v<TestWithThrowingDereference>);
	EXPECT_FALSE(Detail::is_nullable_v<TestWithByValueDereference>);
	EXPECT_TRUE(Detail::is_nullable_v<TestWithThrowingBoolConversion>);
}

TEST(NullableTraits, ShouldPropagateExceptionsFromNullableOperators)
{
	// Arrange
	TestWithThrowingDereference throwingDereference;
	TestWithThrowingBoolConversion throwingBoolConversion;

	// Act / Assert
	EXPECT_THROW(Detail::UnwrapNullable(throwingDereference), std::runtime_error);
	EXPECT_THROW(static_cast<void>(OmitIfNull(throwingBoolConversion).IsEmpty()), std::runtime_error);
}

TEST(NullableTraits, ShouldResolveNullableValueType)
{
	static_assert(std::is_same_v<Detail::nullable_value_t<std::optional<int>>, int>);
	static_assert(std::is_same_v<Detail::nullable_value_t<const std::optional<int>&>, int>);
	static_assert(std::is_same_v<Detail::nullable_value_t<std::unique_ptr<int>>, int>);
	static_assert(std::is_same_v<Detail::nullable_value_t<std::shared_ptr<int>>, int>);
	static_assert(std::is_same_v<Detail::nullable_value_t<TestNullableLike>, int>);
	static_assert(std::is_same_v<Detail::nullable_value_t<TestOptionalLike>, std::string>);
	static_assert(std::is_same_v<Detail::nullable_value_t<std::string>, std::string>);
}

TEST(NullableTraits, ShouldUnwrapNullableValue)
{
	// Arrange
	std::optional<int> optionalValue = 5;
	const std::optional<int> constOptionalValue = 6;
	auto sharedValue = std::make_shared<int>(7);
	auto uniqueValue = std::make_unique<int>(8);
	TestNullableLike customValue;
	customValue.value = 9;

	// Act / Assert
	EXPECT_EQ(5, Detail::UnwrapNullable(optionalValue));
	EXPECT_EQ(6, Detail::UnwrapNullable(constOptionalValue));
	EXPECT_EQ(7, Detail::UnwrapNullable(sharedValue));
	EXPECT_EQ(8, Detail::UnwrapNullable(uniqueValue));
	EXPECT_EQ(9, Detail::UnwrapNullable(customValue));

	static_assert(std::is_same_v<decltype(Detail::UnwrapNullable(optionalValue)), int&>);
	static_assert(std::is_same_v<decltype(Detail::UnwrapNullable(constOptionalValue)), const int&>);
	static_assert(std::is_same_v<decltype(Detail::UnwrapNullable(customValue)), int&>);
}

//-----------------------------------------------------------------------------
// Tests for `OmitIfNull` wrapper
//-----------------------------------------------------------------------------
TEST(OmitIfNull, ShouldDetectEmptyValue)
{
	// Arrange
	std::optional<int> optionalValue;
	auto sharedValue = std::make_shared<int>(5);
	auto wrapper = OmitIfNull(optionalValue);
	auto sharedWrapper = OmitIfNull(sharedValue);

	// Act / Assert
	EXPECT_TRUE(wrapper.IsEmpty());
	EXPECT_FALSE(sharedWrapper.IsEmpty());

	optionalValue = 5;
	EXPECT_FALSE(wrapper.IsEmpty());
}

TEST(OmitIfNull, ShouldExposeWrappedValueForValidation)
{
	// Arrange
	std::optional<int> optionalValue = 5;
	auto wrapper = OmitIfNull(optionalValue);

	// Act / Assert
	EXPECT_EQ(&optionalValue, &wrapper.GetValidationTarget());
	EXPECT_EQ(5, wrapper.GetValidationTarget().value());
}

TEST(OmitIfNull, ShouldBeDetectedByTrait)
{
	EXPECT_TRUE(Detail::is_omit_if_null_v<OmitIfNull<std::optional<int>>>);
	EXPECT_TRUE(Detail::is_omit_if_null_v<OmitIfNull<std::shared_ptr<int>>>);
	EXPECT_FALSE(Detail::is_omit_if_null_v<std::optional<int>>);
	EXPECT_FALSE(Detail::is_omit_if_null_v<int>);
}

TEST(OmitIfNull, ShouldSupportCustomNullableTypes)
{
	// Empty value is omitted and stays empty after loading
	{
		TestClassWithCustomNullable source[1];
		BitSerializer::ArchiveStub::preferred_output_type outputArchive{};
		BitSerializer::SaveObject<BitSerializer::ArchiveStub>(source, outputArchive);

		TestClassWithCustomNullable target[1];
		target[0].value.value = "filled";
		BitSerializer::LoadObject<BitSerializer::ArchiveStub>(target, outputArchive);
		EXPECT_FALSE(target[0].value.value.has_value());
	}

	// Non-empty value is saved and loaded
	{
		TestClassWithCustomNullable source[1];
		source[0].value.value = "text";
		BitSerializer::ArchiveStub::preferred_output_type outputArchive{};
		BitSerializer::SaveObject<BitSerializer::ArchiveStub>(source, outputArchive);

		TestClassWithCustomNullable target[1];
		BitSerializer::LoadObject<BitSerializer::ArchiveStub>(target, outputArchive);
		ASSERT_TRUE(target[0].value.value.has_value());
		EXPECT_EQ("text", target[0].value.value.value());
	}
}

TEST(OmitIfNull, ShouldValidateCustomNullableTypes)
{
	// An empty value is not validated
	{
		TestClassWithCustomValidatedNullable source[1];
		BitSerializer::ArchiveStub::preferred_output_type outputArchive{};
		BitSerializer::SaveObject<BitSerializer::ArchiveStub>(source, outputArchive);

		TestClassWithCustomValidatedNullable target[1];
		EXPECT_NO_THROW(BitSerializer::LoadObject<BitSerializer::ArchiveStub>(target, outputArchive));
		EXPECT_FALSE(target[0].value.value.has_value());
	}

	// A value shorter than the limit produces a validation error
	{
		TestClassWithCustomValidatedNullable source[1];
		source[0].value.value = "x";
		BitSerializer::ArchiveStub::preferred_output_type outputArchive{};
		BitSerializer::SaveObject<BitSerializer::ArchiveStub>(source, outputArchive);

		TestClassWithCustomValidatedNullable target[1];
		const auto ex = GTestExpectException<BitSerializer::ValidationException>([&] {
			BitSerializer::LoadObject<BitSerializer::ArchiveStub>(target, outputArchive);
		});
		EXPECT_EQ(BitSerializer::SerializationErrorCode::FailedValidation, ex.GetErrorCode());
		EXPECT_EQ(1U, ex.GetValidationErrors().size());
	}

	// A valid value passes validation and is loaded
	{
		TestClassWithCustomValidatedNullable source[1];
		source[0].value.value = "xy";
		BitSerializer::ArchiveStub::preferred_output_type outputArchive{};
		BitSerializer::SaveObject<BitSerializer::ArchiveStub>(source, outputArchive);

		TestClassWithCustomValidatedNullable target[1];
		EXPECT_NO_THROW(BitSerializer::LoadObject<BitSerializer::ArchiveStub>(target, outputArchive));
		ASSERT_TRUE(target[0].value.value.has_value());
		EXPECT_EQ("xy", target[0].value.value.value());
	}
}

TEST(OmitIfNull, ShouldSupportNullableSerializerSpecialization)
{
	// Empty value is omitted and stays empty after loading
	{
		TestClassWithSpecializedNullable source[1];
		BitSerializer::ArchiveStub::preferred_output_type outputArchive{};
		BitSerializer::SaveObject<BitSerializer::ArchiveStub>(source, outputArchive);

		TestClassWithSpecializedNullable target[1];
		target[0].value.value = 5;
		BitSerializer::LoadObject<BitSerializer::ArchiveStub>(target, outputArchive);
		EXPECT_FALSE(target[0].value.value.has_value());
	}

	// Non-empty value is saved and loaded
	{
		TestClassWithSpecializedNullable source[1];
		source[0].value.value = 42;
		BitSerializer::ArchiveStub::preferred_output_type outputArchive{};
		BitSerializer::SaveObject<BitSerializer::ArchiveStub>(source, outputArchive);

		TestClassWithSpecializedNullable target[1];
		BitSerializer::LoadObject<BitSerializer::ArchiveStub>(target, outputArchive);
		ASSERT_TRUE(target[0].value.value.has_value());
		EXPECT_EQ(42, target[0].value.value.value());
	}
}

// NOLINTEND(bugprone-unchecked-optional-access)
