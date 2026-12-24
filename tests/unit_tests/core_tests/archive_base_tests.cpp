/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include <gtest/gtest.h>
#include "bitserializer/serialization_detail/archive_base.h"

using namespace BitSerializer;

//-----------------------------------------------------------------------------
// Tests for ConvertByPolicy()
//-----------------------------------------------------------------------------
class NonConvertibleFixture { };

enum class UnregisteredEnum
{
	One, Two, Three
};

TEST(ConvertByPolicyTest, ConvertFundamentalTypes)
{
	uint8_t targetUint8 = 0;
	EXPECT_EQ(SerializationResult::Value, Detail::ConvertByPolicy(true, targetUint8, MismatchedTypesPolicy::ThrowError, OverflowNumberPolicy::ThrowError));
	EXPECT_EQ(1, targetUint8);

	uint16_t targetInt16;
	constexpr int16_t sourceNumber = std::numeric_limits<int16_t>::max();
	EXPECT_EQ(SerializationResult::Value, Detail::ConvertByPolicy(sourceNumber, targetInt16, MismatchedTypesPolicy::ThrowError, OverflowNumberPolicy::ThrowError));
	EXPECT_EQ(sourceNumber, targetInt16);

	float targetFloat = 0.f;
	constexpr auto sourceDouble = static_cast<double>(std::numeric_limits<float>::min());
	EXPECT_EQ(SerializationResult::Value, Detail::ConvertByPolicy(sourceDouble, targetFloat, MismatchedTypesPolicy::ThrowError, OverflowNumberPolicy::ThrowError));
	EXPECT_EQ(sourceDouble, targetFloat);
}

TEST(ConvertByPolicyTest, ConvertToString)
{
	std::string targetStr;
	EXPECT_EQ(SerializationResult::Value, Detail::ConvertByPolicy(true, targetStr, MismatchedTypesPolicy::ThrowError, OverflowNumberPolicy::ThrowError));
	EXPECT_EQ("true", targetStr);

	targetStr.clear();
	EXPECT_EQ(SerializationResult::Value, Detail::ConvertByPolicy(10, targetStr, MismatchedTypesPolicy::ThrowError, OverflowNumberPolicy::ThrowError));
	EXPECT_EQ("10", targetStr);
}

TEST(ConvertByPolicyTest, ConvertFromString)
{
	bool targetBool = false;
	EXPECT_EQ(SerializationResult::Value, Detail::ConvertByPolicy("true", targetBool, MismatchedTypesPolicy::ThrowError, OverflowNumberPolicy::ThrowError));
	EXPECT_EQ(true, targetBool);

	uint16_t targetInt16;
	EXPECT_EQ(SerializationResult::Value, Detail::ConvertByPolicy("10925", targetInt16, MismatchedTypesPolicy::ThrowError, OverflowNumberPolicy::ThrowError));
	EXPECT_EQ(10925, targetInt16);
}

TEST(ConvertByPolicyTest, ThrowExceptionWhenOverflowType)
{
	int targetInteger = 0;
	EXPECT_THROW((void)Detail::ConvertByPolicy(std::numeric_limits<int64_t>::max(), targetInteger, MismatchedTypesPolicy::ThrowError, OverflowNumberPolicy::ThrowError), SerializationException);
	EXPECT_EQ(0, targetInteger);

	EXPECT_THROW((void)Detail::ConvertByPolicy(std::numeric_limits<int64_t>::min(), targetInteger, MismatchedTypesPolicy::ThrowError, OverflowNumberPolicy::ThrowError), SerializationException);
	EXPECT_EQ(0, targetInteger);
}

TEST(ConvertByPolicyTest, SkipOverflowValueWhenPolicyIsSkip)
{
	int16_t targetInt16 = 0;
	EXPECT_EQ(SerializationResult::Overflow, Detail::ConvertByPolicy(32768, targetInt16, MismatchedTypesPolicy::ThrowError, OverflowNumberPolicy::Skip));
	EXPECT_EQ(0, targetInt16);

	float targetFloat = 0.f;
	constexpr auto sourceDouble = static_cast<double>(std::numeric_limits<float>::max()) * 1.00001;
	EXPECT_EQ(SerializationResult::Overflow, Detail::ConvertByPolicy(sourceDouble, targetFloat, MismatchedTypesPolicy::ThrowError, OverflowNumberPolicy::Skip));
	EXPECT_EQ(0.f, targetFloat);
}

TEST(ConvertByPolicyTest, ThrowExceptionWhenMismatchedType)
{
	bool targetBoolean = false;
	EXPECT_THROW((void)Detail::ConvertByPolicy(-1, targetBoolean, MismatchedTypesPolicy::ThrowError, OverflowNumberPolicy::ThrowError), SerializationException);
	EXPECT_EQ(false, targetBoolean);

	targetBoolean = false;
	EXPECT_THROW((void)Detail::ConvertByPolicy(2, targetBoolean, MismatchedTypesPolicy::ThrowError, OverflowNumberPolicy::Skip), SerializationException);
	EXPECT_EQ(false, targetBoolean);

	int targetInteger = 0;
	EXPECT_THROW((void)Detail::ConvertByPolicy(NonConvertibleFixture(), targetInteger, MismatchedTypesPolicy::ThrowError, OverflowNumberPolicy::ThrowError), SerializationException);
	EXPECT_EQ(0, targetInteger);

	uint8_t targetUint8 = 0;
	EXPECT_THROW((void)Detail::ConvertByPolicy(-1, targetUint8, MismatchedTypesPolicy::ThrowError, OverflowNumberPolicy::ThrowError), SerializationException);
	EXPECT_EQ(0, targetUint8);

	EXPECT_THROW((void)Detail::ConvertByPolicy("InvalidNumber", targetInteger, MismatchedTypesPolicy::ThrowError, OverflowNumberPolicy::ThrowError), SerializationException);
	EXPECT_EQ(0, targetInteger);
}

TEST(ConvertByPolicyTest, ShouldReportMismatchedTypesForNonConvertibleType)
{
	int targetInteger = 0;
	try
	{
		(void)Detail::ConvertByPolicy(NonConvertibleFixture(), targetInteger, MismatchedTypesPolicy::ThrowError, OverflowNumberPolicy::ThrowError);
		FAIL() << "Expected SerializationException";
	}
	catch (const SerializationException& ex)
	{
		EXPECT_EQ(SerializationErrorCode::MismatchedTypes, ex.GetErrorCode());
	}
	EXPECT_EQ(0, targetInteger);
}

TEST(ConvertByPolicyTest, SkipMismatchedTypeWhenPolicyIsSkip)
{
	bool targetBool = false;
	EXPECT_EQ(SerializationResult::Mismatch, Detail::ConvertByPolicy(-1, targetBool, MismatchedTypesPolicy::Skip, OverflowNumberPolicy::ThrowError));
	EXPECT_EQ(false, targetBool);

	int targetInteger = 0;
	EXPECT_EQ(SerializationResult::Mismatch, Detail::ConvertByPolicy(NonConvertibleFixture(), targetInteger, MismatchedTypesPolicy::Skip, OverflowNumberPolicy::ThrowError));
	EXPECT_EQ(0, targetInteger);

	uint8_t targetUint8 = 0;
	EXPECT_EQ(SerializationResult::Mismatch, Detail::ConvertByPolicy(-1, targetUint8, MismatchedTypesPolicy::Skip, OverflowNumberPolicy::ThrowError));
	EXPECT_EQ(0, targetUint8);

	EXPECT_EQ(SerializationResult::Mismatch, Detail::ConvertByPolicy("InvalidNumber", targetInteger, MismatchedTypesPolicy::Skip, OverflowNumberPolicy::ThrowError));
	EXPECT_EQ(0, targetInteger);
}

TEST(ConvertByPolicyTest, ThrowExceptionWhenUnregisteredEnum)
{
	UnregisteredEnum targetEnum = UnregisteredEnum::One;
	EXPECT_THROW((void)Detail::ConvertByPolicy("Two", targetEnum, MismatchedTypesPolicy::ThrowError, OverflowNumberPolicy::ThrowError), SerializationException);
	EXPECT_EQ(UnregisteredEnum::One, targetEnum);
}

//-----------------------------------------------------------------------------
// Tests for SerializationResult and ScopeUnopened
//-----------------------------------------------------------------------------
namespace
{
	template <SerializeMode TMode>
	class TestArchiveScope : public ArchiveScope<TMode>
	{
	public:
		explicit TestArchiveScope(SerializationContext& serializationContext) noexcept
			: ArchiveScope<TMode>(serializationContext)
		{ }

		template <SerializationResult TResult>
		TestArchiveScope(SerializationContext& serializationContext, ScopeUnopened<TResult> unopened) noexcept
			: ArchiveScope<TMode>(serializationContext, unopened)
		{ }
	};
}

TEST(SerializationResult, IsLoadedOnlyForValue)
{
	EXPECT_TRUE(IsLoaded(SerializationResult::Value));
	EXPECT_FALSE(IsLoaded(SerializationResult::Absent));
	EXPECT_FALSE(IsLoaded(SerializationResult::Null));
	EXPECT_FALSE(IsLoaded(SerializationResult::Mismatch));
	EXPECT_FALSE(IsLoaded(SerializationResult::Overflow));
	static_assert(sizeof(SerializationResult) == 1);
}

TEST(SerializationResult, IsErrorOnlyForMismatchAndOverflow)
{
	EXPECT_FALSE(IsError(SerializationResult::Absent));
	EXPECT_FALSE(IsError(SerializationResult::Null));
	EXPECT_FALSE(IsError(SerializationResult::Value));
	EXPECT_TRUE(IsError(SerializationResult::Mismatch));
	EXPECT_TRUE(IsError(SerializationResult::Overflow));
}

TEST(SerializationResult, ScopeUnopenedCarriesResult)
{
	SerializationOptions options;
	SerializationContext context(options);

	static_assert(ScopeUnopened<>::result == SerializationResult::Absent);
	static_assert(ScopeUnopened<SerializationResult::Absent>::result == SerializationResult::Absent);
	static_assert(ScopeUnopened<SerializationResult::Null>::result == SerializationResult::Null);
	static_assert(ScopeUnopened<SerializationResult::Mismatch>::result == SerializationResult::Mismatch);
	static_assert(ScopeUnopened<SerializationResult::Overflow>::result == SerializationResult::Overflow);

	TestArchiveScope<SerializeMode::Load> opened(context);
	EXPECT_TRUE(opened.IsOpened());
	EXPECT_EQ(SerializationResult::Value, opened.GetResult());

	TestArchiveScope<SerializeMode::Load> absent(context, ScopeUnopened<SerializationResult::Absent>{});
	EXPECT_FALSE(absent.IsOpened());
	EXPECT_EQ(SerializationResult::Absent, absent.GetResult());

	TestArchiveScope<SerializeMode::Load> nullScope(context, ScopeUnopened<SerializationResult::Null>{});
	EXPECT_FALSE(nullScope.IsOpened());
	EXPECT_EQ(SerializationResult::Null, nullScope.GetResult());

	TestArchiveScope<SerializeMode::Load> mismatch(context, ScopeUnopened<SerializationResult::Mismatch>{});
	EXPECT_FALSE(mismatch.IsOpened());
	EXPECT_EQ(SerializationResult::Mismatch, mismatch.GetResult());

	TestArchiveScope<SerializeMode::Load> overflow(context, ScopeUnopened<SerializationResult::Overflow>{});
	EXPECT_FALSE(overflow.IsOpened());
	EXPECT_EQ(SerializationResult::Overflow, overflow.GetResult());
}
