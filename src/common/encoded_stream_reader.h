/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <cstdint>
#include <iosfwd>
#include <optional>
#include <string>
#include <vector>
#include "bitserializer/conversion_detail/convert_utf.h"

namespace BitSerializer::Convert::Utf
{
	/**
	 * @brief Reads UTF-encoded data from a stream with automatic encoding detection.
	 * @details Invalid sequences are handled according to the selected error policy.
	 *          In the Skip policy a truncated sequence at the end of the stream is consumed
	 *          and replaced by the error mark; ThrowError throws std::invalid_argument.
	 */
	template <typename TTargetCharType>
	class EncodedStreamReader
	{
	public:
		static constexpr size_t DefaultChunkSize = 1024;

		EncodedStreamReader(const EncodedStreamReader&) = delete;
		EncodedStreamReader(EncodedStreamReader&&) = delete;
		EncodedStreamReader& operator=(const EncodedStreamReader&) = delete;
		EncodedStreamReader& operator=(EncodedStreamReader&&) = delete;
		~EncodedStreamReader() = default;

		explicit EncodedStreamReader(std::istream& inputStream, UtfEncodingErrorPolicy encodeErrorPolicy = UtfEncodingErrorPolicy::Skip,
			const TTargetCharType* errorMark = Detail::GetDefaultErrorMark<TTargetCharType>(), size_t chunkSize = DefaultChunkSize);

		[[nodiscard]] UtfType GetSourceUtfType() const noexcept;

		/**
		 * @brief Returns the raw byte offset in the source stream, including the BOM.
		 * @details Position tracking is defined for valid UTF input.
		 *          In decoded mode the position advances only after a complete source group
		 *          (a code point or a copied UTF-16 code unit) has been consumed.
		 *          While a multi-character group is only partially consumed, the position
		 *          points to the start of that group.
		 *          For invalid UTF sequences and replacement marks, the position is not guaranteed.
		 */
		[[nodiscard]] size_t GetPosition() const noexcept;

		/**
		 * @brief Translates a decoded character offset from the current position to a raw byte offset.
		 * @details The offset is measured in decoded target characters from the current position.
		 *          In raw mode it equals the number of source bytes after the current position.
		 *          Defined for valid UTF input at source group boundaries.
		 *          An offset inside a multi-character group maps to the start of that group.
		 */
		[[nodiscard]] size_t GetRawPositionForDecodedOffset(size_t decodedOffset) const noexcept;

		/**
		 * @brief Sets the position to a raw byte offset in the source stream.
		 * @details Only positions previously returned by GetPosition() are supported.
		 *          Offsets at 0, before or inside the BOM are treated as the start of data after the BOM.
		 *          Arbitrary raw offsets and offsets inside a code point are not supported.
		 *          Seeking and position tracking are defined for valid UTF input.
		 * @throws std::out_of_range If the position is out of range or the stream cannot be seeked.
		 */
		void SetPosition(size_t pos);

		[[nodiscard]] std::optional<TTargetCharType> PeekChar();

		/**
		 * @brief Reads and consumes the next decoded character.
		 * @details In decoded mode the cursor can stop inside a multi-character source group,
		 *          for example between surrogate pair halves or UTF-8 bytes.
		 *          GetPosition() stays at the group start until the whole group is consumed.
		 *          In raw mode the cursor advances by one source byte.
		 */
		[[nodiscard]] std::optional<TTargetCharType> ReadChar();

		[[nodiscard]] std::basic_string_view<TTargetCharType> PeekChars(size_t minChars);

		/**
		 * @brief Skips the specified number of decoded characters.
		 * @details The count is in target characters.
		 *          In decoded mode skipping can stop inside a multi-character source group,
		 *          and GetPosition() stays at the group start until the group is consumed.
		 *          In raw mode the count is in source bytes.
		 */
		void SkipChars(size_t count);

		[[nodiscard]] bool IsEnd() const noexcept;

		/**
		 * @brief Discards already consumed data from the internal buffers to keep their size bounded.
		 * @details It's a no-op until more than one chunk is consumed, so it's safe to call
		 *          after each logical unit (e.g. after a line or an object) without performance impact.
		 */
		void TrimConsumedData();

	private:
		friend class EncodedStreamReaderAccess;

		struct GroupWidth
		{
			size_t rawBytes;
			size_t decodedChars;
		};

		[[nodiscard]] uint16_t ReadRawUtf16Unit(size_t rawOffset) const noexcept;
		[[nodiscard]] GroupWidth GetGroupWidth(size_t rawOffset, size_t decodedOffset) const noexcept;
		void ConsumeDecodedChars(size_t count) noexcept;
		void ResetDecodedState() noexcept;
		void EnsureRawDataAvailable(size_t targetSize = 0);
		void DecodeNextBatch();

		UtfType mDetectedEncoding = UtfType::Utf8;
		std::istream& mInputStream;
		UtfEncodingErrorPolicy mEncodingErrorPolicy;
		const TTargetCharType* mErrorMark;
		size_t mChunkSize;
		size_t mBomSize = 0;
		std::vector<char> mRawBytes;
		size_t mRawBytesPos = 0;
		bool mRawMode = true;
		bool mStreamEof = false;
		std::basic_string<TTargetCharType> mDecodedBuf;
		size_t mDecodedPos = 0;
		size_t mDecodedRawPos = 0;
		size_t mCurrentGroupRawBytes = 0;
		size_t mCurrentGroupRemainingChars = 0;
		size_t mConsumedRawBytes = 0;
		size_t mStreamOffset = 0;
	};

	extern template class EncodedStreamReader<char>;
	extern template class EncodedStreamReader<char16_t>;
	extern template class EncodedStreamReader<char32_t>;
	extern template class EncodedStreamReader<wchar_t>;
}
