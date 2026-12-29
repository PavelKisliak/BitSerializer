/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <string_view>
#include <type_traits>
#include "bitserializer/export.h"
#include "bitserializer/serialization_detail/archive_base.h"
#include "bitserializer/serialization_detail/errors_handling.h"
#include "bitserializer/serialization_detail/object_traits.h"


namespace BitSerializer::Csv {
namespace Detail {

/**
 * @brief CSV archive traits.
 */
struct CsvArchiveTraits  // NOLINT(cppcoreguidelines-special-member-functions)
{
	static constexpr ArchiveType archive_type = ArchiveType::Csv;
	using key_type = std::string;
	using supported_key_types = SupportedKeyTypes<key_type, std::string_view>;
	using string_view_type = std::string_view;
	using preferred_output_type = std::string;
	static constexpr char path_separator = '/';
	static constexpr bool is_binary = false;

	static constexpr char allowed_separators[] = { ',', ';', '\t', ' ', '|' };

protected:
	~CsvArchiveTraits() = default;
};

class BITSERIALIZER_API ICsvWriter
{
public:
	virtual ~ICsvWriter() = default;

	virtual void SetEstimatedSize(size_t size) noexcept = 0;

	virtual void WriteValue(std::string_view key, std::nullptr_t) = 0;
	virtual void WriteValue(std::string_view key, bool value) = 0;

	virtual void WriteValue(std::string_view key, uint8_t value) = 0;
	virtual void WriteValue(std::string_view key, uint16_t value) = 0;
	virtual void WriteValue(std::string_view key, uint32_t value) = 0;
	virtual void WriteValue(std::string_view key, uint64_t value) = 0;

	virtual void WriteValue(std::string_view key, int8_t value) = 0;
	virtual void WriteValue(std::string_view key, int16_t value) = 0;
	virtual void WriteValue(std::string_view key, int32_t value) = 0;
	virtual void WriteValue(std::string_view key, int64_t value) = 0;

	virtual void WriteValue(std::string_view key, float value) = 0;
	virtual void WriteValue(std::string_view key, double value) = 0;
	virtual void WriteValue(std::string_view key, long double value) = 0;

	virtual void WriteValue(std::string_view key, const char* value) = 0;	// To avoid conflict with the boolean overload
	virtual void WriteValue(std::string_view key, std::string_view value) = 0;

	/**
	 * @brief Writes an integral value, mapping its type to the matching fixed-size overload
	 * (e.g. `int` -> `int32_t`, `char` -> `int8_t`/`uint8_t`). Needed because some integer
	 * types (`char`, `wchar_t`, `long long` vs `int64_t` on LP64) have no exact overload.
	 */
	template <typename T>
	void WriteValue(std::string_view key, T value)
	{
		static_assert(!std::is_same_v<compatible_fixed_t<T>, void>);
		WriteValue(key, static_cast<compatible_fixed_t<T>>(value));
	}

	virtual void NextLine() = 0;
	[[nodiscard]] virtual size_t GetCurrentIndex() const noexcept = 0;

	/**
	 * @brief Flushes any buffered output to the underlying stream (no-op for in-memory writers).
	 */
	virtual void Flush() {}
};

class BITSERIALIZER_API ICsvReader
{
public:
	virtual ~ICsvReader() = default;

	[[nodiscard]] virtual size_t GetCurrentLine() const noexcept = 0;
	[[nodiscard]] virtual size_t GetCurrentIndex() const noexcept = 0;
	[[nodiscard]] virtual bool IsEnd() const = 0;

	[[nodiscard]] virtual size_t GetHeadersCount() const noexcept = 0;
	[[nodiscard]] virtual bool SeekToHeader(size_t headerIndex, std::string_view& out_header) noexcept = 0;

	virtual bool ReadValue(std::string_view key, std::string_view& out_value) noexcept = 0;
	virtual void ReadValue(std::string_view& out_value) = 0;
	virtual bool ParseNextRow() = 0;
};

/**
 * @brief CSV scope for writing objects (key-value pairs).
 */
class CsvWriteObjectScope final : public CsvArchiveTraits, public ArchiveScope<SerializeMode::Save>
{
public:
	CsvWriteObjectScope(ICsvWriter* csvWriter, SerializationContext& serializationContext) noexcept
		: ArchiveScope<SerializeMode::Save>(serializationContext)
		, mCsvWriter(csvWriter)
	{ }

	template <SerializationResult TResult>
	CsvWriteObjectScope(ScopeUnopened<TResult> unopened, SerializationContext& serializationContext) noexcept
		: ArchiveScope<SerializeMode::Save>(serializationContext, unopened)
		, mCsvWriter(nullptr)
	{ }

	~CsvWriteObjectScope() noexcept(false)
	{
		if (IsOpened())
		{
			try
			{
				mCsvWriter->NextLine();
			}
			catch (...)
			{
				if (!GetContext().IsStackUnwinding())
				{
					throw;
				}
			}
		}
	}

	/**
	 * @brief Gets the current path in CSV.
	 */
	[[nodiscard]] ArchivePath GetPath() const
	{
		ArchivePath path;
		path.AppendIndex(mCsvWriter->GetCurrentIndex());
		return path;
	}

	template <typename TKey, typename T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
	SerializationResult SerializeValue(TKey&& key, T& value)
	{
		mCsvWriter->WriteValue(Convert::ToStringView(key), value);
		return SerializationResult::Value;
	}

	template <typename TKey>
	SerializationResult SerializeValue(TKey&& key, string_view_type& value)
	{
		mCsvWriter->WriteValue(Convert::ToStringView(key), value);
		return SerializationResult::Value;
	}

	template <typename TKey>
	SerializationResult SerializeValue(TKey&& key, std::nullptr_t&)
	{
		mCsvWriter->WriteValue(Convert::ToStringView(key), nullptr);
		return SerializationResult::Value;
	}

private:
	ICsvWriter* mCsvWriter;
};


/**
 * @brief CSV scope for writing arrays (sequential objects).
 */
class CsvWriteArrayScope final : public CsvArchiveTraits, public ArchiveScope<SerializeMode::Save>
{
public:
	CsvWriteArrayScope(ICsvWriter* csvWriter, SerializationContext& serializationContext) noexcept
		: ArchiveScope<SerializeMode::Save>(serializationContext)
		, mCsvWriter(csvWriter)
	{ }

	/**
	 * @brief Gets the current path in CSV.
	 */
	[[nodiscard]] ArchivePath GetPath() const
	{
		ArchivePath path;
		path.AppendIndex(mCsvWriter->GetCurrentIndex());
		return path;
	}

	[[nodiscard]] CsvWriteObjectScope OpenObjectScope(size_t) const noexcept
	{
		return {mCsvWriter, GetContext()};
	}

private:
	ICsvWriter* mCsvWriter;
};


/**
 * @brief CSV root scope for writing data.
 */
class BITSERIALIZER_API CsvWriteRootScope final : public CsvArchiveTraits, public ArchiveScope<SerializeMode::Save>
{
public:
	CsvWriteRootScope(std::string& encodedOutputStr, SerializationContext& serializationContext);
	CsvWriteRootScope(std::ostream& outputStream, SerializationContext& serializationContext);
	~CsvWriteRootScope();

	CsvWriteRootScope(CsvWriteRootScope&&) = delete;
	CsvWriteRootScope& operator=(CsvWriteRootScope&&) = delete;
	CsvWriteRootScope(const CsvWriteRootScope&) = delete;
	CsvWriteRootScope& operator=(const CsvWriteRootScope&) = delete;

	/**
	 * @brief Gets the current path in CSV.
	 */
	[[nodiscard]] static ArchivePath GetPath() noexcept
	{
		return {};
	}

	[[nodiscard]] CsvWriteArrayScope OpenArrayScope(size_t arraySize) const noexcept
	{
		mCsvWriter->SetEstimatedSize(arraySize);
		return {mCsvWriter, GetContext()};
	}

	void Finalize() const { mCsvWriter->Flush(); }

private:
	ICsvWriter* mCsvWriter = nullptr;
};


/**
 * @brief CSV scope for reading objects (key-value pairs).
 */
class CsvReadObjectScope final : public CsvArchiveTraits, public ArchiveScope<SerializeMode::Load>
{
public:
	CsvReadObjectScope(ICsvReader* csvReader, SerializationContext& serializationContext) noexcept
		: ArchiveScope<SerializeMode::Load>(serializationContext)
		, mCsvReader(csvReader)
	{ }

	template <SerializationResult TResult>
	CsvReadObjectScope(ScopeUnopened<TResult> unopened, SerializationContext& serializationContext) noexcept
		: ArchiveScope<SerializeMode::Load>(serializationContext, unopened)
		, mCsvReader(nullptr)
	{ }

	/**
	 * @brief Gets the current path in CSV.
	 */
	[[nodiscard]] ArchivePath GetPath() const
	{
		ArchivePath path;
		path.AppendIndex(mCsvReader->GetCurrentIndex());
		return path;
	}

	/**
	 * @brief Returns the estimated number of items to load (for reserving the size of containers).
	 */
	[[nodiscard]] size_t GetEstimatedSize() const noexcept
	{
		return mCsvReader->GetHeadersCount();
	}

	/**
	 * @brief Enumerates all keys in the current CSV row.
	 *
	 * @tparam TCallback Callback function type.
	 * @param fn Callback to invoke for each key.
	 */
	template <typename TCallback>
	void VisitKeys(TCallback&& fn)
	{
		size_t headerIndex = 0;
		std::string_view key;
		while (mCsvReader->SeekToHeader(headerIndex, key))
		{
			fn(key);
			++headerIndex;
		}
	}

	template <typename TKey, typename T, std::enable_if_t<std::is_fundamental_v<T>, int> = 0>
	SerializationResult SerializeValue(TKey&& key, T& value)
	{
		if (std::string_view strValue; mCsvReader->ReadValue(key, strValue))
		{
			if (strValue.empty())
			{
				// Empty string is treated as Null
				if constexpr (std::is_null_pointer_v<T>) {
					return SerializationResult::Value;
				}
				else {
					return SerializationResult::Absent;
				}
			}

			try
			{
				value = Convert::To<T>(strValue);
				return SerializationResult::Value;
			}
			catch (const std::out_of_range&)
			{
				if (GetOptions().overflowNumberPolicy == OverflowNumberPolicy::ThrowError)
				{
					std::string errMsg = "The size of target field '";
					errMsg.append(key);
					errMsg.append("' is insufficient to deserialize number: ");
					errMsg.append(strValue);
					errMsg.append(", line: ");
					errMsg.append(Convert::ToString(mCsvReader->GetCurrentLine()));
					throw SerializationException(SerializationErrorCode::Overflow, errMsg);
				}
				return SerializationResult::Overflow;
			}
			catch (...)
			{
				if (GetOptions().mismatchedTypesPolicy == MismatchedTypesPolicy::ThrowError)
				{
					std::string errMsg = "Failed to deserialize field '";
					errMsg.append(key);
					errMsg.append("' - type mismatch. Value: ");
					errMsg.append(strValue);
					errMsg.append(", line: ");
					errMsg.append(Convert::ToString(mCsvReader->GetCurrentLine()));
					throw SerializationException(SerializationErrorCode::MismatchedTypes, errMsg);
				}
				return SerializationResult::Mismatch;
			}
		}
		return SerializationResult::Absent;
	}

	template <typename TKey>
	SerializationResult SerializeValue(TKey&& key, string_view_type& value)
	{
		return mCsvReader->ReadValue(key, value)
			? SerializationResult::Value
			: SerializationResult::Absent;
	}

	template <typename TKey>
	SerializationResult SerializeValue(TKey&& key, std::nullptr_t&)
	{
		if (std::string_view strValue; mCsvReader->ReadValue(key, strValue))
		{
			if (strValue.empty())
			{
				return SerializationResult::Value;
			}
			if (GetOptions().mismatchedTypesPolicy == MismatchedTypesPolicy::ThrowError)
			{
				std::string errMsg = "Failed to deserialize field '";
				errMsg.append(key);
				errMsg.append("' - type mismatch. Value: ");
				errMsg.append(strValue);
				errMsg.append(", line: ");
				errMsg.append(Convert::ToString(mCsvReader->GetCurrentLine()));
				throw SerializationException(SerializationErrorCode::MismatchedTypes, errMsg);
			}
			return SerializationResult::Mismatch;
		}
		return SerializationResult::Absent;
	}

private:
	ICsvReader* mCsvReader;
};


/**
 * @brief CSV scope for reading arrays (sequential objects).
 */
class CsvReadArrayScope final : public CsvArchiveTraits, public ArchiveScope<SerializeMode::Load>
{
public:
	CsvReadArrayScope(ICsvReader* csvReader, SerializationContext& serializationContext) noexcept
		: ArchiveScope<SerializeMode::Load>(serializationContext)
		, mCsvReader(csvReader)
	{ }

	/**
	 * @brief Gets the current path in CSV.
	 */
	[[nodiscard]] ArchivePath GetPath() const
	{
		ArchivePath path;
		path.AppendIndex(mCsvReader->GetCurrentIndex());
		return path;
	}

	/**
	 * @brief Returns the estimated number of items to load (for reserving the size of containers).
	 */
	[[nodiscard]] static constexpr size_t GetEstimatedSize() noexcept
	{
		return 0;
	}

	/**
	 * @brief Returns `true` when there are no more values to load.
	 */
	[[nodiscard]] bool IsEnd() const
	{
		return mCsvReader->IsEnd();
	}

	[[nodiscard]] CsvReadObjectScope OpenObjectScope(size_t)
	{
		if (mCsvReader->ParseNextRow())
		{
			return {mCsvReader, GetContext()};
		}
		return {ScopeUnopened<SerializationResult::Absent>{}, GetContext()};
	}

private:
	ICsvReader* mCsvReader;
};


/**
 * @brief CSV root scope for reading data.
 */
class BITSERIALIZER_API CsvReadRootScope final : public CsvArchiveTraits, public ArchiveScope<SerializeMode::Load>
{
public:
	CsvReadRootScope(std::string_view encodedInputStr, SerializationContext& serializationContext);
	CsvReadRootScope(std::istream& encodedInputStream, SerializationContext& serializationContext);
	~CsvReadRootScope();

	CsvReadRootScope(CsvReadRootScope&&) = delete;
	CsvReadRootScope& operator=(CsvReadRootScope&&) = delete;
	CsvReadRootScope(const CsvReadRootScope&) = delete;
	CsvReadRootScope& operator=(const CsvReadRootScope&) = delete;

	/**
	 * @brief Gets the current path in CSV.
	 */
	[[nodiscard]] static ArchivePath GetPath() noexcept
	{
		return {};
	}

	[[nodiscard]] CsvReadArrayScope OpenArrayScope(size_t) noexcept
	{
		return {mCsvReader, GetContext()};
	}

	void Finalize() const noexcept { /* Not required */ }

private:
	ICsvReader* mCsvReader = nullptr;
};

}

/**
 * @brief CSV archive.
 *
 * Supports load/save from:
 *  `std::string`: UTF-8
 *  `std::istream` and `std::ostream`: UTF-8, UTF-16LE, UTF-16BE, UTF-32LE, UTF-32BE
 */
using CsvArchive = ArchiveBase<
	Detail::CsvArchiveTraits,
	Detail::CsvReadRootScope,
	Detail::CsvWriteRootScope>;

}
