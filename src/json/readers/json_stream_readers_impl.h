/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once

#include "json_stream_readers.h"
#include "json_reader_common.h"
#include <charconv>
#include <climits>
#if BITSERIALIZER_HAS_FLOAT_FROM_CHARS == 0
#include "bitserializer/conversion_detail/convert_compatibility.h"
#endif

namespace BitSerializer::Json::Detail
{
	/**
	 * @brief Skips a comment starting at `data[index] == '/'`.
	 *
	 * Returns `true` when a comment was consumed, `false` when the slash does not
	 * start a comment (a lone `/`). May grow the stream buffer via `PeekChars`.
	 * Kept out of the hot scanning loop via `BITSERIALIZER_NOINLINE`.
	 */
	[[maybe_unused]] static BITSERIALIZER_NOINLINE bool SkipComment(Convert::Utf::EncodedStreamReader<char>& encodedStreamReader, std::string_view& data, size_t& index, size_t& lineNumber)
	{
		// Ensure the next character is available
		if (index + 1 == data.size()) {
			data = encodedStreamReader.PeekChars(index + 64);
			if (index + 1 == data.size()) {
				return false; // A lone '/' at the end of input is not a comment
			}
		}

		if (data[index + 1] == '/')
		{
			// Line comment: skip up to (but not including) the new-line character
			index += 2;
			while (true)
			{
				const size_t newLine = BitSerializer::Simd::FindFirstOf<'\n'>(data, index);
				if (newLine != std::string_view::npos)
				{
					index = newLine;
					return true;
				}
				const size_t oldSize = data.size();
				data = encodedStreamReader.PeekChars(oldSize + 64);
				if (data.size() == oldSize)
				{
					index = oldSize; // A line comment may end at the end of the input
					return true;
				}
				index = oldSize;
			}
		}
		if (data[index + 1] == '*')
		{
			// Block comment: skip up to and including the closing "*/"
			index += 2;
			while (true)
			{
				const size_t stop = BitSerializer::Simd::FindFirstOf<'*', '\n'>(data, index);
				if (stop == std::string_view::npos)
				{
					// No '*' or new-line in the buffered window - read more data
					const size_t oldSize = data.size();
					data = encodedStreamReader.PeekChars(oldSize + 64);
					if (data.size() == oldSize)
					{
						index = data.size();
						break; // No more data available
					}
					index = oldSize;
					continue;
				}
				if (data[stop] == '\n')
				{
					++lineNumber;
					index = stop + 1;
					continue;
				}
				// `stop` points at '*' - it closes the comment only when followed by '/'
				if (stop + 1 < data.size())
				{
					if (data[stop + 1] == '/')
					{
						index = stop + 2;
						return true;
					}
					index = stop + 1;
					continue;
				}
				// The '*' is the last buffered character - need the next one
				const size_t oldSize = data.size();
				data = encodedStreamReader.PeekChars(oldSize + 64);
				if (data.size() == oldSize)
				{
					index = data.size();
					break; // No more data available
				}
				index = stop; // Re-check the same '*' with the new data
			}
			if (index) {
				encodedStreamReader.SkipChars(index);
			}
			throw ParsingException("Unterminated block comment", lineNumber, encodedStreamReader.GetPosition());
		}
		return false; // Not a comment
	}

	/**
	 * @brief Checks whether a comma at the current position is a trailing one,
	 * i.e. the next non-whitespace character (after optional comments) is the
	 * expected closing bracket.
	 *
	 * Non-mutating: doesn't consume anything, so a normal separator comma remains
	 * in place for `ReadValueSeparator()`. Only instantiated for the
	 * `TrailingCommas` feature.
	 */
	template <ArchiveType TFormat>
	BITSERIALIZER_FORCEINLINE bool IsTrailingCommaBefore(Convert::Utf::EncodedStreamReader<char>& encodedStreamReader, char expectedClosing)
	{
		constexpr bool AllowComments = HasFeature(GetFormatFeatures(TFormat), JsonFeatures::Comments);
		std::string_view data;
		size_t index = 1; // Skip the comma at the current position
		while (true)
		{
			if (index >= data.size())
			{
				data = encodedStreamReader.PeekChars(index + 64);
				if (index >= data.size()) {
					return false; // No more data available after the comma
				}
			}
			const char ch = data[index];
			if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
				++index;
				continue;
			}
			if constexpr (AllowComments)
			{
				if (ch == '/')
				{
					size_t commentLine = 0;
					if (SkipComment(encodedStreamReader, data, index, commentLine)) {
						continue;
					}
					return false; // A lone '/' is not a comment
				}
			}
			return ch == expectedClosing;
		}
	}

	template <ArchiveType TFormat>
	BITSERIALIZER_FORCEINLINE char SkipWhitespaceAndPeek(Convert::Utf::EncodedStreamReader<char>& encodedStreamReader, size_t& lineNumber)
	{
		constexpr bool AllowComments = HasFeature(GetFormatFeatures(TFormat), JsonFeatures::Comments);
		std::string_view data;
		size_t index = 0;
		char result;
		while (true)
		{
			if (index == data.size())
			{
				data = encodedStreamReader.PeekChars(index + 64);
				// No more data to read
				if (index == data.size())
				{
					result = 0;
					break;
				}
			}

			const char ch = data[index];
			if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
				lineNumber += static_cast<size_t>(ch == '\n');
				++index;
				continue;
			}
			if constexpr (AllowComments)
			{
				if (ch == '/')
				{
					if (SkipComment(encodedStreamReader, data, index, lineNumber)) {
						continue;
					}
					result = '/';
					break; // A lone '/' is not a comment
				}
			}

			result = ch;
			break;
		}

		if (index) {
			encodedStreamReader.SkipChars(index);
		}
		return result;
	}

	//-----------------------------------------------------------------------------
	// JsonStreamReader implementation
	//-----------------------------------------------------------------------------
	template <ArchiveType TFormat>
	JsonStreamReader<TFormat>::JsonStreamReader(std::istream& inputStream)
		: mEncodedStreamReader(inputStream)
		, mCurrentKeyBuffer(&mKeyBuffers.GetFirstBuffer())
	{
	}

	template <ArchiveType TFormat>
	void JsonStreamReader<TFormat>::SetPosition(size_t pos)
	{
		try
		{
			mEncodedStreamReader.SetPosition(pos);
		}
		catch (const std::out_of_range&)
		{
			throw std::invalid_argument("Internal error: position is out of range of input data");
		}
	}

	template <ArchiveType TFormat>
	void JsonStreamReader<TFormat>::VerifyEnd()
	{
		SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
		if (!mEncodedStreamReader.IsEnd())
		{
			// With the Skip error policy, a truncated UTF sequence at the end of the stream
			// is replaced by the error mark and reported as trailing content after the root value.
			throw ParsingException("Unexpected trailing characters after the root value", mLineNumber, GetPosition());
		}
	}

	template <ArchiveType TFormat>
	ValueType JsonStreamReader<TFormat>::ReadValueTypeImpl()
	{
		return ReadValueTypeImpl(SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber));
	}

	template <ArchiveType TFormat>
	ValueType JsonStreamReader<TFormat>::ReadValueTypeImpl(char ch)
	{
		switch (ch)
		{
		case '{':
			return ValueType::Object;
		case '[':
			return ValueType::Array;
		case '"':
			return ValueType::String;
		case 'n':
			return ValueType::Null;
		case 't':
		case 'f':
			return ValueType::Boolean;
		case '\0':
			throw ParsingException("No more values to read", mLineNumber, GetPosition());
		default:
			// Detect number type
			const bool isSigned = ch == '-';
			std::string_view inputData = mEncodedStreamReader.PeekChars(MaxNumberLength);
			size_t pos = 0;
			if (isSigned)
			{
				++pos;
				if (inputData.size() == 1)
				{
					throw ParsingException("Unexpected end of input archive", mLineNumber, mEncodedStreamReader.GetPosition());
				}
				ch = inputData[pos];
			}
			if (ch >= '0' && ch <= '9')
			{
				// Find first non digit
				const size_t size = inputData.size();
				for (size_t i = pos + 1; i < size; ++i)
				{
					ch = inputData[i];
					if (ch < '0' || ch > '9')
					{
						if (ch == '.' || ch == 'e' || ch == 'E')
						{
							return ValueType::Float;
						}
						break;
					}
				}
				return isSigned ? ValueType::SignedInteger : ValueType::UnsignedInteger;
			}
			throw ParsingException("Invalid sequence", mLineNumber, mEncodedStreamReader.GetPosition());
		}
	}

	template <ArchiveType TFormat>
	bool JsonStreamReader<TFormat>::ReadStringImpl(std::string& outValue)
	{
		char ch = SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
		if (ch == 0) {
			throw ParsingException("No more values to read", mLineNumber, GetPosition());
		}
		if (ch != '"') {
			return false;
		}
		const auto toByteOffset = [this](size_t decodedOffset) noexcept
		{
			return mEncodedStreamReader.GetRawPositionForDecodedOffset(decodedOffset);
		};

		size_t pos = 1; // Skip opening quote
		const size_t start = pos;

		size_t workWindowSize = 64;
		std::string_view inputData = mEncodedStreamReader.PeekChars(workWindowSize);

		while (true)
		{
			const size_t firstEscape = BitSerializer::Simd::FindFirstOfOrLessThan<0x20, '"', '\\'>(inputData, pos);
			if (firstEscape != std::string_view::npos)
			{
				if (inputData[firstEscape] != '"' && inputData[firstEscape] != '\\') {
					throw ParsingException("Unescaped control character in string literal", mLineNumber, toByteOffset(firstEscape));
				}
				// Fast path: string without escape sequences
				if (inputData[firstEscape] == '"')
				{
					outValue.assign(inputData.data() + start, firstEscape - start);
					mEncodedStreamReader.SkipChars(firstEscape + 1);
					return true;
				}
				pos = firstEscape;
				break;
			}

			// Read more data (forces the raw buffer to grow by at least one chunk if the stream has more data)
			std::string_view data = mEncodedStreamReader.PeekChars(inputData.size() + 1);
			if (data.size() == inputData.size())
			{
				// No more data
				throw ParsingException("Unterminated string literal", mLineNumber, toByteOffset(inputData.size()));
			}
			pos = inputData.size();
			inputData = data;
		}

		// Slow path: string contains escape sequences - copy runs between escapes
		outValue.clear();

		const auto readMoreData = [&]()
		{
			// Read more data (forces the raw buffer to grow by at least one chunk if the stream has more data)
			const size_t oldSize = inputData.size();
			const std::string_view data = mEncodedStreamReader.PeekChars(oldSize + 1);
			if (data.size() == oldSize) {
				return false; // No more data available
			}
			inputData = data;
			return true;
		};

		// Ensures that `count` characters are available starting at `pos`, reading more data from the stream if needed
		const auto ensureAvailable = [&](size_t count)
		{
			while (pos + count > inputData.size())
			{
				if (!readMoreData()) {
					return false;
				}
			}
			return true;
		};

		size_t segmentStart = start;
		while (true)
		{
			if (pos > segmentStart)
			{
				const size_t runLength = pos - segmentStart;
				if (runLength >= 4) {
					outValue.append(inputData.data() + segmentStart, runLength);
				}
				else {
					for (size_t i = segmentStart; i < pos; ++i) {
						outValue.push_back(inputData[i]);
					}
				}
			}

			ch = inputData[pos];
			if (ch == '"')
			{
				++pos;
				mEncodedStreamReader.SkipChars(pos);
				return true;
			}

			assert(ch == '\\');
			do
			{
				++pos;
				if (!ensureAvailable(1)) {
					throw ParsingException("Unexpected end of input in string escape sequence", mLineNumber, toByteOffset(pos));
				}

				const char esc = inputData[pos];
				++pos;
				switch (esc)
				{
				case '"':  outValue += '"';  break;
				case '\\': outValue += '\\'; break;
				case '/':  outValue += '/';  break;
				case 'b':  outValue += '\b'; break;
				case 'f':  outValue += '\f'; break;
				case 'n':  outValue += '\n'; break;
				case 'r':  outValue += '\r'; break;
				case 't':  outValue += '\t'; break;
				case 'u':
				{
					if (!ensureAvailable(4)) {
						throw ParsingException("Unexpected end of input in string escape sequence", mLineNumber, toByteOffset(pos - 1));
					}

					const uint16_t codepoint = ParseHex4(inputData, pos, mLineNumber, toByteOffset);
					if (Convert::Utf::UnicodeTraits::IsHighSurrogate(codepoint))
					{
						// High surrogate: expect \uXXXX low surrogate immediately after
						if (!ensureAvailable(10)) {
							throw ParsingException("Incomplete surrogate pair", mLineNumber, toByteOffset(pos));
						}
						if (inputData[pos + 4] != '\\' || inputData[pos + 5] != 'u') {
							throw ParsingException("Incomplete surrogate pair", mLineNumber, toByteOffset(pos));
						}
						const uint16_t lowSurrogate = ParseHex4(inputData, pos + 6, mLineNumber, toByteOffset);
						if (!Convert::Utf::UnicodeTraits::IsLowSurrogate(lowSurrogate)) {
							throw ParsingException("Invalid low surrogate", mLineNumber, toByteOffset(pos + 6));
						}
						const uint32_t fullCp = 0x10000 + ((codepoint - Convert::Utf::UnicodeTraits::HighSurrogatesStart) << 10)
							+ (lowSurrogate - Convert::Utf::UnicodeTraits::LowSurrogatesStart);
						AppendUtf8Codepoint(outValue, fullCp);
						pos += 10; // Skip \uXXXX\uYYYY
					}
					else if (Convert::Utf::UnicodeTraits::IsLowSurrogate(codepoint))
					{
						// Lone low surrogate without preceding high surrogate
						throw ParsingException("Invalid surrogate pair", mLineNumber, toByteOffset(pos));
					}
					else
					{
						// BMP codepoint: 1-3 bytes UTF-8
						AppendUtf8Codepoint(outValue, codepoint);
						pos += 4;
					}
					break;
				}
				default:
					throw ParsingException("Invalid escape sequence", mLineNumber, toByteOffset(pos - 1));
				}

				segmentStart = pos;
				if (!ensureAvailable(1)) {
					throw ParsingException("Unterminated string literal", mLineNumber, toByteOffset(pos));
				}
			} while (inputData[pos] == '\\');

			if (inputData[pos] == '"')
			{
				++pos;
				mEncodedStreamReader.SkipChars(pos);
				return true;
			}

			while (true)
			{
				const size_t next = BitSerializer::Simd::FindFirstOfOrLessThan<0x20, '"', '\\'>(inputData, pos);
				if (next != std::string_view::npos)
				{
					if (inputData[next] != '"' && inputData[next] != '\\') {
						throw ParsingException("Unescaped control character in string literal", mLineNumber, toByteOffset(next));
					}
					pos = next;
					break;
				}

				const size_t oldSize = inputData.size();
				if (!readMoreData()) {
					throw ParsingException("Unterminated string literal", mLineNumber, toByteOffset(oldSize));
				}
				pos = oldSize;
			}
		}
	}

	template <ArchiveType TFormat>
	template <typename T>
	SerializationResult JsonStreamReader<TFormat>::ReadNumberImpl(T& outValue)
	{
		const char firstChar = SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
		if (!firstChar)
		{
			throw ParsingException("No more values to read", mLineNumber, GetPosition());
		}

		// Strict validation of the current token, used only on the slow paths (mismatch/overflow).
		const auto scanCurrentNumber = [this](JsonNumberInfo& numberInfo) -> JsonNumberScanResult
		{
			std::string_view data = mEncodedStreamReader.PeekChars(MaxNumberLength);
			while (true)
			{
				const JsonNumberScanResult result = ScanJsonNumber(data, false, numberInfo);
				if (result != JsonNumberScanResult::NeedMore)
				{
					return result;
				}
				const std::string_view moreData = mEncodedStreamReader.PeekChars(data.size() + 1);
				if (moreData.size() == data.size())
				{
					return ScanJsonNumber(data, true, numberInfo);
				}
				data = moreData;
			}
		};

#if (BITSERIALIZER_HAS_FLOAT_FROM_CHARS == 0)
		if constexpr (std::is_floating_point_v<T>
#if BITSERIALIZER_HAS_FAST_FLOAT
			&& !std::is_same_v<T, float> && !std::is_same_v<T, double>
#endif
			)
		{
			// Any non-numeric value is a type mismatch, not a malformed number.
			// A leading '+' is still treated as a malformed number (JSON does not allow it).
			if (!IsJsonDigit(firstChar) && firstChar != '-' && firstChar != '+')
			{
				return HandleMismatchedValue(firstChar);
			}

			JsonNumberInfo numberInfo;
			if (scanCurrentNumber(numberInfo) != JsonNumberScanResult::Valid)
			{
				throw ParsingException("Invalid JSON number", mLineNumber, mEncodedStreamReader.GetRawPositionForDecodedOffset(numberInfo.errorOffset));
			}

			if (numberInfo.length >= MaxNumberLength)
			{
				return SerializationResult::Overflow;
			}

			// Copy to temporary buffer for prepare null-terminated c-string
			const std::string_view data = mEncodedStreamReader.PeekChars(numberInfo.length);
			char buf[MaxNumberLength + MB_LEN_MAX];
			std::memcpy(buf, data.data(), numberInfo.length);
			buf[numberInfo.length] = '\0';

			const Convert::Detail::NormalizedNumber normalized = Convert::Detail::NormalizeDecimalPoint(
				buf, numberInfo.length, sizeof(buf));

			errno = 0;
			char* endPos = nullptr;
			const T result = Convert::Detail::ParseFloat<T>(normalized.data, &endPos);
			if (errno == ERANGE)
			{
				return SerializationResult::Overflow;
			}
			if (endPos != normalized.data + normalized.size)
			{
				throw ParsingException("Invalid JSON number", mLineNumber, mEncodedStreamReader.GetRawPositionForDecodedOffset(static_cast<size_t>(endPos - normalized.data)));
			}
			mEncodedStreamReader.SkipChars(numberInfo.length);
			outValue = result;
			return SerializationResult::Value;
		}
		else
#endif
		{
			std::string_view data = mEncodedStreamReader.PeekChars(MaxNumberLength);
			T parsedNumber;
			std::from_chars_result rc{};
			while (true)
			{
				rc = Convert::Detail::FromChars(data.data(), data.data() + data.size(), parsedNumber);
				// A successful conversion that consumed the whole window may continue past it.
				if (rc.ec != std::errc() || rc.ptr < data.data() + data.size())
				{
					break;
				}
				const std::string_view moreData = mEncodedStreamReader.PeekChars(data.size() + 1);
				if (moreData.size() == data.size())
				{
					break;
				}
				data = moreData;
			}

			if (rc.ec == std::errc())
			{
				const size_t length = static_cast<size_t>(rc.ptr - data.data());

				if constexpr (std::is_integral_v<T>)
				{
					// Strict JSON integer grammar: no leading zeros. `from_chars` would not consume a
					// non-digit, so a multi-character integer starting with '0' is always a leading zero.
					const size_t digitStart = data[0] == '-' ? 1 : 0;
					if (length > digitStart + 1 && data[digitStart] == '0')
					{
						throw ParsingException("Invalid JSON number", mLineNumber, mEncodedStreamReader.GetRawPositionForDecodedOffset(digitStart + 1));
					}

					// The char after the token must be a terminator; `.`/`e`/`E` mean a float token,
					// which is a type mismatch for an integral target.
					if (length < data.size())
					{
						const char next = data[length];
						if (!IsJsonNumberTerminator(next))
						{
							if (!IsJsonFloatStart(next))
							{
								throw ParsingException("Invalid JSON number", mLineNumber, mEncodedStreamReader.GetRawPositionForDecodedOffset(length));
							}

							JsonNumberInfo numberInfo;
							if (scanCurrentNumber(numberInfo) != JsonNumberScanResult::Valid)
							{
								throw ParsingException("Invalid JSON number", mLineNumber, mEncodedStreamReader.GetRawPositionForDecodedOffset(numberInfo.errorOffset));
							}
							return SerializationResult::Mismatch;
						}
					}
				}
				else
				{
					size_t errorOffset = 0;
					if (!IsValidParsedNumber<true>(data.data(), data.size(), length, errorOffset))
					{
						// Use the scanner for the error position, it is consistent with the `strtod` fallback path.
						JsonNumberInfo numberInfo;
						if (scanCurrentNumber(numberInfo) == JsonNumberScanResult::Invalid)
						{
							errorOffset = numberInfo.errorOffset;
						}
						throw ParsingException("Invalid JSON number", mLineNumber, mEncodedStreamReader.GetRawPositionForDecodedOffset(errorOffset));
					}
				}

				outValue = parsedNumber;
				mEncodedStreamReader.SkipChars(length);
				return SerializationResult::Value;
			}

			// Any non-numeric value is a type mismatch, not a malformed number.
			// A leading '+' is still treated as a malformed number (JSON does not allow it).
			if (!IsJsonDigit(firstChar) && firstChar != '-' && firstChar != '+')
			{
				return HandleMismatchedValue(firstChar);
			}

			// Overflow, or a value that cannot be converted (e.g. a negative value into an unsigned
			// type). Re-scan the token to tell these cases apart and to know how much to skip.
			JsonNumberInfo numberInfo;
			if (scanCurrentNumber(numberInfo) != JsonNumberScanResult::Valid)
			{
				throw ParsingException("Invalid JSON number", mLineNumber, mEncodedStreamReader.GetRawPositionForDecodedOffset(numberInfo.errorOffset));
			}

			if (rc.ec == std::errc::result_out_of_range)
			{
				return SerializationResult::Overflow;
			}

			// A valid JSON number that cannot be represented by the target type is a type mismatch.
			return SerializationResult::Mismatch;
		}
	}

	template <ArchiveType TFormat>
	void JsonStreamReader<TFormat>::SkipValueImpl()
	{
		constexpr bool AllowTrailingCommas = HasFeature(GetFormatFeatures(TFormat), JsonFeatures::TrailingCommas);
		char ch = SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
		if (ch == 0) {
			throw ParsingException("No more values to read", mLineNumber, GetPosition());
		}

		size_t workWindowSize = 64;
		std::string_view inputData = mEncodedStreamReader.PeekChars(workWindowSize);

		// Skip string type
		if (ch == '"')
		{
			size_t pos = 1;
			while (true)
			{
				const size_t firstEscape = BitSerializer::Simd::FindFirstOf<'"', '\\'>(inputData, pos);
				if (firstEscape == std::string_view::npos)
				{
					// No quote or escape in the buffered window: read more data
					std::string_view data = mEncodedStreamReader.PeekChars(inputData.size() + 1);
					if (data.size() == inputData.size()) {
						throw ParsingException("Unterminated string literal", mLineNumber, mEncodedStreamReader.GetRawPositionForDecodedOffset(data.size()));
					}
					// Keep `pos` if it already points past the old window (escaped character in the new data)
					pos = (std::max)(pos, inputData.size());
					inputData = data;
					continue;
				}
				if (inputData[firstEscape] == '"')
				{
					mEncodedStreamReader.SkipChars(firstEscape + 1);
					return; // End of string
				}
				// Skip backslash and the escaped character (hex digits of \uXXXX are scanned as plain chars)
				pos = firstEscape + 2;
			}
		}

		// Skip object type
		if (ch == '{')
		{
			mEncodedStreamReader.SkipChars(1);
			{
				bool needComma = false;
				while (true)
				{
					ch = SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
					if (ch == 0)
					{
						throw ParsingException("Expected ',' or '}' in object", mLineNumber, GetPosition());
					}
					if (ch == '}')
					{
						mEncodedStreamReader.SkipChars(1);
						return;
					}

					if (needComma)
					{
						if (ch != ',') {
							throw ParsingException("Expected ',' or '}' in object", mLineNumber, GetPosition());
						}
						mEncodedStreamReader.SkipChars(1);

						// A trailing comma before the closing brace
						if constexpr (AllowTrailingCommas)
						{
							if (SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber) == '}')
							{
								mEncodedStreamReader.SkipChars(1);
								return;
							}
						}
					}

					SkipValueImpl();

					ch = SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
					if (ch != ':') {
						throw ParsingException("Expected ':' in object", mLineNumber, GetPosition());
					}
					mEncodedStreamReader.SkipChars(1);

					SkipValueImpl();
					needComma = true;
				}
			}
		}

		// Skip array type
		if (ch == '[')
		{
			mEncodedStreamReader.SkipChars(1);
			{
				bool needComma = false;
				while (true)
				{
					ch = SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
					if (ch == 0)
					{
						throw ParsingException("Expected ',' or ']' in array", mLineNumber, GetPosition());
					}
					if (ch == ']')
					{
						mEncodedStreamReader.SkipChars(1);
						return;
					}

					if (needComma)
					{
						if (ch != ',') {
							throw ParsingException("Expected ',' or ']' in array", mLineNumber, GetPosition());
						}
						mEncodedStreamReader.SkipChars(1);

						// A trailing comma before the closing bracket
						if constexpr (AllowTrailingCommas)
						{
							if (SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber) == ']')
							{
								mEncodedStreamReader.SkipChars(1);
								return;
							}
						}
					}

					SkipValueImpl();
					needComma = true;
				}
			}
		}

		// Skip boolean or null types
		if (IsJsonAlpha(ch))
		{
			if (EqualAt(inputData, 0, "true"))
			{
				mEncodedStreamReader.SkipChars(4);
				return;
			}
			if (EqualAt(inputData, 0, "false"))
			{
				mEncodedStreamReader.SkipChars(5);
				return;
			}
			if (EqualAt(inputData, 0, "null"))
			{
				mEncodedStreamReader.SkipChars(4);
				return;
			}
			throw ParsingException("Expected true, false, or null", mLineNumber, mEncodedStreamReader.GetPosition());
		}

		// Skip number (including scientific notation)
		if (IsJsonDigit(ch) || ch == '-')
		{
			size_t pos = 1;
			while (true)
			{
				if (pos >= inputData.size())
				{
					// Read more data
					std::string_view data = mEncodedStreamReader.PeekChars(inputData.size() + 1);
					if (data.size() == inputData.size()) {
						break; // No more data: the number ends at the end of the stream
					}
					pos = inputData.size();
					inputData = data;
				}

				ch = inputData[pos];
				if (IsJsonDigit(ch) ||
					ch == '.' || ch == 'e' || ch == 'E' || ch == '+' || ch == '-')
				{
					++pos;
					continue;
				}
				break;
			}
			mEncodedStreamReader.SkipChars(pos);
			return;
		}

		throw ParsingException("Unexpected character while skipping value", mLineNumber, GetPosition());
	}

	template <ArchiveType TFormat>
	bool JsonStreamReader<TFormat>::TryConsumeNull(char ch)
	{
		if (ch != 'n') {
			return false;
		}
		const std::string_view data = mEncodedStreamReader.PeekChars(4);
		if (!EqualAt(data, 0, "null")) {
			throw ParsingException("Expected true, false, or null", mLineNumber, mEncodedStreamReader.GetPosition());
		}
		mEncodedStreamReader.SkipChars(4);
		return true;
	}

	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::HandleMismatchedValue(char ch)
	{
		if (TryConsumeNull(ch)) {
			return SerializationResult::Null;
		}
		if (ch == 't')
		{
			const std::string_view data = mEncodedStreamReader.PeekChars(4);
			if (!EqualAt(data, 0, "true")) {
				throw ParsingException("Expected true, false, or null", mLineNumber, mEncodedStreamReader.GetPosition());
			}
		}
		else if (ch == 'f')
		{
			const std::string_view data = mEncodedStreamReader.PeekChars(5);
			if (!EqualAt(data, 1, "alse")) {
				throw ParsingException("Expected true, false, or null", mLineNumber, mEncodedStreamReader.GetPosition());
			}
		}
		(void)ReadValueTypeImpl(ch);
		return SerializationResult::Mismatch;
	}

	//------------------------------------------------------------------------------

	template <ArchiveType TFormat>
	ValueType JsonStreamReader<TFormat>::ReadValueType()
	{
		return ReadValueTypeImpl();
	}

	template <ArchiveType TFormat>
	void JsonStreamReader<TFormat>::ReadKey(std::string_view& key)
	{
		if (ReadStringImpl(*mCurrentKeyBuffer))
		{
			key = *mCurrentKeyBuffer;
			const char colon = SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
			if (colon != ':') {
				throw ParsingException("Missing a colon between key and value", mLineNumber, GetPosition());
			}
			mEncodedStreamReader.SkipChars(1);
			return;
		}
		throw ParsingException("Expected string for JSON object key", mLineNumber, GetPosition());
	}

	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::ReadValue(std::nullptr_t&)
	{
		const char ch = SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
		if (ch)
		{
			if (TryConsumeNull(ch)) {
				return SerializationResult::Value;
			}
			return HandleMismatchedValue(ch);
		}
		throw ParsingException("No more values to read", mLineNumber, mEncodedStreamReader.GetPosition());
	}

	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::ReadValue(bool& value)
	{
		if (const char ch = SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber); ch)
		{
			switch (ch)
			{
			case 't':
			{
				// A 4-byte literal is a single load; a 3-byte tail costs two loads
				std::string_view data = mEncodedStreamReader.PeekChars(4);
				if (EqualAt(data, 0, "true"))
				{
					value = true;
					mEncodedStreamReader.SkipChars(4);
					return SerializationResult::Value;
				}
				throw ParsingException("Expected true, false, or null", mLineNumber, mEncodedStreamReader.GetPosition());
			}
			case 'f':
			{
				// A 5-byte literal would cost 4+1 loads; the switch already matched 'f'
				std::string_view data = mEncodedStreamReader.PeekChars(5);
				if (EqualAt(data, 1, "alse"))
				{
					value = false;
					mEncodedStreamReader.SkipChars(5);
					return SerializationResult::Value;
				}
				throw ParsingException("Expected true, false, or null", mLineNumber, mEncodedStreamReader.GetPosition());
			}

			// Allow to read 0/1 to boolean (as RapidJSON does), but not larger numbers or floats
			case '1':
			{
				std::string_view data = mEncodedStreamReader.PeekChars(2);
				if (data.size() == 1 || IsJsonNumberTerminator(data[1]))
				{
					value = true;
					mEncodedStreamReader.SkipChars(1);
					return SerializationResult::Value;
				}
				break;
			}
			case '0':
			{
				std::string_view data = mEncodedStreamReader.PeekChars(2);
				if (data.size() == 1 || IsJsonNumberTerminator(data[1]))
				{
					value = false;
					mEncodedStreamReader.SkipChars(1);
					return SerializationResult::Value;
				}
				break;
			}
			default:
				break;
			}

			return HandleMismatchedValue(ch);
		}
		throw ParsingException("No more values to read", mLineNumber, mEncodedStreamReader.GetPosition());
	}

	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::ReadValue(uint8_t& value) { return ReadNumberImpl(value); }
	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::ReadValue(uint16_t& value) { return ReadNumberImpl(value); }
	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::ReadValue(uint32_t& value) { return ReadNumberImpl(value); }
	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::ReadValue(uint64_t& value) { return ReadNumberImpl(value); }
	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::ReadValue(char& value) { return ReadNumberImpl(value); }
	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::ReadValue(int8_t& value) { return ReadNumberImpl(value); }
	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::ReadValue(int16_t& value) { return ReadNumberImpl(value); }
	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::ReadValue(int32_t& value) { return ReadNumberImpl(value); }
	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::ReadValue(int64_t& value) { return ReadNumberImpl(value); }
	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::ReadValue(float& value) { return ReadNumberImpl(value); }
	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::ReadValue(double& value) { return ReadNumberImpl(value); }
	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::ReadValue(long double& value) { return ReadNumberImpl(value); }

	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::ReadValue(std::string_view& value)
	{
		if (ReadStringImpl(mValueBuffer))
		{
			value = std::string_view(mValueBuffer);
			return SerializationResult::Value;
		}

		const char ch = SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
		return HandleMismatchedValue(ch);
	}

	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::ReadValue(std::string& value)
	{
		if (ReadStringImpl(value)) {
			return SerializationResult::Value;
		}

		const char ch = SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
		return HandleMismatchedValue(ch);
	}

	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::ReadRawValue(std::string& value)
	{
		SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
		const size_t startPos = GetPosition();

		SkipValueImpl();
		const size_t endPos = GetPosition();

		SetPosition(startPos);
		if (mEncodedStreamReader.GetSourceUtfType() == Convert::Utf::UtfType::Utf8)
		{
			const size_t len = endPos - startPos;
			const std::string_view view = mEncodedStreamReader.PeekChars(len);
			value.assign(view.substr(0, len));
			mEncodedStreamReader.SkipChars(len);
		}
		else
		{
			value.clear();
			while (GetPosition() < endPos)
			{
				const auto ch = mEncodedStreamReader.PeekChar();
				if (!ch) {
					break;
				}
				value.push_back(*ch);
				mEncodedStreamReader.SkipChars(1);
			}
		}
		return !value.empty() ? SerializationResult::Value : SerializationResult::Absent;
	}

	template <ArchiveType TFormat>
	void JsonStreamReader<TFormat>::SkipValue()
	{
		SkipValueImpl();
	}

	template <ArchiveType TFormat>
	void JsonStreamReader<TFormat>::ReadValueSeparator()
	{
		const char ch = SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
		if (ch == ',')
		{
			mEncodedStreamReader.SkipChars(1);
		}
		else
		{
			throw ParsingException("Missing a comma between elements", mLineNumber, GetPosition());
		}
	}

	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::OpenArray()
	{
		const char ch = SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
		if (ch == '[')
		{
			mEncodedStreamReader.SkipChars(1);
			return SerializationResult::Value;
		}

		if (ch)
		{
			return HandleMismatchedValue(ch);
		}
		throw ParsingException("No more values to read", mLineNumber, GetPosition());
	}

	template <ArchiveType TFormat>
	bool JsonStreamReader<TFormat>::IsArrayEnd()
	{
		constexpr bool AllowTrailingCommas = HasFeature(GetFormatFeatures(TFormat), JsonFeatures::TrailingCommas);
		const char ch = SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
		if (ch == ']') {
			return true;
		}

		// A trailing comma before the closing bracket is also treated as the end
		if constexpr (AllowTrailingCommas)
		{
			if (ch == ',')
			{
				return IsTrailingCommaBefore<TFormat>(mEncodedStreamReader, ']');
			}
		}

		if (ch == '\0' && IsEnd()) {
			throw ParsingException("Missing closing bracket ']' at end of array JSON", mLineNumber, GetPosition());
		}
		return false;
	}

	template <ArchiveType TFormat>
	void JsonStreamReader<TFormat>::CloseArray(bool expectedComma)
	{
		constexpr bool AllowTrailingCommas = HasFeature(GetFormatFeatures(TFormat), JsonFeatures::TrailingCommas);
		while (true)
		{
			const char ch = SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
			if (ch == ']')
			{
				mEncodedStreamReader.SkipChars(1);
				mEncodedStreamReader.TrimConsumedData();
				return;
			}

			if (ch == '\0' && IsEnd()) {
				throw ParsingException("Missing closing bracket ']' at end of source JSON", mLineNumber, GetPosition());
			}

			if (expectedComma)
			{
				if (ch == ',')
				{
					mEncodedStreamReader.SkipChars(1);

					// A trailing comma before the closing bracket
					if constexpr (AllowTrailingCommas)
					{
						if (SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber) == ']')
						{
							mEncodedStreamReader.SkipChars(1);
							mEncodedStreamReader.TrimConsumedData();
							return;
						}
					}
				}
				else
				{
					throw ParsingException("Missing a comma between elements", mLineNumber, GetPosition());
				}
			}

			SkipValueImpl();
			expectedComma = true;
		}
	}

	template <ArchiveType TFormat>
	SerializationResult JsonStreamReader<TFormat>::OpenObject()
	{
		const char ch = SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
		if (ch == '{')
		{
			mEncodedStreamReader.SkipChars(1);
			++mObjectDepth;
			mCurrentKeyBuffer = &mKeyBuffers.GetBuffer(mObjectDepth);
			return SerializationResult::Value;
		}

		if (ch)
		{
			return HandleMismatchedValue(ch);
		}
		throw ParsingException("No more values to read", mLineNumber, GetPosition());
	}

	template <ArchiveType TFormat>
	bool JsonStreamReader<TFormat>::IsObjectEnd()
	{
		constexpr bool AllowTrailingCommas = HasFeature(GetFormatFeatures(TFormat), JsonFeatures::TrailingCommas);
		const char ch = SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
		if (ch == '}') {
			return true;
		}

		// A trailing comma before the closing brace is also treated as the end
		if constexpr (AllowTrailingCommas)
		{
			if (ch == ',')
			{
				return IsTrailingCommaBefore<TFormat>(mEncodedStreamReader, '}');
			}
		}

		if (ch == '\0' && IsEnd()) {
			throw ParsingException("Missing closing bracket '}' at end of source JSON", mLineNumber, GetPosition());
		}
		return false;
	}

	template <ArchiveType TFormat>
	void JsonStreamReader<TFormat>::CloseObject(bool expectedComma)
	{
		if (mObjectDepth > 0) {
			--mObjectDepth;
		}
		mCurrentKeyBuffer = &mKeyBuffers.GetBuffer(mObjectDepth > 0 ? mObjectDepth : 1);
		constexpr bool AllowTrailingCommas = HasFeature(GetFormatFeatures(TFormat), JsonFeatures::TrailingCommas);
		while (true)
		{
			const char ch = SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
			if (ch == '}')
			{
				mEncodedStreamReader.SkipChars(1);
				mEncodedStreamReader.TrimConsumedData();
				return;
			}

			if (ch == '\0' && IsEnd()) {
				throw ParsingException("Missing closing bracket '}' at end of source JSON", mLineNumber, GetPosition());
			}

			if (expectedComma)
			{
				if (ch == ',')
				{
					mEncodedStreamReader.SkipChars(1);

					// A trailing comma before the closing brace
					if constexpr (AllowTrailingCommas)
					{
						if (SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber) == '}')
						{
							mEncodedStreamReader.SkipChars(1);
							mEncodedStreamReader.TrimConsumedData();
							return;
						}
					}
				}
				else
				{
					throw ParsingException("Missing a comma between elements", mLineNumber, GetPosition());
				}
			}

			SkipValueImpl();
			const char colon = SkipWhitespaceAndPeek<TFormat>(mEncodedStreamReader, mLineNumber);
			if (colon != ':') {
				throw ParsingException("Missing a colon between key and value", mLineNumber, GetPosition());
			}
			mEncodedStreamReader.SkipChars(1);
			SkipValueImpl();
			expectedComma = true;
		}
	}

}
