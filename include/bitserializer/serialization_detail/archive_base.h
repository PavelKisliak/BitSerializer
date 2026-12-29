/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <cstdint>
#include <tuple>
#include "bitserializer/archive_path.h"
#include "bitserializer/serialization_detail/serialization_context.h"
#include "bitserializer/conversion_detail/convert_enum.h"

namespace BitSerializer
{
	/**
	 * @brief Defines the current serialization mode: loading or saving.
	 */
	enum class SerializeMode
	{
		Save,
		Load
	};

	/**
	 * @brief Enumeration of all supported archive types.
	 */
	enum class ArchiveType
	{
		Json,
		Jsonc,
		Xml,
		Yaml,
		Csv,
		MsgPack
	};

	BITSERIALIZER_REGISTER_ENUM(ArchiveType, {
		{ ArchiveType::Json, "Json" },
		{ ArchiveType::Jsonc, "Jsonc" },
		{ ArchiveType::Xml, "Xml" },
		{ ArchiveType::Yaml, "Yaml" },
		{ ArchiveType::Csv, "Csv" },
		{ ArchiveType::MsgPack, "MsgPack" }
	})

	/**
	 * @brief List of supported key types for an archive.
	 */
	template <class ...KeyTypes>
	using SupportedKeyTypes = std::tuple<KeyTypes...>;

	/**
	 * @brief Result of loading or saving a value through an archive.
	 *
	 * `Absent` - the key/element does not exist on load, or the value was intentionally omitted on save.
	 * `Null` - the key/element exists with a null value on load.
	 * `Value` - the value was loaded or saved successfully.
	 * `Mismatch` - a present value has an incompatible type or cannot be represented by the target type.
	 * `MismatchedTypesPolicy::Skip` leaves the target unchanged and returns this status.
	 * `Overflow` - a present number is outside the target range or too long.
	 * `OverflowNumberPolicy::Skip` leaves the target unchanged and returns this status.
	 *
	 * Error statuses (`Mismatch`, `Overflow`) are declared last and kept contiguous
	 * so `IsError()` can classify them with a single range check.
	 */
	enum class SerializationResult : uint8_t
	{
		Absent,
		Null,
		Value,
		Mismatch,
		Overflow
	};

	/**
	 * @brief Determines whether a serialization result means that a value was loaded or saved.
	 */
	[[nodiscard]] constexpr bool IsLoaded(SerializationResult result) noexcept
	{
		return result == SerializationResult::Value;
	}

	/**
	 * @brief Determines whether a serialization result represents a type mismatch or number overflow.
	 */
	[[nodiscard]] constexpr bool IsError(SerializationResult result) noexcept
	{
		return result >= SerializationResult::Mismatch;
	}

	/**
	 * @brief Tag for constructing an archive scope in the "not opened" state.
	 *
	 * Archive scopes are returned by value from `Open*Scope()` methods even when the underlying
	 * value cannot be opened (e.g. a type mismatch). In that case the returned scope uses this tag
	 * and carries the serialization result describing why it wasn't opened;
	 * it is considered not opened (`IsOpened() == false`).
	 *
	 * `SerializationResult::Value` is rejected at compile time.
	 *
	 * @tparam TResult Serialization status describing why the scope was not opened.
	 */
	template <SerializationResult TResult = SerializationResult::Absent>
	struct ScopeUnopened
	{
		static_assert(TResult != SerializationResult::Value,
			"BitSerializer. ScopeUnopened cannot carry the Value status.");

		static constexpr SerializationResult result = TResult;

		constexpr explicit ScopeUnopened() noexcept = default;
	};

	/**
	 * @brief Base class for implementing low-level archive structures such a key-value map (object) or sequence (array).
	 *
	 * The implementation must have a specific set of serialization methods that depend on the structure of the format.
	 * For example, JSON may have object and array scopes with different allowed operations.
	 *
	 * Every scope is either opened or not. A not-opened scope is a valid object that performs no
	 * operation on destruction and is contextually convertible to `false`.
	 */
	template <SerializeMode TMode>
	class ArchiveScope
	{
	public:
		explicit ArchiveScope(SerializationContext& serializationContext) noexcept
			: mSerializationContext(serializationContext)
		{
		}

		template <SerializationResult TResult>
		ArchiveScope(SerializationContext& serializationContext, ScopeUnopened<TResult>) noexcept
			: mSerializationContext(serializationContext)
			, mResult(TResult)
			, mIsOpened(false)
		{
		}

		ArchiveScope(const ArchiveScope&) = delete;
		ArchiveScope& operator=(const ArchiveScope&) = delete;
		ArchiveScope& operator=(ArchiveScope&&) noexcept = default;

		static constexpr SerializeMode GetMode() noexcept { return TMode; }
		static constexpr bool IsSaving() noexcept { return TMode == SerializeMode::Save; }
		static constexpr bool IsLoading() noexcept { return TMode == SerializeMode::Load; }

		/**
		 * @brief Determines whether this scope was successfully opened.
		 */
		[[nodiscard]] bool IsOpened() const noexcept { return mIsOpened; }

		/**
		 * @brief Determines whether this scope was successfully opened (contextual boolean conversion).
		 */
		explicit operator bool() const noexcept { return mIsOpened; }

		/**
		 * @brief Returns the result of opening this scope.
		 *
		 * An opened scope always has `SerializationResult::Value`; an unopened scope carries
		 * `Absent`, `Null`, `Mismatch` or `Overflow`.
		 */
		[[nodiscard]] SerializationResult GetResult() const noexcept { return mResult; }

		/**
		 * @brief Returns the estimated number of elements to load (for reserving the size of containers).
		 *
		 * The default implementation returns `0`, which means that the size is unknown.
		 */
		[[nodiscard]] size_t GetEstimatedSize() const noexcept { return 0; }

		[[nodiscard]] SerializationContext& GetContext() const noexcept { return mSerializationContext; }
		[[nodiscard]] const SerializationOptions& GetOptions() const noexcept { return mSerializationContext.GetOptions(); }

	protected:
		~ArchiveScope() = default;
		ArchiveScope(ArchiveScope&&) noexcept = default;

	private:
		SerializationContext& mSerializationContext;
		SerializationResult mResult = SerializationResult::Value;
		bool mIsOpened = true;
	};

	/**
	 * @brief Base class for archive implementations.
	 *
	 * @tparam TArchiveTraits Traits class defining archive-specific settings.
	 * @tparam TInputArchive Implementation of input archive.
	 * @tparam TOutputArchive Implementation of output archive.
	 */
	template <typename TArchiveTraits, class TInputArchive, class TOutputArchive>
	class ArchiveBase : public TArchiveTraits
	{
	public:
		using input_archive_type = TInputArchive;
		using output_archive_type = TOutputArchive;
	};

	/**
	 * @brief Wrapper that holds a reference to a base class object.
	 *
	 * Used to simplify the serialization of base objects.
	 *
	 * @tparam TBase Base class type.
	 */
	template<class TBase>
	struct BaseObject
	{
		/**
		 * @brief Constructs the wrapper with a reference to a derived object.
		 *
		 * @tparam TDerived Derived class type.
		 * @param[in] inObject Reference to the derived object.
		 */
		template <typename TDerived>
		explicit BaseObject(TDerived& inObject) noexcept
			: object(inObject)
		{
			static_assert(std::is_base_of_v<TBase, TDerived>,
				"BitSerializer. The template parameter 'TBase' should be a base type of passed object.");
		}

		TBase& object;
	};

	/**
	 * @brief Opaque wrapper for payload passthrough.
	 * @tparam T          Underlying storage type (e.g. std::string, std::vector<uint8_t>)
	 * @tparam TFormat    Archive format type for compile-time safety & compatibility checks
	 */
	template <typename T, ArchiveType TFormat>
	class RawPayload
	{
	public:
		using value_type = T;
		static constexpr ArchiveType format = TFormat;

		RawPayload() = default;
		explicit RawPayload(T&& data) noexcept(std::is_nothrow_move_constructible_v<T>) : mData(std::move(data)) { }
		explicit RawPayload(const T& data) : mData(data) {}

		[[nodiscard]] const T& Get() const noexcept { return mData; }
		[[nodiscard]] T& Get() noexcept { return mData; }

		RawPayload(const RawPayload&) = default;
		RawPayload(RawPayload&&) noexcept(std::is_nothrow_move_constructible_v<T>) = default;
		RawPayload& operator=(const RawPayload&) = default;
		RawPayload& operator=(RawPayload&&) noexcept(std::is_nothrow_move_assignable_v<T>) = default;
		~RawPayload() = default;

	private:
		T mData;
	};


	namespace Detail
	{
		/**
		 * @brief Converts a value from one type to another based on specified policies.
		 *
		 * @tparam TSource Source type.
		 * @tparam TTarget Target type.
		 * @param[in] sourceValue Value to convert.
		 * @param[out] targetValue Converted value will be stored here.
		 * @param[in] mismatchedTypesPolicy Policy for handling mismatched types.
		 * @param[in] overflowNumberPolicy Policy for handling numeric overflows.
		 * @return `SerializationResult::Value` if conversion succeeded, `SerializationResult::Mismatch`
		 *         or `SerializationResult::Overflow` when the policy is `Skip`.
		 * @throws SerializationException Depending on policy.
		 */
		template <typename TSource, typename TTarget>
		[[nodiscard]] SerializationResult ConvertByPolicy(TSource&& sourceValue, TTarget& targetValue, MismatchedTypesPolicy mismatchedTypesPolicy, OverflowNumberPolicy overflowNumberPolicy)
		{
			if constexpr (!Convert::IsConvertible<TSource, TTarget>())
			{
				if (mismatchedTypesPolicy == MismatchedTypesPolicy::ThrowError)
				{
					throw SerializationException(SerializationErrorCode::MismatchedTypes,
						"The target field type does not match the value being loaded");
				}
				return SerializationResult::Mismatch;
			}
			else
			{
				try
				{
					targetValue = Convert::To<TTarget>(std::forward<TSource>(sourceValue));
					return SerializationResult::Value;
				}
				catch (const std::invalid_argument&)
				{
					if (mismatchedTypesPolicy == MismatchedTypesPolicy::ThrowError)
					{
						if constexpr (std::is_enum_v<TSource>)
						{
							if (Convert::Detail::EnumRegistry<TSource>::IsRegistered())
							{
								throw SerializationException(SerializationErrorCode::UnregisteredEnum,
									"Enum value (" + Convert::ToString(static_cast<std::underlying_type_t<TSource>>(sourceValue)) + ") is invalid or not registered");
							}
							throw SerializationException(SerializationErrorCode::UnregisteredEnum);
						}
						else
						{
							throw SerializationException(SerializationErrorCode::MismatchedTypes,
								"The target field type does not match the value being loaded");
						}
					}
				}
				catch (const std::out_of_range&)
				{
					if (overflowNumberPolicy == OverflowNumberPolicy::ThrowError)
					{
						throw SerializationException(SerializationErrorCode::Overflow,
							"The target field range is insufficient for the value being loaded");
					}
					return SerializationResult::Overflow;
				}
				catch (const SerializationException&) {
					throw;
				}
				catch (...) {
					throw SerializationException(SerializationErrorCode::ParsingError, "Unknown error while converting value");
				}
				return SerializationResult::Mismatch;
			}
		}
	}
}
