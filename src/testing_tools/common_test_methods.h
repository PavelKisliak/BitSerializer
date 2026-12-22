/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <filesystem>
#include <map>
#include <sstream>
#include <tuple>
#include <type_traits>
#if defined __has_include && __has_include(<version>)
#include <version>
#endif
#if defined(__cpp_lib_memory_resource)
#include <memory_resource>
#endif
#include <optional>

#include "common_test_entities.h"
#include "bitserializer/types/std/array.h"
#include "bitserializer/types/std/map.h"
#include "bitserializer/types/std/optional.h"
#include "bitserializer/types/std/tuple.h"
#include "bitserializer/types/std/vector.h"

// NOLINTBEGIN(bugprone-unchecked-optional-access)

/**
 * @brief Compares two floating-point values approximately using a given epsilon.
 *
 * @tparam T The floating-point type.
 * @param a First value to compare.
 * @param b Second value to compare.
 * @param epsilon The tolerance for comparison.
 * @return True if values are considered equal within the provided epsilon.
 */
template <typename T, std::enable_if_t<std::is_floating_point_v<T>, int> = 0>
static bool ApproximatelyEqual(T a, T b, T epsilon = std::numeric_limits<T>::epsilon())
{
	return std::fabs(a - b) <= ((std::fabs(a) < std::fabs(b) ? std::fabs(b) : std::fabs(a)) * epsilon);
}

/**
 * @brief Tests serialization and deserialization of a value directly at the root scope of an archive.
 *
 * @tparam TArchive The archive type used for serialization.
 * @tparam TValue The type of the value being tested.
 */
template <typename TArchive, typename TValue>
void TestSerializeType()
{
	// Arrange
	typename TArchive::preferred_output_type outputArchive{};
	TValue expected{};
	::BuildFixture(expected);
	TValue actual{};
	::BuildFixture(actual);

	// Act
	BitSerializer::SaveObject<TArchive>(expected, outputArchive);
	BitSerializer::LoadObject<TArchive>(actual, outputArchive);

	// Assert
	GTestExpectEq(expected, actual);
}

/**
 * @brief Tests serialization and deserialization of a specific value instance (root scope of archive).
 *
 * @tparam TArchive The archive type used for serialization.
 * @tparam T The type of the value being tested.
 * @param value The test value to serialize and deserialize.
 */
template <typename TArchive, typename T>
void TestSerializeType(T&& value)
{
	// Arrange
	typename TArchive::preferred_output_type outputArchive{};
	std::remove_reference_t<T> actual{};
	::BuildFixture(actual);

	// Act
	BitSerializer::SaveObject<TArchive>(value, outputArchive);
	BitSerializer::LoadObject<TArchive>(actual, outputArchive);

	// Assert
	GTestExpectEq(std::forward<T>(value), actual);
}

/**
 * @brief Tests serialization and deserialization of a key-value pair at the root scope (used only for testing XML archive).
 *
 * @tparam TArchive The archive type used for serialization.
 * @tparam TKey The type of the key.
 * @tparam TValue The type of the value.
 * @param keyValue The key-value pair to be serialized/deserialized.
 */
template<class TArchive, class TKey, class TValue, class... TArgs>
void TestSerializeType(BitSerializer::KeyValue<TKey, TValue, TArgs...>&& keyValue)
{
	// Arrange
	typename TArchive::preferred_output_type outputArchive{};
	decltype(auto) value = keyValue.GetValue();
	std::remove_reference_t<TValue> expected{ value };

	// Act
	BitSerializer::SaveObject<TArchive>(std::forward<BitSerializer::KeyValue<TKey, TValue, TArgs...>>(keyValue), outputArchive);
	::BuildFixture(value);
	// SaveObject/LoadObject accept the wrapper by rvalue reference but do not move from it,
	// so reusing the same instance for the save/load round-trip is intentional.
	// NOLINTNEXTLINE(bugprone-use-after-move)
	BitSerializer::LoadObject<TArchive>(std::forward<BitSerializer::KeyValue<TKey, TValue, TArgs...>>(keyValue), outputArchive);

	// Assert
	GTestExpectEq(expected, value);
}

/**
 * @brief Tests that `OmitIfNull` omits empty nullable fields on saving and loads them back.
 *
 * @tparam TArchive The archive type used for serialization.
 */
template <typename TArchive>
void TestOmitIfNullRoundTrip()
{
	// Empty values are not saved. Loading into a filled object resets them.
	{
		TestClassWithNullableValues source[1];
		typename TArchive::preferred_output_type outputArchive{};
		BitSerializer::SaveObject<TArchive>(source, outputArchive);

		TestClassWithNullableValues target[1];
		target[0].optionalInt = 1;
		target[0].sharedInt = std::make_shared<int>(2);
		target[0].uniqueInt = std::make_unique<int>(3);
		BitSerializer::LoadObject<TArchive>(target, outputArchive);

		EXPECT_FALSE(target[0].optionalInt.has_value());
		EXPECT_FALSE(target[0].sharedInt);
		EXPECT_FALSE(target[0].uniqueInt);
	}

	// Non-empty values are saved and loaded
	{
		TestClassWithNullableValues source[1];
		source[0].optionalInt = 42;
		source[0].sharedInt = std::make_shared<int>(43);
		source[0].uniqueInt = std::make_unique<int>(44);
		typename TArchive::preferred_output_type outputArchive{};
		BitSerializer::SaveObject<TArchive>(source, outputArchive);

		TestClassWithNullableValues target[1];
		BitSerializer::LoadObject<TArchive>(target, outputArchive);

		ASSERT_TRUE(target[0].optionalInt.has_value());
		EXPECT_EQ(42, target[0].optionalInt.value());
		ASSERT_FALSE(!target[0].sharedInt);
		EXPECT_EQ(43, *target[0].sharedInt);
		ASSERT_FALSE(!target[0].uniqueInt);
		EXPECT_EQ(44, *target[0].uniqueInt);
	}
}

/**
 * @brief Tests an empty, valid and invalid nullable value with a validator.
 *
 * An empty value is not validated.
 * A valid value passes.
 * An invalid value produces an error.
 *
 * @tparam TArchive   The archive type used for serialization.
 * @tparam TValue     Type of the nullable value.
 * @tparam TValidator Validator type.
 * @param validator   Validator instance.
 * @param validValue  Value accepted by the validator.
 * @param invalidValue Value rejected by the validator.
 */
template <typename TArchive, typename TValue, typename TValidator>
void TestOmitIfNullValidation(TValidator validator, const TValue& validValue, const TValue& invalidValue)
{
	using TEntity = TestClassWithNullableValidatedValue<TValue, TValidator>;

	// An empty value is not validated
	{
		TEntity source[1] = { TEntity(validator) };
		typename TArchive::preferred_output_type outputArchive{};
		BitSerializer::SaveObject<TArchive>(source, outputArchive);

		TEntity target[1] = { TEntity(validator) };
		EXPECT_NO_THROW(BitSerializer::LoadObject<TArchive>(target, outputArchive));
		EXPECT_FALSE(target[0].value.has_value());
	}

	// A valid value passes
	{
		TEntity source[1] = { TEntity(validator) };
		source[0].value = validValue;
		typename TArchive::preferred_output_type outputArchive{};
		BitSerializer::SaveObject<TArchive>(source, outputArchive);

		TEntity target[1] = { TEntity(validator) };
		EXPECT_NO_THROW(BitSerializer::LoadObject<TArchive>(target, outputArchive));
		ASSERT_TRUE(target[0].value.has_value());
		EXPECT_EQ(validValue, target[0].value.value());
	}

	// An invalid value produces a validation error
	{
		TEntity source[1] = { TEntity(validator) };
		source[0].value = invalidValue;
		typename TArchive::preferred_output_type outputArchive{};
		BitSerializer::SaveObject<TArchive>(source, outputArchive);

		TEntity target[1] = { TEntity(validator) };
		const auto ex = GTestExpectException<BitSerializer::ValidationException>([&] {
			BitSerializer::LoadObject<TArchive>(target, outputArchive);
		});
		EXPECT_EQ(BitSerializer::SerializationErrorCode::FailedValidation, ex.GetErrorCode());
		EXPECT_EQ(1U, ex.GetValidationErrors().size());
	}
}

template <typename TArchive>
void TestOmitIfNullWithNumberValidator()
{
	TestOmitIfNullValidation<TArchive>(BitSerializer::Validate::GreaterThan(10), 42, 5);
}

template <typename TArchive>
void TestOmitIfNullWithStringValidator()
{
	TestOmitIfNullValidation<TArchive>(BitSerializer::Validate::Email(),
		std::string("user@example.com"), std::string("not-an-email"));
}

/**
 * @brief Tests that `std::optional` array elements are still saved as `null`.
 *
 * Array elements are never omitted.
 *
 * @tparam TArchive The archive type used for serialization.
 */
template <typename TArchive>
void TestOptionalArrayElementsAreNotNullOmitted()
{
	const std::vector<std::optional<int>> source{ std::nullopt, 5 };
	typename TArchive::preferred_output_type outputArchive{};
	BitSerializer::SaveObject<TArchive>(source, outputArchive);

	std::vector<std::optional<int>> target{ 1, 2, 3 };
	BitSerializer::LoadObject<TArchive>(target, outputArchive);

	ASSERT_EQ(2U, target.size());
	EXPECT_FALSE(target[0].has_value());
	ASSERT_TRUE(target[1].has_value());
	EXPECT_EQ(5, *target[1]);
}

#if defined(__cpp_lib_memory_resource)
/**
 * @brief Tests serialization and deserialization of containers using polymorphic allocators.
 *
 * @tparam TArchive The archive type used for serialization.
 * @tparam TValue The container type with polymorphic allocator.
 */
template <typename TArchive, typename TValue>
void TestSerializePmrType()
{
	static_assert(std::is_same_v<typename TValue::allocator_type, std::pmr::polymorphic_allocator<typename TValue::value_type>>,
		"TestSerializePmrType: Invalid container type. Expected a `std::pmr` container.");

	// Arrange
	typename TArchive::preferred_output_type outputArchive{};
	char buffer[512]{};
	std::pmr::monotonic_buffer_resource pool{ std::data(buffer), std::size(buffer) };
	TValue expected(&pool);
	::BuildFixture(expected);
	TValue actual(&pool);
	::BuildFixture(actual);

	// Act
	BitSerializer::SaveObject<TArchive>(expected, outputArchive);
	BitSerializer::LoadObject<TArchive>(actual, outputArchive);

	// Assert
	GTestExpectEq(expected, actual);
}
#endif

/**
 * @brief Tests loading data into a different target type than the source type.
 *
 * @tparam TArchive The archive type used for serialization.
 * @tparam TSource The source value type.
 * @tparam TExpected The expected target value type.
 * @param value Source value to serialize.
 * @param expected Expected value after deserialization.
 */
template <typename TArchive, typename TSource, typename TExpected>
void TestLoadingToDifferentType(TSource&& value, const TExpected& expected)
{
	// Arrange
	typename TArchive::preferred_output_type outputArchive{};
	TExpected actual{};
	::BuildFixture(actual);

	// Act
	BitSerializer::SaveObject<TArchive>(value, outputArchive);
	BitSerializer::LoadObject<TArchive>(actual, outputArchive);

	// Assert
	GTestExpectEq(expected, actual);
}

/**
 * @brief Tests skipping key/value in the object when key doesn't match.
 *
 * @tparam TArchive The archive type used for serialization.
 */
template <typename TArchive>
void TestSkippingObjectValueWhenMismatchKey()
{
	// Arrange
	TestClassWithMismatchedField arrayOfObjects[3];
	::BuildFixture(arrayOfObjects);

	TestClassWithMismatchedField actual[3], expected[3];
	::BuildFixture(actual);
	std::copy(std::begin(actual), std::end(actual), std::begin(expected));

	// Act
	std::string outputArchive;
	BitSerializer::SaveObject<TArchive>(arrayOfObjects, outputArchive);
	BitSerializer::LoadObject<TArchive>(actual, outputArchive);

	// Assert (target fields in the object should not be changed when missing in the archive)
	GTestExpectEq(expected, actual);
}

/**
 * @brief Tests serialization and deserialization of a C-style array.
 *
 * @tparam TArchive The archive type used for serialization.
 * @tparam TValue Type of elements in the array.
 * @tparam SourceArraySize Size of the source array.
 * @tparam TargetArraySize Size of the target array.
 * @param options The serialization options.
 */
template<typename TArchive, typename TValue, size_t SourceArraySize = 7, size_t TargetArraySize = SourceArraySize>
void TestSerializeArray(const BitSerializer::SerializationOptions& options = BitSerializer::DefaultOptions)
{
	// Arrange
	TValue testArray[SourceArraySize]{};
	BuildFixture(testArray);
	typename TArchive::preferred_output_type outputArchive{};
	TValue actual[TargetArraySize]{};
	::BuildFixture(actual);

	// Act
	BitSerializer::SaveObject<TArchive>(testArray, outputArchive, options);
	BitSerializer::LoadObject<TArchive>(actual, outputArchive, options);

	// Assert
	for (size_t i = 0; i < (std::min)(SourceArraySize, TargetArraySize); i++)
	{
		GTestExpectEq(testArray[i], actual[i]);
	}
}

/**
 * @brief Tests serialization and deserialization of a named C-style array.
 *
 * @tparam TArchive The archive type used for serialization.
 * @tparam TValue Type of elements in the array.
 * @tparam SourceArraySize Size of the source array.
 * @tparam TargetArraySize Size of the target array.
 */
template<typename TArchive, typename TValue, size_t SourceArraySize = 7, size_t TargetArraySize = SourceArraySize>
void TestSerializeArrayWithKey()
{
	// Arrange
	TValue testArray[SourceArraySize]{};
	BuildFixture(testArray);
	typename TArchive::preferred_output_type outputArchive{};
	TValue actual[TargetArraySize]{};
	::BuildFixture(actual);

	// Act
	BitSerializer::SaveObject<TArchive>(BitSerializer::KeyValue(L"Root", testArray), outputArchive);
	BitSerializer::LoadObject<TArchive>(BitSerializer::KeyValue(L"Root", actual), outputArchive);

	// Assert
	for (size_t i = 0; i < (std::min)(SourceArraySize, TargetArraySize); i++) {
		GTestExpectEq(testArray[i], actual[i]);
	}
}

/**
 * @brief Tests serialization and deserialization of a two-dimensional C-style array.
 *
 * @tparam TArchive The archive type used for serialization.
 * @tparam TValue Type of elements in the array.
 * @tparam ArraySize1 Number of rows.
 * @tparam ArraySize2 Number of columns.
 */
template<typename TArchive, typename TValue, size_t ArraySize1 = 3, size_t ArraySize2 = 5>
void TestSerializeTwoDimensionalArray()
{
	// Arrange
	TValue testArray[ArraySize1][ArraySize2]{};
	BuildFixture(testArray);
	typename TArchive::preferred_output_type outputArchive{};
	TValue actual[ArraySize1][ArraySize2]{};
	::BuildFixture(actual);

	// Act
	BitSerializer::SaveObject<TArchive>(testArray, outputArchive);
	BitSerializer::LoadObject<TArchive>(actual, outputArchive);

	// Assert
	for (size_t i = 0; i < ArraySize1; i++) {
		for (size_t c = 0; c < ArraySize2; c++) {
			GTestExpectEq(testArray[i][c], actual[i][c]);
		}
	}
}

/**
 * @brief Verifies that the return-value `SaveObject` overload honors an explicit non-default `TOutput`.
 *
 * @tparam TArchive The archive type used for serialization.
 * @tparam T The value type to serialize.
 * @param value Value to serialize.
 */
template <typename TArchive, typename T>
void TestSaveObjectWithExplicitOutputStream(T&& value)
{
	BitSerializer::SerializationOptions options;
	options.streamOptions.writeBom = false;

	auto result = BitSerializer::SaveObject<TArchive, std::decay_t<T>, std::ostringstream>(std::forward<T>(value), options);
	static_assert(std::is_same_v<decltype(result), std::ostringstream>);
	EXPECT_FALSE(result.str().empty());
}

/**
 * @brief Tests serialization and deserialization of a class through stream I/O.
 *
 * @tparam TArchive The archive type used for serialization.
 * @tparam T The class type to test.
 * @param value Instance of the class to serialize/deserialize.
 */
template <typename TArchive, typename T>
void TestSerializeClassToStream(T&& value)
{
	// Arrange
	std::stringstream outputStream;
	std::decay_t<T> actual{};
	::BuildFixture(actual);

	// Act
	BitSerializer::SaveObject<TArchive>(value, outputStream);
	outputStream.seekg(0, std::ios::beg);
	BitSerializer::LoadObject<TArchive>(actual, outputStream);

	// Assert
	value.Assert(actual);
}

/**
 * @brief Tests serialization and deserialization of an array through stream I/O.
 *
 * @tparam TArchive The archive type used for serialization.
 * @tparam T The element type of the array.
 * @tparam ArraySize Number of elements in the array.
 * @param testArray The array to serialize/deserialize.
 */
template <typename TArchive, typename T, size_t ArraySize = 3>
void TestSerializeArrayToStream(T(&testArray)[ArraySize])
{
	// Arrange
	std::stringstream outputStream;
	T actual[ArraySize]{};
	::BuildFixture(actual);

	// Act
	BitSerializer::SaveObject<TArchive>(testArray, outputStream);
	outputStream.seekg(0, std::ios::beg);
	BitSerializer::LoadObject<TArchive>(actual, outputStream);

	// Assert
	for (size_t i = 0; i < ArraySize; i++)
	{
		testArray[i].Assert(actual[i]);
	}
}

/**
 * @brief Tests serialization and deserialization of an array to/from a file.
 *
 * @tparam TArchive The archive type used for serialization.
 * @tparam ArraySize Number of elements in the array.
 * @param testOverwrite Whether to overwrite existing files.
 */
template <typename TArchive, size_t ArraySize = 3>
void TestSerializeArrayToFile(bool testOverwrite = false)
{
	// Arrange
	auto testFilePath = std::filesystem::temp_directory_path() / ("TestArchive." + BitSerializer::Convert::ToString(TArchive::archive_type));
	if (!testOverwrite)
	{
		std::filesystem::remove(testFilePath);
	}
	TestPointClass testArray[ArraySize], actual[ArraySize];
	BuildFixture(testArray);
	::BuildFixture(actual);

	// Act
	BitSerializer::SaveObjectToFile<TArchive>(testArray, testFilePath, {}, testOverwrite);
	BitSerializer::LoadObjectFromFile<TArchive>(actual, testFilePath);

	// Assert
	for (size_t i = 0; i < ArraySize; i++)
	{
		testArray[i].Assert(actual[i]);
	}
}

/**
 * @brief Tests that an exception is thrown when trying to save to an existing file.
 *
 * @tparam TArchive The archive type used for serialization.
 */
template <typename TArchive>
void TestThrowExceptionWhenFileAlreadyExists()
{
	// Arrange
	const auto testFilePath = std::filesystem::temp_directory_path() / "TestArchive.data";
	std::ofstream stream;
	stream.open(testFilePath, std::ofstream::out | std::ofstream::binary | std::ofstream::trunc);
	ASSERT_TRUE(stream.is_open());
	stream << std::string("Test");
	stream.close();

	// Act
	try
	{
		TestPointClass testArray[1];
		BitSerializer::SaveObjectToFile<TArchive>(testArray, testFilePath);
		ASSERT_FALSE(true);
	}
	catch (BitSerializer::SerializationException& ex)
	{
		// Assert
		EXPECT_EQ(BitSerializer::SerializationErrorCode::InputOutputError, ex.GetErrorCode());
	}
}

/**
 * @brief Tests that deserializing into a non-empty container replaces its contents correctly.
 *
 * @tparam TArchive The archive type used for serialization.
 * @tparam TContainer The container type.
 * @param targetContainerSize Initial size of the target container before deserialization.
 */
template <typename TArchive, typename TContainer>
void TestLoadToNotEmptyContainer(size_t targetContainerSize)
{
	// Arrange
	typename TArchive::preferred_output_type outputArchive{};
	TContainer expected{};
	::BuildFixture(expected);
	TContainer actual(targetContainerSize);
	::BuildFixture(actual);

	// Act
	auto archiveData = BitSerializer::SaveObject<TArchive>(expected);
	BitSerializer::LoadObject<TArchive>(actual, archiveData);

	// Assert
	EXPECT_EQ(expected, actual);
}

/**
 * @brief Tests that a non-empty container is properly cleared when deserializing an empty array.
 *
 * @tparam TArchive The archive type used for serialization.
 * @tparam TContainer The container type.
 */
template<typename TArchive, typename TContainer>
void TestLoadingEmptyContainer()
{
	// Arrange
	TContainer emptyContainer;
	typename TArchive::preferred_output_type outputArchive{};
	TContainer actual;
	BuildFixture(actual);

	// Act
	BitSerializer::SaveObject<TArchive>(emptyContainer, outputArchive);
	BitSerializer::LoadObject<TArchive>(actual, outputArchive);

	// Assert
	ASSERT_TRUE(actual.empty());
}

/**
 * @brief Test that verifies that appropriate exception is thrown when validation fails.
 *
 * @tparam TArchive The archive type used for serialization.
 * @tparam T The object type containing named fields.
 */
template <typename TArchive, class T>
void TestValidationForNamedValues()
{
	// Arrange
	T testObj[1]{};
	BuildFixture(testObj);
	typename TArchive::preferred_output_type outputArchive{};

	// Act
	bool result = false;
	BitSerializer::SaveObject<TArchive>(testObj, outputArchive);
	try
	{
		BitSerializer::LoadObject<TArchive>(testObj, outputArchive);
		result = true;
	}
	catch (BitSerializer::ValidationException& ex)
	{
		// Assert
		EXPECT_EQ(BitSerializer::SerializationErrorCode::FailedValidation, ex.GetErrorCode());
		EXPECT_EQ(1U, ex.GetValidationErrors().size());
	}

	EXPECT_FALSE(result);
}

/**
 * @brief Tests validators and refiners on a missing named field.
 *
 * `Required()` rejects the absent field, `Validate::NotNull()` accepts it and `Refine::Fallback()` applies the default.
 *
 * @tparam TArchive The archive type used for serialization.
 */
template <typename TArchive>
void TestValidationStatusesOnMissingField()
{
	TestClassWithDynamicKey<int> source[1] = { TestClassWithDynamicKey<int>("OtherKey", 1) };
	typename TArchive::preferred_output_type outputArchive{};
	BitSerializer::SaveObject<TArchive>(source, outputArchive);

	using TRequiredTarget = TestClassWithSubType<int, BitSerializer::Validate::Required>;
	TRequiredTarget requiredTarget[1] = { TRequiredTarget(5, BitSerializer::Validate::Required()) };
	const auto ex = GTestExpectException<BitSerializer::ValidationException>([&] {
		BitSerializer::LoadObject<TArchive>(requiredTarget, outputArchive);
	});
	EXPECT_EQ(BitSerializer::SerializationErrorCode::FailedValidation, ex.GetErrorCode());
	ASSERT_EQ(1U, ex.GetValidationErrors().size());
	EXPECT_EQ("Value is required", ex.GetValidationErrors().begin()->second.front());

	using TNotNullTarget = TestClassWithSubType<int, BitSerializer::Validate::NotNull>;
	TNotNullTarget notNullTarget[1] = { TNotNullTarget(5, BitSerializer::Validate::NotNull()) };
	EXPECT_NO_THROW(BitSerializer::LoadObject<TArchive>(notNullTarget, outputArchive));
	EXPECT_EQ(5, notNullTarget[0].GetValue());

	using TFallbackTarget = TestClassWithSubType<int, BitSerializer::Refine::Fallback<int>>;
	TFallbackTarget fallbackTarget[1] = { TFallbackTarget(5, BitSerializer::Refine::Fallback(42)) };
	EXPECT_NO_THROW(BitSerializer::LoadObject<TArchive>(fallbackTarget, outputArchive));
	EXPECT_EQ(42, fallbackTarget[0].GetValue());
}

/**
 * @brief Tests validators and refiners on an explicit `null` value.
 *
 * Intended for archives that can represent `null` (not CSV).
 *
 * @tparam TArchive The archive type used for serialization.
 */
template <typename TArchive>
void TestValidationStatusesOnNull()
{
	using TSource = TestClassWithSubType<std::optional<int>>;
	TSource source[1] = { TSource(std::optional<int>()) };
	typename TArchive::preferred_output_type outputArchive{};
	BitSerializer::SaveObject<TArchive>(source, outputArchive);

	// Required accepts null for a nullable-capable target
	using TRequiredOptionalTarget = TestClassWithSubType<std::optional<int>, BitSerializer::Validate::Required>;
	TRequiredOptionalTarget requiredOptionalTarget[1] = {
		TRequiredOptionalTarget(std::optional<int>(5), BitSerializer::Validate::Required())
	};
	EXPECT_NO_THROW(BitSerializer::LoadObject<TArchive>(requiredOptionalTarget, outputArchive));
	EXPECT_FALSE(requiredOptionalTarget[0].GetValue().has_value());

	// Required rejects null for a non-nullable target
	using TRequiredTarget = TestClassWithSubType<int, BitSerializer::Validate::Required>;
	TRequiredTarget requiredTarget[1] = { TRequiredTarget(5, BitSerializer::Validate::Required()) };
	const auto requiredEx = GTestExpectException<BitSerializer::ValidationException>([&] {
		BitSerializer::LoadObject<TArchive>(requiredTarget, outputArchive);
	});
	EXPECT_EQ(BitSerializer::SerializationErrorCode::FailedValidation, requiredEx.GetErrorCode());
	ASSERT_EQ(1U, requiredEx.GetValidationErrors().size());
	EXPECT_EQ("Value is required", requiredEx.GetValidationErrors().begin()->second.front());
	EXPECT_EQ(5, requiredTarget[0].GetValue());

	// NotNull rejects null
	using TNotNullTarget = TestClassWithSubType<std::optional<int>, BitSerializer::Validate::NotNull>;
	TNotNullTarget notNullTarget[1] = {
		TNotNullTarget(std::optional<int>(5), BitSerializer::Validate::NotNull())
	};
	const auto notNullEx = GTestExpectException<BitSerializer::ValidationException>([&] {
		BitSerializer::LoadObject<TArchive>(notNullTarget, outputArchive);
	});
	EXPECT_EQ(BitSerializer::SerializationErrorCode::FailedValidation, notNullEx.GetErrorCode());
	ASSERT_EQ(1U, notNullEx.GetValidationErrors().size());
	EXPECT_EQ("Value must not be null", notNullEx.GetValidationErrors().begin()->second.front());

	// Fallback preserves an explicit null
	using TFallbackOptionalTarget = TestClassWithSubType<std::optional<int>, BitSerializer::Refine::Fallback<int>>;
	TFallbackOptionalTarget fallbackOptionalTarget[1] = {
		TFallbackOptionalTarget(std::optional<int>(5), BitSerializer::Refine::Fallback(42))
	};
	EXPECT_NO_THROW(BitSerializer::LoadObject<TArchive>(fallbackOptionalTarget, outputArchive));
	EXPECT_FALSE(fallbackOptionalTarget[0].GetValue().has_value());

	using TFallbackTarget = TestClassWithSubType<int, BitSerializer::Refine::Fallback<int>>;
	TFallbackTarget fallbackTarget[1] = { TFallbackTarget(5, BitSerializer::Refine::Fallback(42)) };
	EXPECT_NO_THROW(BitSerializer::LoadObject<TArchive>(fallbackTarget, outputArchive));
	EXPECT_EQ(5, fallbackTarget[0].GetValue());
}

/**
 * @brief Tests that `Refine::Fallback()` applies when a value is skipped by `MismatchedTypesPolicy::Skip`.
 *
 * @tparam TArchive The archive type used for serialization.
 */
template <typename TArchive>
void TestFallbackOnSkippedValue()
{
	using TSource = TestClassWithSubType<std::string>;
	TSource source[1] = { TSource(std::string("invalid")) };
	typename TArchive::preferred_output_type outputArchive{};
	BitSerializer::SaveObject<TArchive>(source, outputArchive);

	using TTarget = TestClassWithSubType<int, BitSerializer::Refine::Fallback<int>>;
	TTarget target[1] = { TTarget(5, BitSerializer::Refine::Fallback(42)) };
	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;
	EXPECT_NO_THROW(BitSerializer::LoadObject<TArchive>(target, outputArchive, options));
	EXPECT_EQ(42, target[0].GetValue());
}

/**
 * @brief Tests overflow handling policy during deserialzation.
 *
 * @tparam TArchive The archive type used for serialization.
 * @tparam TSourceType The original numeric type.
 * @tparam TTargetType The target numeric type.
 * @param overflowNumberPolicy Policy for handling overflows.
 */
template <typename TArchive, class TSourceType, class TTargetType>
void TestOverflowNumberPolicy(BitSerializer::OverflowNumberPolicy overflowNumberPolicy)
{
	// Arrange
	static_assert(std::is_arithmetic_v<TSourceType> && std::is_arithmetic_v<TTargetType>);
	static_assert(sizeof (TSourceType) >= sizeof (TTargetType));

	TSourceType testValue;
	if constexpr (std::is_floating_point_v<TTargetType>)
	{
		if constexpr (std::is_floating_point_v<TTargetType>) {
			testValue = TSourceType((std::numeric_limits<TTargetType>::max)()) * 1.00001;
		}
		else {
			testValue = (std::numeric_limits<TSourceType>::min)();
		}
	}
	else
	{
		if constexpr (std::is_floating_point_v<TSourceType>)
		{
			// Test cast from floating point number to integer
			testValue = TSourceType(3.141592654f);
		}
		else
		{
			if constexpr (std::is_signed_v<TTargetType>) {
				testValue = TSourceType((std::numeric_limits<TTargetType>::min)()) - 1;
			}
			else {
				testValue = TSourceType((std::numeric_limits<TTargetType>::max)()) + 1;
			}
		}
	}
	TestClassWithSubTypes<TSourceType, TSourceType> sourceObj[1]{ { testValue, BuildFixture<TSourceType>() } };
	TestClassWithSubTypes<TTargetType, TSourceType> targetObj[1];
	targetObj->WithRequired();

	BitSerializer::SerializationOptions options;
	options.overflowNumberPolicy = overflowNumberPolicy;
	typename TArchive::preferred_output_type outputArchive{};
	BitSerializer::SaveObject<TArchive>(sourceObj, outputArchive);

	// Act / Assert
	switch (overflowNumberPolicy)
	{
	case BitSerializer::OverflowNumberPolicy::ThrowError:
		try
		{
			BitSerializer::LoadObject<TArchive>(targetObj, outputArchive, options);
			EXPECT_TRUE(false);
		}
		catch (const BitSerializer::SerializationException& ex)
		{
			EXPECT_EQ(BitSerializer::SerializationErrorCode::Overflow, ex.GetErrorCode());
		}
		break;

	case BitSerializer::OverflowNumberPolicy::Skip:
		try
		{
			BitSerializer::LoadObject<TArchive>(targetObj, outputArchive, options);
			EXPECT_TRUE(false);
		}
		catch (const BitSerializer::ValidationException& ex)
		{
			EXPECT_EQ(BitSerializer::SerializationErrorCode::FailedValidation, ex.GetErrorCode());
			EXPECT_EQ(1U, ex.GetValidationErrors().size());
		}
		// Second value should be loaded
		GTestExpectEq(std::get<1>(sourceObj[0]), std::get<1>(targetObj[0]));
		break;
	}
}

/**
 * @brief Tests a field mismatch inside an array of objects, including the resulting validation behavior.
 *
 * Source and target are wrapped in `TestClassWithSubTypes<T, T>` to keep the root an array (CSV-compatible).
 * For `Skip`, the target fields are marked `Required()`, so the helper expects `ValidationException`.
 * For arbitrary targets/inputs without these assumptions use `TestMismatchedTypesPolicy(input, target, policy)`.
 *
 * @tparam TArchive The archive type used for serialization.
 * @tparam TSourceType Original data type.
 * @tparam TTargetType Expected data type.
 * @param mismatchedTypesPolicy Policy for handling type mismatches.
 */
template <typename TArchive, class TSourceType, class TTargetType>
void TestMismatchedFieldPolicy(BitSerializer::MismatchedTypesPolicy mismatchedTypesPolicy)
{
	// Arrange
	static_assert(!std::is_same_v<TSourceType, TTargetType>);

	// Use array with one object for compatibility with formats like CSV
	TestClassWithSubTypes<TSourceType, TTargetType> sourceObj[1];
	if constexpr (std::is_signed_v<TSourceType>)
	{
		std::get<TSourceType>(sourceObj[0]) = std::numeric_limits<TSourceType>::min();
	}
	else if constexpr (std::is_unsigned_v<TSourceType>)
	{
		std::get<TSourceType>(sourceObj[0]) = std::numeric_limits<TSourceType>::max();
	}
	else
	{
		BuildFixture(sourceObj);
	}
	TestClassWithSubTypes<TTargetType, TTargetType> targetObj[1];
	// Loading with "Required" validator for force throw ValidationException
	targetObj->WithRequired();

	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = mismatchedTypesPolicy;
	typename TArchive::preferred_output_type outputArchive{};
	BitSerializer::SaveObject<TArchive>(sourceObj, outputArchive);

	// Act / Assert
	try
	{
		BitSerializer::LoadObject<TArchive>(targetObj, outputArchive, options);
		EXPECT_TRUE(false);
	}
	catch (const BitSerializer::ValidationException& ex)
	{
		// Null values are handled separately and not affected by MismatchedTypesPolicy
		if (mismatchedTypesPolicy == BitSerializer::MismatchedTypesPolicy::ThrowError && !std::is_same_v<TSourceType, std::nullptr_t>)
		{
			EXPECT_EQ(BitSerializer::SerializationErrorCode::MismatchedTypes, ex.GetErrorCode());
		}
		else
		{
			EXPECT_EQ(BitSerializer::SerializationErrorCode::FailedValidation, ex.GetErrorCode());
			EXPECT_EQ(1U, ex.GetValidationErrors().size());
		}
		// Second value should still be loaded correctly
		GTestExpectEq(std::get<1>(sourceObj[0]), std::get<1>(targetObj[0]));
	}
	catch (const BitSerializer::SerializationException& ex)
	{
		// Null values are handled separately and not affected by MismatchedTypesPolicy
		if (mismatchedTypesPolicy == BitSerializer::MismatchedTypesPolicy::ThrowError && !std::is_same_v<TSourceType, std::nullptr_t>) {
			EXPECT_EQ(BitSerializer::SerializationErrorCode::MismatchedTypes, ex.GetErrorCode());
		}
		else
		{
			EXPECT_TRUE(false);
		}
	}
}

/**
 * @brief Tests a mismatched value loaded into an arbitrary target with the given `MismatchedTypesPolicy`.
 *
 * Unlike `TestMismatchedFieldPolicy`, this helper does not assume a particular wrapper/root shape:
 * the caller provides the archive-specific serialized input and the target object.
 *
 * @tparam TArchive The archive type used for serialization.
 * @tparam TTarget The target type (may be a root value, an object, an array, etc.).
 * @param input Archive-specific serialized input containing a mismatched value.
 * @param target The target object to load into.
 * @param mismatchedTypesPolicy Policy for handling the type mismatch.
 */
template <typename TArchive, typename TTarget>
void TestMismatchedTypesPolicy(const typename TArchive::preferred_output_type& input, TTarget& target,
	BitSerializer::MismatchedTypesPolicy mismatchedTypesPolicy)
{
	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = mismatchedTypesPolicy;

	if (mismatchedTypesPolicy == BitSerializer::MismatchedTypesPolicy::ThrowError)
	{
		const auto ex = GTestExpectException<BitSerializer::SerializationException>([&] {
			BitSerializer::LoadObject<TArchive>(target, input, options);
		});
		EXPECT_EQ(BitSerializer::SerializationErrorCode::MismatchedTypes, ex.GetErrorCode());
	}
	else
	{
		EXPECT_NO_THROW(BitSerializer::LoadObject<TArchive>(target, input, options));
	}
}

/**
 * @brief Serializes a root value of `TSourceType` and loads it into `TTargetType` with the given policy.
 *
 * @tparam TArchive The archive type used for serialization.
 * @tparam TSourceType The source root type.
 * @tparam TTargetType The target root type.
 * @tparam TCheck Optional callback invoked with the target after loading (e.g. to verify it was not modified).
 * @param mismatchedTypesPolicy Policy for handling the type mismatch.
 * @param check Optional callback for post-load checks.
 */
template <typename TArchive, typename TSourceType, typename TTargetType, typename TCheck = std::nullptr_t>
void TestRootMismatchPolicy(BitSerializer::MismatchedTypesPolicy mismatchedTypesPolicy, TCheck&& check = nullptr)
{
	TSourceType source{};
	BuildFixture(source);
	typename TArchive::preferred_output_type input;
	BitSerializer::SaveObject<TArchive>(source, input);

	TTargetType target{};
	TestMismatchedTypesPolicy<TArchive>(input, target, mismatchedTypesPolicy);

	if constexpr (!std::is_same_v<std::decay_t<TCheck>, std::nullptr_t>) {
		check(target);
	}
}

/**
 * @brief Tests loading a non-null value into `std::nullptr_t` with the given `MismatchedTypesPolicy`.
 *
 * @tparam TArchive The archive type used for serialization.
 * @param mismatchedTypesPolicy Policy for handling the type mismatch.
 */
template <typename TArchive>
void TestNullTargetPolicy(BitSerializer::MismatchedTypesPolicy mismatchedTypesPolicy)
{
	using SourceType = TestClassWithSubType<int>[1];
	using TargetType = TestClassWithSubType<std::nullptr_t>[1];

	TestRootMismatchPolicy<TArchive, SourceType, TargetType>(
		mismatchedTypesPolicy,
		[](const auto& target) {
			for (const auto& item : target) {
				EXPECT_EQ(nullptr, item.GetValue());
			}
		});
}

/**
 * @brief Tests that a missing field is not an error when loading into `std::nullptr_t`.
 *
 * @tparam TArchive The archive type used for serialization.
 */
template <typename TArchive>
void TestMissingNullTargetKey()
{
	// Arrange: save the value under a different key
	TestClassWithMismatchedField source[1];
	source[0].id = "123";
	typename TArchive::preferred_output_type input;
	BitSerializer::SaveObject<TArchive>(source, input);

	// Act / Assert
	TestClassWithSubType<std::nullptr_t> target[1];
	EXPECT_NO_THROW(BitSerializer::LoadObject<TArchive>(target, input));
	EXPECT_EQ(nullptr, target[0].GetValue());
}

/**
 * @brief Tests UTF encoding error handling policy during serialization/deserialization.
 *
 * @tparam TArchive The archive type used for serialization.
 * @param utfEncodingErrorPolicy Policy for handling UTF encoding errors.
 */
template <typename TArchive>
void TestEncodingPolicy(BitSerializer::Convert::Utf::UtfEncodingErrorPolicy utfEncodingErrorPolicy)
{
	// Arrange: Create strings with invalid UTF sequences
	const std::string wrongUtf8(MakeStringFromSequence(0b11111110, 0b11111111));
	const std::string testUtf8Value = wrongUtf8 + "test_value" + wrongUtf8;

	const std::u16string wrongUtf16({ BitSerializer::Convert::Utf::UnicodeTraits::LowSurrogatesEnd, BitSerializer::Convert::Utf::UnicodeTraits::LowSurrogatesStart });
	const std::u16string testUtf16Value = wrongUtf16 + u"test_value" + wrongUtf16;

	TestClassWithSubTypes<std::string, std::u16string> sourceObj[1]{ { testUtf8Value, testUtf16Value } };
	TestClassWithSubTypes<std::u16string, std::string> targetObj[1];

	BitSerializer::SerializationOptions options;
	options.utfEncodingErrorPolicy = utfEncodingErrorPolicy;
	typename TArchive::preferred_output_type outputArchive{};

	// Act / Assert
	switch (utfEncodingErrorPolicy)
	{
	case BitSerializer::Convert::Utf::UtfEncodingErrorPolicy::ThrowError:
		try
		{
			BitSerializer::SaveObject<TArchive>(sourceObj, outputArchive, options);
			BitSerializer::LoadObject<TArchive>(targetObj, outputArchive, options);
			EXPECT_TRUE(false) << "Should throw exception when encoding wrong UTF sequence";
		}
		catch (const BitSerializer::SerializationException& ex)
		{
			EXPECT_EQ(BitSerializer::SerializationErrorCode::UtfEncodingError, ex.GetErrorCode());
		}
		catch (...)
		{
			EXPECT_TRUE(false) << "Should throw BitSerializer::SerializationException type when encoding wrong UTF sequence";
		}
		break;

	case BitSerializer::Convert::Utf::UtfEncodingErrorPolicy::Skip:
		try
		{
			BitSerializer::SaveObject<TArchive>(sourceObj, outputArchive, options);
			BitSerializer::LoadObject<TArchive>(targetObj, outputArchive, options);

#pragma warning(push)
#pragma warning(disable: 4566)
			EXPECT_EQ(u"��test_value��", std::get<0>(targetObj[0]));
			EXPECT_EQ(UTF8("��test_value��"), std::get<1>(targetObj[0]));
#pragma warning(pop)
		}
		catch (...)
		{
			EXPECT_TRUE(false) << "Should not throw exception when policy is `Skip`";
		}
		break;
	}
}

/**
 * @brief Tests that skipped array elements still consume an array slot.
 *
 * Null values and values rejected by `OverflowNumberPolicy::Skip` are skipped, but they must not
 * shift the following values or break the fixed-size array validation. The target slot keeps its
 * value (or stays default for a newly created container element).
 *
 * @tparam TArchive The archive type used for serialization.
 */
template <typename TArchive>
void TestSkippedArrayValues()
{
	using OutputFormat = typename TArchive::preferred_output_type;

	// Null values are excluded from MismatchedTypesPolicy processing and just skipped
	{
		const std::vector<std::optional<int>> source{ std::nullopt, 5 };
		OutputFormat outputData;
		BitSerializer::SaveObject<TArchive>(source, outputData);

		int fixedTarget[2]{ 7, 8 };
		BitSerializer::LoadObject<TArchive>(fixedTarget, outputData);
		EXPECT_EQ(7, fixedTarget[0]);
		EXPECT_EQ(5, fixedTarget[1]);

		std::vector<int> prefilledTarget{ 7, 8 };
		BitSerializer::LoadObject<TArchive>(prefilledTarget, outputData);
		EXPECT_EQ((std::vector<int>{ 7, 5 }), prefilledTarget);

		std::vector<int> emptyTarget;
		BitSerializer::LoadObject<TArchive>(emptyTarget, outputData);
		EXPECT_EQ((std::vector<int>{ 0, 5 }), emptyTarget);
	}

	// Values rejected by OverflowNumberPolicy::Skip
	{
		const std::vector<int32_t> source{ 1000, 5 };
		OutputFormat outputData;
		BitSerializer::SaveObject<TArchive>(source, outputData);

		BitSerializer::SerializationOptions options;
		options.overflowNumberPolicy = BitSerializer::OverflowNumberPolicy::Skip;

		int8_t fixedTarget[2]{ 7, 8 };
		BitSerializer::LoadObject<TArchive>(fixedTarget, outputData, options);
		EXPECT_EQ(7, static_cast<int>(fixedTarget[0]));
		EXPECT_EQ(5, static_cast<int>(fixedTarget[1]));

		std::vector<int8_t> prefilledTarget{ 7, 8 };
		BitSerializer::LoadObject<TArchive>(prefilledTarget, outputData, options);
		EXPECT_EQ((std::vector<int8_t>{ 7, 5 }), prefilledTarget);
	}

	// A skipped nested array
	{
		const std::vector<std::optional<std::vector<int>>> source{ std::nullopt, std::vector<int>{ 5 } };
		OutputFormat outputData;
		BitSerializer::SaveObject<TArchive>(source, outputData);

		std::vector<std::vector<int>> target;
		BitSerializer::LoadObject<TArchive>(target, outputData);
		ASSERT_EQ(2U, target.size());
		EXPECT_TRUE(target[0].empty());
		EXPECT_EQ((std::vector<int>{ 5 }), target[1]);
	}
}

/**
 * @brief Tests that a value rejected by `MismatchedTypesPolicy::Skip` still consumes an array slot.
 *
 * @tparam TArchive The archive type used for serialization.
 * @param input Serialized array with a mismatched first value and a loadable second value.
 */
template <typename TArchive>
void TestMismatchedArrayValue(const typename TArchive::preferred_output_type& input)
{
	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;

	int fixedTarget[2]{ 7, 8 };
	BitSerializer::LoadObject<TArchive>(fixedTarget, input, options);
	EXPECT_EQ(7, fixedTarget[0]);
	EXPECT_EQ(5, fixedTarget[1]);

	std::vector<int> prefilledTarget{ 7, 8 };
	BitSerializer::LoadObject<TArchive>(prefilledTarget, input, options);
	EXPECT_EQ((std::vector<int>{ 7, 5 }), prefilledTarget);
}

/**
 * @brief Tests that a scalar in place of an object in an array is skipped and still consumes a slot.
 *
 * @tparam TArchive The archive type used for serialization.
 */
template <typename TArchive>
void TestMismatchedObjectArrayValue()
{
	// Arrange
	const std::tuple<TestPointClass, int, TestPointClass> source{
		TestPointClass(1, 2), 5, TestPointClass(3, 4) };
	typename TArchive::preferred_output_type input;
	BitSerializer::SaveObject<TArchive>(source, input);

	BitSerializer::SerializationOptions options;
	options.mismatchedTypesPolicy = BitSerializer::MismatchedTypesPolicy::Skip;

	TestPointClass actual[3];
	actual[0] = TestPointClass(0, 0);
	actual[1] = TestPointClass(-1, -1);
	actual[2] = TestPointClass(0, 0);

	// Act
	BitSerializer::LoadObject<TArchive>(actual, input, options);

	// Assert
	EXPECT_EQ(1, actual[0].x);
	EXPECT_EQ(2, actual[0].y);
	EXPECT_EQ(-1, actual[1].x);
	EXPECT_EQ(-1, actual[1].y);
	EXPECT_EQ(3, actual[2].x);
	EXPECT_EQ(4, actual[2].y);
}

/**
 * @brief Tests visiting keys in an object scope during deserialization.
 *
 * @tparam TArchive The archive type used for serialization.
 * @param skipValues If true, skips value validation after visiting keys.
 */
template <typename TArchive>
void TestVisitKeysInObjectScope(bool skipValues = false)
{
	// Arrange
	TestPointClass testObj[1];
	::BuildFixture(testObj);
	const std::map<typename TArchive::key_type, decltype(testObj->x), std::less<>> expectedValues {
		{ BitSerializer::Convert::To<typename TArchive::key_type>("x"), testObj->x },
		{ BitSerializer::Convert::To<typename TArchive::key_type>("y"), testObj->y }
	};

	using OutputFormat = typename TArchive::preferred_output_type;
	OutputFormat outputData{};
	BitSerializer::SaveObject<TArchive>(testObj, outputData);
	const BitSerializer::SerializationOptions options;
	BitSerializer::SerializationContext context(options);
	typename TArchive::input_archive_type inputArchive(static_cast<const OutputFormat&>(outputData), context);

	// Act / Assert
	auto arrScope = inputArchive.OpenArrayScope(std::size(testObj));
	ASSERT_TRUE(arrScope.IsOpened());
	auto objScope = arrScope.OpenObjectScope(0);
	ASSERT_TRUE(objScope.IsOpened());

	size_t index = 0;
	objScope.VisitKeys([&objScope, &expectedValues, &index, &skipValues](auto&& key)
	{
		using T = std::decay_t<decltype(key)>;
		ASSERT_TRUE(index < expectedValues.size());
		if constexpr (std::is_same_v<T, std::string> || std::is_same_v<T, std::string_view>
			|| std::is_same_v<T, const char*> || std::is_same_v<T, const wchar_t*>)
		{
			auto it = expectedValues.find(key);
			ASSERT_TRUE(it != expectedValues.cend());

			if (!skipValues)
			{
				decltype(testObj->x) actualValue{};
				objScope.SerializeValue(key, actualValue);
				EXPECT_EQ(it->second, actualValue);
			}
		}
		++index;
	});
	EXPECT_EQ(expectedValues.size(), index);
}

/**
 * @brief Tests saving and loading maps with an empty key.
 *
 * @tparam TArchive The archive type used for serialization.
 */
template <typename TArchive>
void TestSerializeMapWithEmptyKey()
{
	using TKey = typename TArchive::key_type;
	const std::map<TKey, int> expectedMap{
		{ TKey{}, 1 },
		{ BitSerializer::Convert::To<TKey>("a"), 2 }
	};

	typename TArchive::preferred_output_type outputArchive{};
	BitSerializer::SaveObject<TArchive>(expectedMap, outputArchive);

	std::map<TKey, int> actualMap;
	actualMap.emplace(TKey{}, 99);
	BitSerializer::LoadObject<TArchive>(actualMap, outputArchive);

	GTestExpectEq(expectedMap, actualMap);

	const std::map<TKey, std::map<TKey, int>> expectedNestedMap{
		{ BitSerializer::Convert::To<TKey>("outer"), { { TKey{}, 3 } } }
	};

	typename TArchive::preferred_output_type nestedOutputArchive{};
	BitSerializer::SaveObject<TArchive>(expectedNestedMap, nestedOutputArchive);

	std::map<TKey, std::map<TKey, int>> actualNestedMap;
	BitSerializer::LoadObject<TArchive>(actualNestedMap, nestedOutputArchive);

	GTestExpectEq(expectedNestedMap, actualNestedMap);
}

// NOLINTEND(bugprone-unchecked-optional-access)
