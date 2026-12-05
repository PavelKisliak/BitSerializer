/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <charconv>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>
#include <gtest/gtest.h>
#include "auto_fixture.h"
#include "gtest_asserts.h"
#include "bitserializer/bit_serializer.h"
#include "bitserializer/serialization_detail/type_registry.h"

//-----------------------------------------------------------------------------
enum class TestEnum {
	One = 1,
	Two = 2,
	Three = 3,
	Four = 4,
	Five = 5
};

BITSERIALIZER_REGISTER_ENUM(TestEnum, {
	{ TestEnum::One,	"One" },
	{ TestEnum::Two,	"Two" },
	{ TestEnum::Three,	"Three" },
	{ TestEnum::Four,	"Four" },
	{ TestEnum::Five,	"Five" }
})
BITSERIALIZER_DECLARE_ENUM_STREAM_OPS(TestEnum)


//-----------------------------------------------------------------------------
union TestUnion
{
	static void BuildFixture(TestUnion& fixture) {
		::BuildFixture(fixture.mIntValue);
	}

	void Assert(const TestUnion& rhs) const
	{
		EXPECT_EQ(mIntValue, rhs.mIntValue);
	}

	TestUnion() = default;

	TestUnion(int x) noexcept
		: mIntValue(x)
	{ }

	bool operator==(const TestUnion& rhs) const noexcept { return mIntValue == rhs.mIntValue; }

	[[nodiscard]] std::string ToString() const { return std::to_string(mIntValue); }

	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		archive << BitSerializer::KeyValue("value", mIntValue);
	}

	int mIntValue;
	float mFloatValue;
};

//-----------------------------------------------------------------------------
class TestPointClass
{
public:
	static void BuildFixture(TestPointClass& fixture) {
		::BuildFixture(fixture.x);
		::BuildFixture(fixture.y);
	}

	void Assert(const TestPointClass& rhs) const
	{
		EXPECT_EQ(x, rhs.x);
		EXPECT_EQ(y, rhs.y);
	}

	TestPointClass() = default;

	TestPointClass(int x, int y) noexcept
		: x(x), y(y)
	{ }

	bool operator==(const TestPointClass& rhs) const noexcept {
		return x == rhs.x && y == rhs.y;
	}

	bool operator<(const TestPointClass& rhs) const noexcept {
		return x < rhs.x || (!(rhs.x < x) && y < rhs.y);
	}

	[[nodiscard]] std::string ToString() const {
		return std::to_string(x) + ' ' + std::to_string(y);
	}

	void FromString(std::string_view str)
	{
		const auto next = str.find_first_of(' ');
		if (next != std::string_view::npos)
		{
			std::from_chars(str.data(), str.data() + str.size(), x);
			std::from_chars(str.data() + next + 1, str.data() + str.size(), y);
		}
	}

	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		archive << BitSerializer::KeyValue("x", x);
		archive << BitSerializer::KeyValue("y", y);
	}

	int x = 0;
	int y = 0;
};

namespace std
{
	template<>
	struct hash<TestPointClass>
	{
		using argument_type = TestPointClass;
		using result_type = size_t;

		result_type operator()(const argument_type& c) const noexcept
		{
			return static_cast<result_type>(c.x) + static_cast<result_type>(c.y);
		}
	};
}

// Register `TestPointClass` for name-based serialization (VariantAsNamed) in this header,
// to verify that registration works across translation units.
BITSERIALIZER_REGISTER_TYPE(TestPointClass, "TestPointClass")

/**
 * @brief A test class that wraps a single value under the key "TestValue" and serializes it as a named field.
 *
 * Use it instead of hand-writing a one-field test class. Because the value is exposed as a named field,
 * it works in archives whose root scope cannot hold a bare value (e.g. objects in `ArchiveStub`).
 *
 * The default constructor fills `mTestValue` via `BuildFixture`; the `explicit` constructor accepts an
 * initial value and optional `KeyValue` modifiers (e.g. `Required()`, validators, refiners).
 *
 * @tparam T The wrapped value type.
 * @tparam TKeyValueArgs Additional arguments forwarded to the `BitSerializer::KeyValue` wrapper.
 */
template <typename T, class... TKeyValueArgs>
class TestClassWithSubType
{
public:
	static constexpr char KeyName[] = "TestValue";

	TestClassWithSubType()
	{
		::BuildFixture(mTestValue);
	}

	explicit TestClassWithSubType(T&& initValue, TKeyValueArgs&&... args)
		: mTestValue(std::forward<T>(initValue))
		, mKeyValueExtraArgs(std::forward<TKeyValueArgs>(args)...)
	{
	}

	static void BuildFixture(TestClassWithSubType& fixture)
	{
		::BuildFixture(fixture.mTestValue);
	}

	void Assert(const TestClassWithSubType& actual) const
	{
		GTestExpectEq(mTestValue, actual.GetValue());
	}

	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		std::apply([this, &archive](auto&&... args) {
			archive << BitSerializer::KeyValue(KeyName, mTestValue, std::forward<decltype(args)>(args)...);
		}, mKeyValueExtraArgs);
	}

	bool operator==(const TestClassWithSubType& rhs) const
	{
		return mTestValue == rhs.mTestValue;
	}

	[[nodiscard]] const T& GetValue() const { return mTestValue; }

private:
	T mTestValue;
	std::tuple<TKeyValueArgs...> mKeyValueExtraArgs;
};

// Deduction guide for constructing `TestClassWithSubType` class
template<class TValue, class... TKeyValueArgs>
TestClassWithSubType(TValue, TKeyValueArgs...) -> TestClassWithSubType<TValue, TKeyValueArgs...>;


/**
 * @brief A test class with nullable fields.
 *
 * Saving omits an empty field wrapped with `OmitIfNull`.
 */
class TestClassWithNullableValues
{
public:
	static void BuildFixture(TestClassWithNullableValues& fixture)
	{
		fixture.optionalInt = ::BuildFixture<int>();
		fixture.sharedInt = std::make_shared<int>(::BuildFixture<int>());
	}

	void Assert(const TestClassWithNullableValues& rhs) const
	{
		EXPECT_EQ(id, rhs.id);
		GTestExpectEq(optionalInt, rhs.optionalInt);
		GTestExpectEq(sharedInt, rhs.sharedInt);
		GTestExpectEq(uniqueInt, rhs.uniqueInt);
	}

	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		archive << BitSerializer::KeyValue("id", id);
		archive << BitSerializer::PropertyValue("optionalInt", BitSerializer::OmitIfNull(optionalInt));
		archive << BitSerializer::KeyValue("sharedInt", BitSerializer::OmitIfNull(sharedInt));
		archive << BitSerializer::KeyValue("uniqueInt", BitSerializer::OmitIfNull(uniqueInt));
	}

	int id = 0;
	std::optional<int> optionalInt;
	std::shared_ptr<int> sharedInt;
	std::unique_ptr<int> uniqueInt;
};


/**
 * @brief A test class with a nullable value and a validator.
 *
 * @tparam TValue     Type of the nullable value.
 * @tparam TValidator Validator type.
 */
template <typename TValue, typename TValidator>
class TestClassWithNullableValidatedValue
{
public:
	explicit TestClassWithNullableValidatedValue(TValidator validator)
		: mValidator(std::move(validator))
	{ }

	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		archive << BitSerializer::KeyValue("value", BitSerializer::OmitIfNull(value), mValidator);
	}

	std::optional<TValue> value;

private:
	TValidator mValidator;
};


/**
 * @brief A test class with nullable XML attributes and properties (XML archive only).
 */
class TestClassWithNullableXmlFields
{
public:
	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		archive << BitSerializer::AttributeValue("attributeText", BitSerializer::OmitIfNull(attributeText));
		archive << BitSerializer::PropertyValue("propertyText", BitSerializer::OmitIfNull(propertyText));
		archive << BitSerializer::AttributeValue("attributeNumber", BitSerializer::OmitIfNull(attributeNumber));
	}

	std::optional<std::string> attributeText;
	std::optional<std::string> propertyText;
	std::shared_ptr<int> attributeNumber;
};


/**
 * @brief A test class with a nullable string field wrapped with `OmitIfNull`.
 */
class TestClassWithNullableString
{
public:
	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		archive << BitSerializer::KeyValue("text", BitSerializer::OmitIfNull(text));
	}

	std::optional<std::string> text;
};


/**
 * @brief A test class with nullable nested values wrapped with `OmitIfNull`.
 */
class TestClassWithNullableNestedValues
{
public:
	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		archive << BitSerializer::KeyValue("vector", BitSerializer::OmitIfNull(vector));
		archive << BitSerializer::KeyValue("object", BitSerializer::OmitIfNull(object));
	}

	std::optional<std::vector<int>> vector;
	std::optional<TestPointClass> object;
};


/**
 * @brief A test class with plain nullable properties (without `OmitIfNull`).
 */
class TestClassWithNullableProperties
{
public:
	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		archive << BitSerializer::PropertyValue("text", text);
		archive << BitSerializer::PropertyValue("number", number);
	}

	std::optional<std::string> text;
	std::optional<int> number;
};


/**
 * @brief A test class that wraps a single value under a runtime-configurable key.
 *
 * Useful when a test needs a specific key name, for example an invalid UTF sequence.
 *
 * @tparam T The wrapped value type.
 */
template <typename T>
class TestClassWithDynamicKey
{
public:
	TestClassWithDynamicKey() = default;

	explicit TestClassWithDynamicKey(std::string key, T value = T{})
		: Key(std::move(key))
		, Value(std::move(value))
	{
	}

	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		archive << BitSerializer::KeyValue(Key, Value);
	}

	std::string Key = "TestValue";
	T Value{};
};


/**
 * @brief A test class that wraps a single value under a `std::string_view` key and serializes it as a named field.
 *
 * Mirrors `TestClassWithSubType`, but the key is a `std::string_view` so that archives which natively support
 * view-based keys pass it through via `Detail::ToArchiveKey` without converting to `key_type`.
 *
 * @tparam T The wrapped value type.
 */
template <typename T>
class TestClassWithStringViewKey
{
public:
	static constexpr std::string_view KeyName = "TestValue";

	TestClassWithStringViewKey()
	{
		::BuildFixture(mTestValue);
	}

	explicit TestClassWithStringViewKey(T&& initValue)
		: mTestValue(std::forward<T>(initValue))
	{
	}

	static void BuildFixture(TestClassWithStringViewKey& fixture)
	{
		::BuildFixture(fixture.mTestValue);
	}

	void Assert(const TestClassWithStringViewKey& actual) const
	{
		GTestExpectEq(mTestValue, actual.GetValue());
	}

	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		archive << BitSerializer::KeyValue(KeyName, mTestValue);
	}

	bool operator==(const TestClassWithStringViewKey& rhs) const
	{
		return mTestValue == rhs.mTestValue;
	}

	[[nodiscard]] const T& GetValue() const { return mTestValue; }

private:
	T mTestValue;
};

// Deduction guide for constructing `TestClassWithStringViewKey` class
template<class TValue>
TestClassWithStringViewKey(TValue) -> TestClassWithStringViewKey<TValue>;


/**
 * @brief A test class that wraps multiple values as a `std::tuple` and serializes them as named fields.
 *
 * Each element is serialized under the key `"Member_<index>"` (e.g. "Member_0", "Member_1").
 * Use it instead of hand-writing a multi-field test class when you don't need to set the initial values
 * (all fields are filled via `BuildFixture`). To mark every field `Required()`, chain `.WithRequired()`.
 *
 * @tparam Args The types of the wrapped members.
 */
template <class ...Args>
class TestClassWithSubTypes : public std::tuple<Args...>
{
public:
	TestClassWithSubTypes() = default;
	TestClassWithSubTypes(Args... args)
		: std::tuple<Args...>(std::move(args)...)
	{
	}

	bool operator==(const TestClassWithSubTypes& rhs) const
	{
		return static_cast<const std::tuple<Args...>&>(*this) == static_cast<const std::tuple<Args...>&>(rhs);
	}

	template<std::size_t I = 0>
	static void BuildFixture([[maybe_unused]]TestClassWithSubTypes& fixture)
	{
		if constexpr (I == sizeof...(Args)) {
			return;
		}
		else
		{
			decltype(auto) member = std::get<I>(fixture);
			::BuildFixture(member);

			// Next
			BuildFixture<I + 1>(fixture);
		}
	}

	template<std::size_t I = 0>
	void Assert([[maybe_unused]]const TestClassWithSubTypes& rhs) const
	{
		if constexpr (I == sizeof...(Args)) {
			return;
		}
		else
		{
			// Get class member
			decltype(auto) expected = std::get<I>(*this);
			decltype(auto) actual = std::get<I>(rhs);

			// Assert
			GTestExpectEq(expected, actual);

			// Next
			Assert<I + 1>(rhs);
		}
	}

	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		SerializeImpl(archive);
	}

	TestClassWithSubTypes<Args...>& WithRequired()
	{
		mRequired = true;
		return *this;
	}

protected:
	template <class TArchive, std::size_t Index = 0, bool Reverse=false>
	void SerializeImpl([[maybe_unused]]TArchive& archive)
	{
		if constexpr (Index >= sizeof...(Args)) {
			return;
		}
		else
		{
			decltype(auto) member = std::get<Index>(*this);

			const auto key = "Member_" + BitSerializer::Convert::ToString(Index);
			if (mRequired)
			{
				archive << BitSerializer::KeyValue(key, member, BitSerializer::Required());
			}
			else
			{
				archive << BitSerializer::KeyValue(key, member);
			}

			// Serialize next value
			if constexpr (Reverse)
			{
				SerializeImpl<TArchive, Index - 1, Reverse>(archive);
			}
			else
			{
				SerializeImpl<TArchive, Index + 1>(archive);
			}
		}
	}

	bool mRequired = false;
};

//-----------------------------------------------------------------------------
class TestClassWithExternalSerialization
{
public:
	static void BuildFixture(TestClassWithExternalSerialization& fixture)
	{
		::BuildFixture(fixture.TestValue);
	}

	void Assert(const TestClassWithExternalSerialization& rhs) const
	{
		EXPECT_EQ(TestValue, rhs.TestValue);
	}

	int TestValue = 0;
};

template <class TArchive>
void SerializeObject(TArchive& archive, TestClassWithExternalSerialization& obj)
{
	archive << BitSerializer::KeyValue("TestValue", obj.TestValue);
}

//-----------------------------------------------------------------------------
template <typename TBase>
class TestClassWithInheritance : public TBase
{
public:
	static void BuildFixture(TestClassWithInheritance& fixture)
	{
		TBase::BuildFixture(fixture);
		::BuildFixture(fixture.mTestUInt32);
		::BuildFixture(fixture.mTestUInt64);
	}

	void Assert(const TestClassWithInheritance& rhs) const
	{
		this->TBase::Assert(rhs);
		EXPECT_EQ(mTestUInt32, rhs.mTestUInt32);
		EXPECT_EQ(mTestUInt64, rhs.mTestUInt64);
	}

	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		archive << BitSerializer::BaseObject<TBase>(*this);

		archive << BitSerializer::KeyValue(L"TestUInt32", mTestUInt32);
		archive << BitSerializer::KeyValue(L"TestUInt64", mTestUInt64);
	}

private:
	uint32_t mTestUInt32 = 0u;
	uint64_t mTestUInt64 = 0u;
};

//-----------------------------------------------------------------------------

template <class ...Args>
class TestClassWithReverseLoad : public TestClassWithSubTypes<Args...>
{
public:
	TestClassWithReverseLoad() = default;
	TestClassWithReverseLoad(Args... args)
		: std::tuple<Args...>(args...)
	{ }

	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		if (archive.IsLoading())
		{
			if constexpr (sizeof...(Args) > 0) {
				TestClassWithSubTypes<Args...>::template SerializeImpl<TArchive, sizeof...(Args) - 1, true>(archive);
			}
		}
		else {
			TestClassWithSubTypes<Args...>::SerializeImpl(archive);
		}
	}
};

//-----------------------------------------------------------------------------
template <typename T>
class TestClassWithCustomKeyType
{
public:
	static void BuildFixture(TestClassWithCustomKeyType& fixture)
	{
		::BuildFixture(fixture.minValue.second);
		::BuildFixture(fixture.maxValue.second);
	}

	void Assert(const TestClassWithCustomKeyType& rhs) const
	{
		EXPECT_EQ(minValue.second, rhs.minValue.second);
		EXPECT_EQ(maxValue.second, rhs.maxValue.second);
	}

	TestClassWithCustomKeyType() = default;

	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		archive << BitSerializer::KeyValue(minValue.first, minValue.second);
		archive << BitSerializer::KeyValue(maxValue.first, maxValue.second);
	}

	std::pair<T, int> minValue = { (std::numeric_limits<T>::min)(), {} };
	std::pair<T, int> maxValue = { (std::numeric_limits<T>::max)(), {} };
};

//-----------------------------------------------------------------------------
template <typename T, size_t ArraySize = 7>
class TestClassWithSubArray
{
public:
	static void BuildFixture(TestClassWithSubArray<T>& fixture) {
		::BuildFixture(fixture.mTestArray);
	}

	void Assert(const TestClassWithSubArray<T>& rhs) const {
		for (size_t i = 0; i < ArraySize; i++) {
			ASSERT_EQ(mTestArray[i], rhs.mTestArray[i]);
		}
	}

	template <class TArchive>
	void Serialize(TArchive& archive) {
		archive << BitSerializer::KeyValue(L"TestArray", mTestArray);
	}

private:
	T mTestArray[ArraySize];
};

//-----------------------------------------------------------------------------
template <typename T, size_t ArraySize1 = 3, size_t ArraySize2 = 5>
class TestClassWithSubTwoDimArray
{
public:
	static const size_t Array1stLevelSize = ArraySize1;
	static const size_t Array2stLevelSize = ArraySize2;

	static void BuildFixture(TestClassWithSubTwoDimArray& fixture) {
		::BuildFixture(fixture.mTestTwoDimArray);
	}

	void Assert(const TestClassWithSubTwoDimArray& rhs) const {
		for (size_t i = 0; i < ArraySize1; i++) {
			for (size_t c = 0; c < ArraySize2; c++) {
				GTestExpectEq(mTestTwoDimArray[i][c], rhs.mTestTwoDimArray[i][c]);
			}
		}
	}

	template <class TArchive>
	void Serialize(TArchive& archive) {
		archive << BitSerializer::KeyValue(L"TestTwoDimArray", mTestTwoDimArray);
	}

private:
	T mTestTwoDimArray[ArraySize1][ArraySize2];
};

//-----------------------------------------------------------------------------
template <typename TestType>
class TestClassForCheckValidation
{
public:
	static void BuildFixture(TestClassForCheckValidation<TestType>& fixture)
	{
		::BuildFixture(fixture.mExistField);
	}

	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		archive << BitSerializer::KeyValue("ExistField", mExistField, BitSerializer::Required());

		// Trying to load not existing field
		if constexpr (TArchive::IsLoading())
		{
			TestType notExistField{};
			archive << BitSerializer::KeyValue(L"NotExistingField", notExistField, BitSerializer::Required());
		}
	}

private:
	TestType mExistField;
};

template <typename TestType>
class TestClassForCheckCompatibleTypes
{
public:
	static void BuildFixture(TestClassForCheckCompatibleTypes<TestType>& fixture)
	{
		::BuildFixture(fixture.mTestField);
	}

	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		archive << BitSerializer::KeyValue("TestField", mTestField, BitSerializer::Required());
	}

private:
	TestType mTestField;
};

class TestClassWithMismatchedField
{
public:
	static void BuildFixture(TestClassWithMismatchedField& fixture)
	{
		::BuildFixture(fixture.id);
	}

	void Assert(const TestClassWithMismatchedField& rhs) const
	{
		GTestExpectEq(id, rhs.id);
	}

	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		if constexpr (TArchive::IsSaving())
		{
			archive << BitSerializer::KeyValue("id", id);
		}
		else
		{
			archive << BitSerializer::KeyValue("guid", id);
		}
	}

	std::string id;
};

class TestClassWithVersioning
{
public:
	static void BuildFixture(TestClassWithVersioning& fixture)
	{
		::BuildFixture(fixture.name);
		::BuildFixture(fixture.age);
	}

	void Assert(const TestClassWithVersioning& rhs) const
	{
		GTestExpectEq(name, rhs.name);
		GTestExpectEq(age, rhs.age);
		GTestExpectEq(rate, rhs.rate);
	}

	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		if constexpr (TArchive::IsSaving())
		{
			auto deprecatedField1 = ::BuildFixture<std::string>();
			auto deprecatedField2 = ::BuildFixture<bool>();
			auto deprecatedField3 = ::BuildFixture<int>();
			auto deprecatedField4 = ::BuildFixture<double>();

			archive << BitSerializer::KeyValue("deprecatedField1", deprecatedField1);
			archive << BitSerializer::KeyValue("name", name);
			archive << BitSerializer::KeyValue("deprecatedField2", deprecatedField2);
			archive << BitSerializer::KeyValue("age", age);
			archive << BitSerializer::KeyValue("deprecatedField3", deprecatedField3);
			archive << BitSerializer::KeyValue("rate", rate);
			archive << BitSerializer::KeyValue("deprecatedField4", deprecatedField4);
		}
		else
		{
			archive << BitSerializer::KeyValue("name", name);
			archive << BitSerializer::KeyValue("age", age);
		}
	}

	std::string name;
	uint8_t age{};
	double rate{};
};

//-----------------------------------------------------------------------------
template <class ...Args>
class TestClassWithAttributes : public std::tuple<Args...>
{
public:
	TestClassWithAttributes() = default;
	TestClassWithAttributes(Args... args)
		: std::tuple<Args...>(std::move(args)...)
	{
	}

	template<std::size_t I = 0>
	static void BuildFixture([[maybe_unused]]TestClassWithAttributes& fixture)
	{
		if constexpr (I == sizeof...(Args)) {
			return;
		}
		else
		{
			decltype(auto) member = std::get<I>(fixture);
			::BuildFixture(member);

			// Next
			BuildFixture<I + 1>(fixture);
		}
	}

	template<std::size_t I = 0>
	void Assert([[maybe_unused]]const TestClassWithAttributes& rhs) const
	{
		if constexpr (I == sizeof...(Args)) {
			return;
		}
		else
		{
			// Get class member
			decltype(auto) expected = std::get<I>(*this);
			decltype(auto) actual = std::get<I>(rhs);

			// Assert
			EXPECT_EQ(expected, actual);

			// Next
			Assert<I + 1>(rhs);
		}
	}

	template <class TArchive, std::size_t I = 0>
	void Serialize([[maybe_unused]]TArchive& archive)
	{
		if constexpr (I == sizeof...(Args)) {
			return;
		}
		else
		{
			decltype(auto) member = std::get<I>(*this);

			// Auto key adaptation uses for able to test different type of archives.
			static const auto attributeKey = BitSerializer::Convert::To<typename TArchive::key_type>("Attribute_")
				+ BitSerializer::Convert::To<typename TArchive::key_type>(I);
			archive << BitSerializer::AttributeValue(attributeKey, member);

			// Next
			Serialize<TArchive, I + 1>(archive);
		}
	}
};
