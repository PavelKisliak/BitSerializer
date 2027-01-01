/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include <algorithm>
#include <limits>
#include "encoded_stream_reader.h"

namespace
{
	[[nodiscard]] size_t GetUtf8SequenceLength(uint8_t lead) noexcept
	{
		if (lead < 0x80) {
			return 1;
		}
		if ((lead & 0xE0) == 0xC0) {
			return 2;
		}
		if ((lead & 0xF0) == 0xE0) {
			return 3;
		}
		if ((lead & 0xF8) == 0xF0) {
			return 4;
		}
		return 1;
	}
}

namespace BitSerializer::Convert::Utf
{
	template <typename TTargetCharType>
	EncodedStreamReader<TTargetCharType>::EncodedStreamReader(std::istream& inputStream, UtfEncodingErrorPolicy encodeErrorPolicy, const TTargetCharType* errorMark, size_t chunkSize)
		: mInputStream(inputStream)
		, mEncodingErrorPolicy(encodeErrorPolicy)
		, mErrorMark(errorMark)
		, mChunkSize(chunkSize)
	{
		if (mChunkSize % 4 != 0) {
			throw std::invalid_argument("Chunk size must be a multiple of 4");
		}
		if (mChunkSize < 32) {
			throw std::invalid_argument("Chunk size must be at least 32 bytes to correctly detect the encoding");
		}

		mRawBytes.resize(mChunkSize);
		mInputStream.read(mRawBytes.data(), static_cast<std::streamsize>(mChunkSize));
		const auto firstReadSize = mInputStream.gcount();
		mRawBytes.resize(static_cast<size_t>(firstReadSize));
		mStreamEof = static_cast<size_t>(firstReadSize) < mChunkSize;

		if (!mRawBytes.empty())
		{
			size_t bomSize = 0;
			mDetectedEncoding = DetectEncoding(std::string_view(mRawBytes.data(), mRawBytes.size()), bomSize);
			mBomSize = bomSize;
			mRawBytesPos = bomSize;
			mConsumedRawBytes = bomSize;
		}

		mRawMode = std::is_same_v<TTargetCharType, char> && mDetectedEncoding == UtfType::Utf8;
	}

	template <typename TTargetCharType>
	UtfType EncodedStreamReader<TTargetCharType>::GetSourceUtfType() const noexcept
	{
		return mDetectedEncoding;
	}

	template <typename TTargetCharType>
	size_t EncodedStreamReader<TTargetCharType>::GetPosition() const noexcept
	{
		if (mRawMode) {
			return mStreamOffset + mRawBytesPos;
		}
		return mConsumedRawBytes + mDecodedRawPos;
	}

	template <typename TTargetCharType>
	size_t EncodedStreamReader<TTargetCharType>::GetRawPositionForDecodedOffset(size_t decodedOffset) const noexcept
	{
		const size_t startPosition = GetPosition();
		if (mRawMode) {
			return startPosition + decodedOffset;
		}
		if (decodedOffset == 0 || mCurrentGroupRemainingChars > 0) {
			return startPosition;
		}
		size_t rawOffset = startPosition - mStreamOffset;
		size_t decodedIndex = mDecodedPos;
		size_t remaining = decodedOffset;
		size_t rawPosition = startPosition;
		while (remaining > 0)
		{
			if (decodedIndex >= mDecodedBuf.size() || rawOffset >= mRawBytes.size()) {
				return rawPosition;
			}
			const GroupWidth group = GetGroupWidth(rawOffset, decodedIndex);
			if (group.rawBytes == 0) {
				return rawPosition;
			}
			const size_t groupDecodedChars = group.decodedChars != 0 ? group.decodedChars : 1;
			if (groupDecodedChars > remaining) {
				return rawPosition;
			}
			rawPosition += group.rawBytes;
			rawOffset += group.rawBytes;
			decodedIndex += groupDecodedChars;
			remaining -= groupDecodedChars;
		}
		return rawPosition;
	}

	template <typename TTargetCharType>
	void EncodedStreamReader<TTargetCharType>::SetPosition(size_t pos)
	{
		if (mBomSize != 0 && pos < mBomSize) {
			pos = mBomSize;
		}

		// Re-read from stream if position was trimmed
		if (pos < mStreamOffset)
		{
			mInputStream.clear();
			mInputStream.seekg(static_cast<std::streamoff>(pos), std::ios::beg);
			if (mInputStream.fail())
			{
				mInputStream.clear();
				throw std::out_of_range("Cannot seek to position " + std::to_string(pos) + " in the stream");
			}

			mRawBytes.clear();
			mRawBytes.resize(mChunkSize);
			mInputStream.read(mRawBytes.data(), static_cast<std::streamsize>(mChunkSize));
			const auto n = mInputStream.gcount();
			mRawBytes.resize(static_cast<size_t>(n));
			mStreamEof = static_cast<size_t>(n) < mChunkSize;

			mStreamOffset = pos;
			mRawBytesPos = 0;
			mConsumedRawBytes = pos;
			ResetDecodedState();
			return;
		}

		// Try to fetch more data if position is beyond current buffer
		if (pos > mStreamOffset + mRawBytes.size())
		{
			mRawBytesPos = pos - mStreamOffset;
			EnsureRawDataAvailable();
			if (pos > mStreamOffset + mRawBytes.size()) {
				throw std::out_of_range("Position is out of range");
			}
		}

		if (mRawMode)
		{
			mRawBytesPos = pos - mStreamOffset;
			return;
		}

		// Decoded mode: reset to the raw position and decode from there on demand.
		mRawBytesPos = pos - mStreamOffset;
		mConsumedRawBytes = pos;
		ResetDecodedState();
	}

	template <typename TTargetCharType>
	std::optional<TTargetCharType> EncodedStreamReader<TTargetCharType>::PeekChar()
	{
		if (mRawMode)
		{
			if (mRawBytesPos >= mRawBytes.size())
			{
				EnsureRawDataAvailable();
				if (mRawBytesPos >= mRawBytes.size()) {
					return std::nullopt;
				}
			}
			return static_cast<TTargetCharType>(mRawBytes[mRawBytesPos]);
		}

		if (mDecodedPos >= mDecodedBuf.size()) {
			DecodeNextBatch();
		}
		if (mDecodedPos >= mDecodedBuf.size()) {
			return std::nullopt;
		}
		return mDecodedBuf[mDecodedPos];
	}

	template <typename TTargetCharType>
	std::optional<TTargetCharType> EncodedStreamReader<TTargetCharType>::ReadChar()
	{
		if (mRawMode)
		{
			if (mRawBytesPos >= mRawBytes.size())
			{
				EnsureRawDataAvailable();
				if (mRawBytesPos >= mRawBytes.size()) {
					return std::nullopt;
				}
			}
			return static_cast<TTargetCharType>(mRawBytes[mRawBytesPos++]);
		}

		auto result = PeekChar();
		if (result) {
			ConsumeDecodedChars(1);
		}
		return result;
	}

	template <typename TTargetCharType>
	std::basic_string_view<TTargetCharType> EncodedStreamReader<TTargetCharType>::PeekChars(size_t minChars)
	{
		if (mRawMode)
		{
			EnsureRawDataAvailable(mRawBytesPos + minChars);
			const size_t avail = (mRawBytesPos < mRawBytes.size()) ? (mRawBytes.size() - mRawBytesPos) : 0;
			return std::basic_string_view<TTargetCharType>(reinterpret_cast<const TTargetCharType*>(mRawBytes.data() + mRawBytesPos), avail);
		}

		while (mDecodedBuf.size() - mDecodedPos < minChars)
		{
			const auto prevSize = mDecodedBuf.size();
			DecodeNextBatch();
			if (mDecodedBuf.size() == prevSize) {
				break;
			}
		}
		const size_t avail = mDecodedBuf.size() - mDecodedPos;
		return std::basic_string_view<TTargetCharType>(mDecodedBuf.data() + mDecodedPos, avail);
	}

	template <typename TTargetCharType>
	void EncodedStreamReader<TTargetCharType>::SkipChars(size_t count)
	{
		if (mRawMode)
		{
			const size_t available = mRawBytes.size() - mRawBytesPos;
			if (count > available)
			{
				const size_t maxCount = (std::numeric_limits<size_t>::max)() - mRawBytesPos;
				EnsureRawDataAvailable(mRawBytesPos + (std::min)(count, maxCount));
			}
			const size_t remaining = mRawBytes.size() - mRawBytesPos;
			mRawBytesPos += (std::min)(count, remaining);
			return;
		}
		if (count > mDecodedBuf.size() - mDecodedPos) {
			(void)PeekChars(count);
		}
		ConsumeDecodedChars(count);
	}

	template <typename TTargetCharType>
	bool EncodedStreamReader<TTargetCharType>::IsEnd() const noexcept
	{
		if (mRawMode) {
			return mRawBytesPos >= mRawBytes.size() && (mStreamEof || mInputStream.eof());
		}
		return mDecodedPos >= mDecodedBuf.size() && mRawBytesPos >= mRawBytes.size() && (mStreamEof || mInputStream.eof());
	}

	template <typename TTargetCharType>
	uint16_t EncodedStreamReader<TTargetCharType>::ReadRawUtf16Unit(size_t rawOffset) const noexcept
	{
		uint16_t rawUnit = 0;
		std::memcpy(&rawUnit, mRawBytes.data() + rawOffset, sizeof(rawUnit));
		if (mDetectedEncoding == UtfType::Utf16le) {
			return Memory::LittleEndianToNative(rawUnit);
		}
		return Memory::BigEndianToNative(rawUnit);
	}

	template <typename TTargetCharType>
	auto EncodedStreamReader<TTargetCharType>::GetGroupWidth(size_t rawOffset, size_t decodedOffset) const noexcept -> GroupWidth
	{
		if (decodedOffset >= mDecodedBuf.size()) {
			return { 0, 1 };
		}
		const auto remainingDecoded = mDecodedBuf.size() - decodedOffset;
		const auto clampDecodedChars = [remainingDecoded](size_t decodedChars) noexcept {
			return (std::min)(decodedChars, remainingDecoded);
		};

		switch (mDetectedEncoding)
		{
		case UtfType::Utf8:
		{
			if (rawOffset >= mRawBytes.size()) {
				return { 0, 1 };
			}
			const auto lead = static_cast<uint8_t>(mRawBytes[rawOffset]);
			size_t rawBytes = 1;
			if ((lead & 0xE0) == 0xC0) {
				rawBytes = 2;
			}
			else if ((lead & 0xF0) == 0xE0) {
				rawBytes = 3;
			}
			else if ((lead & 0xF8) == 0xF0) {
				rawBytes = 4;
			}
			else if ((lead & 0xFC) == 0xF8) {
				rawBytes = 5;
			}
			else if ((lead & 0xFE) == 0xFC) {
				rawBytes = 6;
			}
			rawBytes = (std::min)(rawBytes, mRawBytes.size() - rawOffset);
			size_t decodedChars = 1;
			if constexpr (sizeof(TTargetCharType) == sizeof(char16_t))
			{
				if (UnicodeTraits::IsHighSurrogate(static_cast<uint16_t>(mDecodedBuf[decodedOffset]))) {
					decodedChars = 2;
				}
			}
			return { rawBytes, clampDecodedChars(decodedChars) };
		}
		case UtfType::Utf16le:
		case UtfType::Utf16be:
		{
			if constexpr (sizeof(TTargetCharType) == sizeof(char))
			{
				const auto decodedLead = static_cast<uint8_t>(mDecodedBuf[decodedOffset]);
				const size_t decodedChars = clampDecodedChars(GetUtf8SequenceLength(decodedLead));
				// A valid UTF-16 code point above BMP produces a 4-byte UTF-8 sequence.
				return { static_cast<size_t>(decodedChars == 4 ? 4 : 2), decodedChars };
			}
			else if constexpr (sizeof(TTargetCharType) == sizeof(char16_t))
			{
				return { 2, 1 };
			}
			else
			{
				if (rawOffset + sizeof(uint16_t) > mRawBytes.size()) {
					return { 0, 1 };
				}
				const uint16_t unit = ReadRawUtf16Unit(rawOffset);
				const bool isSurrogatePair = UnicodeTraits::IsHighSurrogate(unit)
					&& rawOffset + 2 * sizeof(uint16_t) <= mRawBytes.size()
					&& UnicodeTraits::IsLowSurrogate(ReadRawUtf16Unit(rawOffset + sizeof(uint16_t)));
				return { static_cast<size_t>(isSurrogatePair ? 4 : 2), 1 };
			}
		}
		case UtfType::Utf32le:
		case UtfType::Utf32be:
		{
			if constexpr (sizeof(TTargetCharType) == sizeof(char))
			{
				const auto decodedLead = static_cast<uint8_t>(mDecodedBuf[decodedOffset]);
				return { 4, clampDecodedChars(GetUtf8SequenceLength(decodedLead)) };
			}
			else if constexpr (sizeof(TTargetCharType) == sizeof(char16_t))
			{
				const bool isSurrogatePair = UnicodeTraits::IsHighSurrogate(static_cast<uint16_t>(mDecodedBuf[decodedOffset]));
				return { 4, clampDecodedChars(isSurrogatePair ? 2 : 1) };
			}
			else
			{
				return { 4, 1 };
			}
		}
		}
		return { 0, 1 };
	}

	template <typename TTargetCharType>
	void EncodedStreamReader<TTargetCharType>::ConsumeDecodedChars(size_t count) noexcept
	{
		const size_t available = mDecodedBuf.size() - mDecodedPos;
		count = (std::min)(count, available);
		if (count == 0) {
			return;
		}

		// Fast path for ASCII characters, which always form single-character groups.
		if (mCurrentGroupRemainingChars == 0)
		{
			size_t rawBytesPerAsciiChar = 0;
			switch (mDetectedEncoding)
			{
			case UtfType::Utf8:
				rawBytesPerAsciiChar = 1;
				break;
			case UtfType::Utf16le:
			case UtfType::Utf16be:
				rawBytesPerAsciiChar = sizeof(uint16_t);
				break;
			case UtfType::Utf32le:
			case UtfType::Utf32be:
				rawBytesPerAsciiChar = sizeof(uint32_t);
				break;
			}
			while (count > 0 && mDecodedPos < mDecodedBuf.size())
			{
				const auto sym = static_cast<uint32_t>(static_cast<std::make_unsigned_t<TTargetCharType>>(mDecodedBuf[mDecodedPos]));
				if (sym >= 0x80) {
					break;
				}
				++mDecodedPos;
				--count;
				mDecodedRawPos += rawBytesPerAsciiChar;
			}
		}

		while (count > 0 && mDecodedPos < mDecodedBuf.size())
		{
			if (mCurrentGroupRemainingChars == 0)
			{
				const size_t rawOffset = (mConsumedRawBytes + mDecodedRawPos) - mStreamOffset;
				const GroupWidth group = GetGroupWidth(rawOffset, mDecodedPos);
				mCurrentGroupRawBytes = group.rawBytes;
				const size_t remaining = mDecodedBuf.size() - mDecodedPos;
				mCurrentGroupRemainingChars = (std::min)(group.decodedChars == 0 ? static_cast<size_t>(1) : group.decodedChars, remaining);
			}
			const size_t step = (std::min)(count, mCurrentGroupRemainingChars);
			mDecodedPos += step;
			count -= step;
			mCurrentGroupRemainingChars -= step;
			if (mCurrentGroupRemainingChars == 0)
			{
				mDecodedRawPos += mCurrentGroupRawBytes;
				mCurrentGroupRawBytes = 0;
			}
		}
	}

	template <typename TTargetCharType>
	void EncodedStreamReader<TTargetCharType>::ResetDecodedState() noexcept
	{
		mDecodedBuf.clear();
		mDecodedPos = 0;
		mDecodedRawPos = 0;
		mCurrentGroupRawBytes = 0;
		mCurrentGroupRemainingChars = 0;
	}

	template <typename TTargetCharType>
	void EncodedStreamReader<TTargetCharType>::TrimConsumedData()
	{
		if (mRawMode)
		{
			// Trim only when more than one chunk was consumed
			if (mRawBytesPos < mChunkSize) {
				return;
			}
			mRawBytes.erase(mRawBytes.begin(), mRawBytes.begin() + mRawBytesPos);
			mStreamOffset += mRawBytesPos;
			mRawBytesPos = 0;
			mConsumedRawBytes = mStreamOffset;
			return;
		}

		// Trim only when more than one chunk was consumed
		if (mDecodedBuf.empty() || mDecodedPos < mChunkSize) {
			return;
		}

		const size_t trimCount = (std::min)(mDecodedPos, mDecodedBuf.size());
		mConsumedRawBytes += mDecodedRawPos;
		mDecodedBuf.erase(0, trimCount);
		mDecodedPos = 0;
		mDecodedRawPos = 0;

		const size_t shift = (std::min)({
			mConsumedRawBytes - mStreamOffset,
			mRawBytesPos,
			mRawBytes.size() });
		if (shift >= mChunkSize)
		{
			mRawBytes.erase(mRawBytes.begin(), mRawBytes.begin() + shift);
			mRawBytesPos -= shift;
			mStreamOffset += shift;
		}
	}

	template <typename TTargetCharType>
	void EncodedStreamReader<TTargetCharType>::EnsureRawDataAvailable(size_t targetSize)
	{
		// Keep at least one chunk of data ahead of the current position by default,
		// or grow the buffer up to the requested size.
		const size_t requiredSize = (std::max)(mRawBytesPos + mChunkSize, targetSize);

		// Fast path: the buffer already holds enough data, so the stream is not touched at all
		// (this avoids a `std::istream::eof()` probe on the hot path).
		if (mRawBytes.size() >= requiredSize) {
			return;
		}
		if (mStreamEof) {
			return;
		}

		while (mRawBytes.size() < requiredSize && !mInputStream.eof())
		{
			const auto oldSize = mRawBytes.size();
			mRawBytes.resize(oldSize + mChunkSize);
			mInputStream.read(mRawBytes.data() + oldSize, static_cast<std::streamsize>(mChunkSize));
			const auto n = mInputStream.gcount();
			mRawBytes.resize(oldSize + static_cast<size_t>(n));
		}

		if (mInputStream.eof()) {
			mStreamEof = true;
		}
	}

	template <typename TTargetCharType>
	void EncodedStreamReader<TTargetCharType>::DecodeNextBatch()
	{
		if (mRawMode) {
			return;
		}

		const auto discardTruncatedTail = [&]()
		{
			if (mEncodingErrorPolicy == UtfEncodingErrorPolicy::ThrowError) {
				throw std::invalid_argument("Invalid UTF sequence detected");
			}
			mRawBytesPos = mRawBytes.size();
			if (mErrorMark) {
				mDecodedBuf.append(mErrorMark);
			}
		};

		size_t sourceUnitSize = sizeof(char);
		switch (mDetectedEncoding)
		{
		case UtfType::Utf16le:
		case UtfType::Utf16be:
			sourceUnitSize = sizeof(char16_t);
			break;
		case UtfType::Utf32le:
		case UtfType::Utf32be:
			sourceUnitSize = sizeof(char32_t);
			break;
		default:
			break;
		}

		size_t decodedBaseline = mDecodedBuf.size();
		const auto compactConsumedRawData = [&]() -> bool
		{
			if (mDecodedPos < mDecodedBuf.size()) {
				return false;
			}
			const size_t rawConsumed = mRawBytesPos;
			mDecodedBuf.clear();
			mDecodedPos = 0;
			mDecodedRawPos = 0;
			mCurrentGroupRawBytes = 0;
			mCurrentGroupRemainingChars = 0;
			if (rawConsumed > 0)
			{
				mRawBytes.erase(mRawBytes.begin(), mRawBytes.begin() + rawConsumed);
				mStreamOffset += rawConsumed;
				mRawBytesPos = 0;
			}
			mConsumedRawBytes = mStreamOffset;
			decodedBaseline = 0;
			return true;
		};

		while (true)
		{
			if (IsEnd()) {
				return;
			}
			EnsureRawDataAvailable();
			if (mRawBytesPos >= mRawBytes.size()) {
				return;
			}

			const size_t available = mRawBytes.size() - mRawBytesPos;
			if (sourceUnitSize > 1 && available < sourceUnitSize)
			{
				if (!mStreamEof)
				{
					(void)compactConsumedRawData();
					EnsureRawDataAvailable(mRawBytes.size() + 1);
					continue;
				}
				discardTruncatedTail();
				return;
			}

			const char* data = mRawBytes.data() + mRawBytesPos;

			// Returns true when decoding of the current batch is finished, false to read more raw data.
			const auto handleDecodeResult = [&](auto result) -> bool
			{
				mRawBytesPos += static_cast<size_t>(reinterpret_cast<const char*>(result.iterator) - data);
				if (result.errorCode == UtfEncodingErrorCode::UnexpectedEnd)
				{
					if (!mStreamEof)
					{
						if (mDecodedBuf.size() != decodedBaseline) {
							return true;
						}
						(void)compactConsumedRawData();
						EnsureRawDataAvailable(mRawBytes.size() + 1);
						return false;
					}
					discardTruncatedTail();
					return true;
				}
				if (result.errorCode != UtfEncodingErrorCode::Success && mEncodingErrorPolicy == UtfEncodingErrorPolicy::ThrowError) {
					throw std::invalid_argument("Invalid UTF sequence detected");
				}
				return true;
			};

			bool decodeFinished = true;
			switch (mDetectedEncoding)
			{
			case UtfType::Utf8:
				if constexpr (!std::is_same_v<TTargetCharType, char>)
				{
					const auto result = Utf8::Decode(data, data + available, mDecodedBuf, mEncodingErrorPolicy, mErrorMark);
					decodeFinished = handleDecodeResult(result);
				}
				break;
			case UtfType::Utf16le:
			{
				const auto* start = reinterpret_cast<const char16_t*>(data);
				const auto result = Utf16Le::Decode(start, start + available / sizeof(char16_t), mDecodedBuf, mEncodingErrorPolicy, mErrorMark);
				decodeFinished = handleDecodeResult(result);
				break;
			}
			case UtfType::Utf16be:
			{
				const auto* start = reinterpret_cast<const char16_t*>(data);
				const auto result = Utf16Be::Decode(start, start + available / sizeof(char16_t), mDecodedBuf, mEncodingErrorPolicy, mErrorMark);
				decodeFinished = handleDecodeResult(result);
				break;
			}
			case UtfType::Utf32le:
			{
				const auto* start = reinterpret_cast<const char32_t*>(data);
				const auto result = Utf32Le::Decode(start, start + available / sizeof(char32_t), mDecodedBuf, mEncodingErrorPolicy, mErrorMark);
				decodeFinished = handleDecodeResult(result);
				break;
			}
			case UtfType::Utf32be:
			{
				const auto* start = reinterpret_cast<const char32_t*>(data);
				const auto result = Utf32Be::Decode(start, start + available / sizeof(char32_t), mDecodedBuf, mEncodingErrorPolicy, mErrorMark);
				decodeFinished = handleDecodeResult(result);
				break;
			}
			}

			if (!decodeFinished) {
				continue;
			}
			if (mDecodedBuf.size() != decodedBaseline) {
				return;
			}
			if (mRawBytesPos >= mRawBytes.size())
			{
				if (!mStreamEof)
				{
					(void)compactConsumedRawData();
					EnsureRawDataAvailable(mRawBytes.size() + 1);
					continue;
				}
				(void)compactConsumedRawData();
				return;
			}
		}
	}

	template class EncodedStreamReader<char>;
	template class EncodedStreamReader<char16_t>;
	template class EncodedStreamReader<char32_t>;
	template class EncodedStreamReader<wchar_t>;
}
