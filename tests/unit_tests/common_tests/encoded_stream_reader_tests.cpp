/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include <limits>
#include <vector>
#include "encoded_stream_reader_fixture.h"
#include "testing_tools/common_test_entities.h"

using namespace BitSerializer;
using ReaderAccess = Convert::Utf::EncodedStreamReaderAccess;

using testing::Types;
typedef Types<char, char16_t, char32_t, wchar_t> Implementations;

TYPED_TEST_SUITE(EncodedStreamReaderTest, Implementations, );

namespace
{
	template <typename T>
	struct UtfTypeTag
	{
		using type = T;
	};
}

//------------------------------------------------------------------------------
// Constructor validation
//------------------------------------------------------------------------------

TEST(EncodedStreamReaderConstructorTest, ShouldThrowWhenChunkSizeTooSmall)
{
	std::stringstream ss("data");
	EXPECT_THROW((BitSerializer::Convert::Utf::EncodedStreamReader<char>(ss,
		BitSerializer::Convert::Utf::UtfEncodingErrorPolicy::Skip, nullptr, 31)),
		std::invalid_argument);
}

TEST(EncodedStreamReaderConstructorTest, ShouldThrowWhenChunkSizeNotMultipleOf4)
{
	std::stringstream ss("data");
	EXPECT_THROW((BitSerializer::Convert::Utf::EncodedStreamReader<char>(ss,
		BitSerializer::Convert::Utf::UtfEncodingErrorPolicy::Skip, nullptr, 42)),
		std::invalid_argument);
}

//------------------------------------------------------------------------------
// Encoding detection
//------------------------------------------------------------------------------

TYPED_TEST(EncodedStreamReaderTest, ShouldDetectSourceUtf8)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"test");
	EXPECT_EQ(BitSerializer::Convert::Utf::UtfType::Utf8, this->mEncodedStreamReader->GetSourceUtfType());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldDetectSourceUtf16Le)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf16Le>(U"test");
	EXPECT_EQ(BitSerializer::Convert::Utf::UtfType::Utf16le, this->mEncodedStreamReader->GetSourceUtfType());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldDetectSourceUtf16Be)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf16Be>(U"test");
	EXPECT_EQ(BitSerializer::Convert::Utf::UtfType::Utf16be, this->mEncodedStreamReader->GetSourceUtfType());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldDetectSourceUtf32Le)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf32Le>(U"test");
	EXPECT_EQ(BitSerializer::Convert::Utf::UtfType::Utf32le, this->mEncodedStreamReader->GetSourceUtfType());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldDetectSourceUtf32Be)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf32Be>(U"test");
	EXPECT_EQ(BitSerializer::Convert::Utf::UtfType::Utf32be, this->mEncodedStreamReader->GetSourceUtfType());
}

//------------------------------------------------------------------------------
// Read from all UTF encodings
//------------------------------------------------------------------------------

TYPED_TEST(EncodedStreamReaderTest, ShouldReadFromEmptyStream)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"");
	EXPECT_TRUE(this->mEncodedStreamReader->IsEnd());
	EXPECT_TRUE(this->ReadAll().empty());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldReadFromUtf8)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"Съешь ещё этих мягких французских булок, да выпей чаю");
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldReadFromUtf16Le)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf16Le>(U"Съешь ещё этих мягких французских булок, да выпей чаю");
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldReadFromUtf16Be)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf16Be>(U"Съешь ещё этих мягких французских булок, да выпей чаю");
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldReadFromUtf32Le)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf32Le>(U"Съешь ещё этих мягких французских булок, да выпей чаю");
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldReadFromUtf32Be)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf32Be>(U"Съешь ещё этих мягких французских булок, да выпей чаю");
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldReadFromUtf8WithBom)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"Съешь ещё этих мягких французских булок, да выпей чаю", this->DefaultChunkSize, true);
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldReadFromUtf16LeWithBom)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf16Le>(U"Съешь ещё этих мягких французских булок, да выпей чаю", this->DefaultChunkSize, true);
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldReadFromUtf16BeWithBom)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf16Be>(U"Съешь ещё этих мягких французских булок, да выпей чаю", this->DefaultChunkSize, true);
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldReadFromUtf32LeWithBom)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf32Le>(U"Съешь ещё этих мягких французских булок, да выпей чаю", this->DefaultChunkSize, true);
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldReadFromUtf32BeWithBom)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf32Be>(U"Съешь ещё этих мягких французских булок, да выпей чаю", this->DefaultChunkSize, true);
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldReadMixedScript)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"Hello, 世界! ñööbär — Привет! 123");
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldReadStringEqualToChunkSize)
{
	constexpr size_t chunkSize = 32;
	std::u32string str;
	str.reserve(chunkSize);
	for (char32_t c = U'A'; str.size() < chunkSize; ++c) {
		str += c;
	}
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(str, chunkSize);
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldReadUtf16LeEqualToChunkSize)
{
	constexpr size_t chunkSize = 32;
	std::u32string str;
	str.reserve(16);
	for (char32_t c = U'A'; str.size() < 16; ++c) {
		str += c;
	}
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf16Le>(str, chunkSize);
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldReadStringLargerThanChunkSize)
{
	constexpr size_t chunkSize = 32;
	const auto* longStr = U"Съешь ещё этих мягких французских булок, да выпей чаю. "
		U"Широкая электрификация южных губерний даст мощный толчок подъёму сельского хозяйства.";
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(longStr, chunkSize);
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
}

//------------------------------------------------------------------------------
// PeekChars tests
//------------------------------------------------------------------------------

TYPED_TEST(EncodedStreamReaderTest, ShouldPeekCharsReturnAllWhenEnoughData)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"ABCDEFGHIJ");
	const auto view = this->mEncodedStreamReader->PeekChars(10);
	EXPECT_EQ(10, view.size());
	EXPECT_EQ(this->mExpectedString, view);
}

TYPED_TEST(EncodedStreamReaderTest, ShouldPeekCharsReturnAvailableWhenMinCharsExceedsData)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"Hello");
	const auto view = this->mEncodedStreamReader->PeekChars(64);
	EXPECT_EQ(5, view.size());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldPeekCharsReturnEmptyWhenStreamExhausted)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"Hi");
	(void)this->mEncodedStreamReader->PeekChars(2);
	this->mEncodedStreamReader->SkipChars(2);
	const auto view = this->mEncodedStreamReader->PeekChars(1);
	EXPECT_TRUE(view.empty());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldPeekCharsWorkWithUtf16LeWhenMinCharsExceedsData)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf16Le>(U"Hello");
	const auto view = this->mEncodedStreamReader->PeekChars(64);
	EXPECT_EQ(5, view.size());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldPeekCharsAndSkipCharsInSequence)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"ABCDE");

	auto view = this->mEncodedStreamReader->PeekChars(3);
	EXPECT_EQ(5, view.size());
	this->mEncodedStreamReader->SkipChars(2);

	view = this->mEncodedStreamReader->PeekChars(3);
	EXPECT_EQ(3, view.size());
	EXPECT_EQ(this->mExpectedString.substr(2), view);
	this->mEncodedStreamReader->SkipChars(3);

	EXPECT_TRUE(this->mEncodedStreamReader->PeekChars(1).empty());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldAccumulateDecodedDataOnSequentialPeeks)
{
	constexpr size_t chunkSize = 32;
	std::u32string source;
	source.reserve(64);
	for (char32_t c = U'A'; source.size() < 64; ++c) {
		source += c;
	}
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(source, chunkSize);

	auto view = this->mEncodedStreamReader->PeekChars(32);
	EXPECT_EQ(this->mExpectedString.substr(0, 32), view.substr(0, 32));

	if constexpr (std::is_same_v<TypeParam, char>)
	{
		// Raw mode: PeekChars returns a view from the current raw position
		// through the buffered data, growing the raw buffer to satisfy the requested minimum.
		EXPECT_EQ(32, view.size());
		const auto view2 = this->mEncodedStreamReader->PeekChars(48);
		EXPECT_GE(view2.size(), 48);
		EXPECT_EQ(this->mExpectedString.substr(0, 48), view2.substr(0, 48));
		const auto view3 = this->mEncodedStreamReader->PeekChars(64);
		EXPECT_GE(view3.size(), 64);
		EXPECT_EQ(this->mExpectedString.substr(0, 64), view3.substr(0, 64));
	}
	else
	{
		// Decoded mode: PeekChars decodes incrementally into mDecodedBuf.
		// Second call - requests more than first chunk without SkipChars.
		view = this->mEncodedStreamReader->PeekChars(48);
		ASSERT_GE(view.size(), 48);
		EXPECT_EQ(this->mExpectedString.substr(0, 48), view.substr(0, 48));

		// Third call - reads all remaining data
		view = this->mEncodedStreamReader->PeekChars(64);
		ASSERT_GE(view.size(), 64);
		EXPECT_EQ(this->mExpectedString.substr(0, 64), view.substr(0, 64));
	}
}

//------------------------------------------------------------------------------
// GetPosition tests
//------------------------------------------------------------------------------

TYPED_TEST(EncodedStreamReaderTest, ShouldTrackPositionAfterRead)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"ПриветМир");
	this->ReadAll();

	if constexpr (std::is_same_v<TypeParam, char>)
	{
		// Raw mode: position tracks byte offset directly
		EXPECT_EQ(18, this->mEncodedStreamReader->GetPosition());
	}
	else
	{
		// Decoded mode: position = raw bytes consumed (9 Russian chars × 2 bytes)
		EXPECT_EQ(18, this->mEncodedStreamReader->GetPosition());
	}
}

TYPED_TEST(EncodedStreamReaderTest, ShouldTrackPositionWithBom)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"ПриветМир", this->DefaultChunkSize, true);
	this->ReadAll();

	// Position tracking includes the BOM offset and ends at the total input size.
	const auto inputSize = this->mInputString.size();
	EXPECT_EQ(inputSize, this->mEncodedStreamReader->GetPosition());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldTrackPositionAfterPartialRead)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"ПриветМир");

	// Read first 3 characters (6 bytes in UTF-8)
	(void)this->mEncodedStreamReader->PeekChars(3);
	this->mEncodedStreamReader->SkipChars(3);

	if constexpr (std::is_same_v<TypeParam, char>)
	{
		// Raw mode: SkipChars advances by byte count, position == bytes consumed
		EXPECT_EQ(3, this->mEncodedStreamReader->GetPosition());
	}
	else
	{
		// Decoded mode: 3 decoded characters consume 6 source bytes in UTF-8
		EXPECT_EQ(6, this->mEncodedStreamReader->GetPosition());
	}
}

//------------------------------------------------------------------------------
// SetPosition (seek)
//------------------------------------------------------------------------------

TYPED_TEST(EncodedStreamReaderTest, ShouldSetPositionToBeginning)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"ПриветМир");
	this->ReadAll();

	this->mEncodedStreamReader->SetPosition(0);
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldSeekBackwardWithinDecodedBuffer)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"ПриветМир");

	// Read 6 characters and remember the position reported by GetPosition.
	(void)this->mEncodedStreamReader->PeekChars(8);
	this->mEncodedStreamReader->SkipChars(6);
	const size_t savedPos = this->mEncodedStreamReader->GetPosition();
	this->mEncodedStreamReader->SkipChars(2);

	this->mEncodedStreamReader->SetPosition(savedPos);
	const auto view = this->mEncodedStreamReader->PeekChars(3);
	EXPECT_EQ(this->mExpectedString.substr(6), view);
}

TYPED_TEST(EncodedStreamReaderTest, ShouldSetPositionThrowsWhenOutOfRange)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"ABC");
	EXPECT_THROW(this->mEncodedStreamReader->SetPosition(999), std::out_of_range);
}

TYPED_TEST(EncodedStreamReaderTest, ShouldSeekToSavedPositionAfterReadingBeyondFirstChunk)
{
	constexpr size_t chunkSize = 32;
	std::u32string source;
	source.reserve(100);
	for (char32_t c = U'A'; source.size() < 100; ++c) {
		source += c;
	}

	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(source, chunkSize);

	ASSERT_GE(this->mEncodedStreamReader->PeekChars(60).size(), 60u);
	this->mEncodedStreamReader->SkipChars(50);
	const size_t savedPos = this->mEncodedStreamReader->GetPosition();
	EXPECT_EQ(50u, savedPos);
	this->mEncodedStreamReader->SkipChars(30);
	this->mEncodedStreamReader->SetPosition(savedPos);
	EXPECT_EQ(this->mExpectedString.substr(50), this->ReadAll());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldSeekBackwardToSavedPositionWithinRawBuffer)
{
	constexpr size_t chunkSize = 32;
	std::u32string source;
	source.reserve(100);
	for (char32_t c = U'A'; source.size() < 100; ++c) {
		source += c;
	}

	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(source, chunkSize);

	ASSERT_GE(this->mEncodedStreamReader->PeekChars(30).size(), 30u);
	this->mEncodedStreamReader->SkipChars(20);
	const size_t savedPos = this->mEncodedStreamReader->GetPosition();
	EXPECT_EQ(20u, savedPos);
	this->mEncodedStreamReader->SkipChars(10);
	this->mEncodedStreamReader->SetPosition(savedPos);
	EXPECT_EQ(this->mExpectedString.substr(20), this->ReadAll());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldSeekToBeginningAfterTrim)
{
	constexpr size_t chunkSize = 32;
	std::u32string str;
	str.reserve(40);
	for (char32_t c = U'A'; str.size() < 40; ++c) {
		str += c;
	}

	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(str, chunkSize);
	this->ReadAll();
	this->mEncodedStreamReader->TrimConsumedData();
	ASSERT_GT(ReaderAccess::GetStreamOffset(*this->mEncodedStreamReader), 0u);

	// Seek back to beginning — must work even after trim
	this->mEncodedStreamReader->SetPosition(0);
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldSeekToMiddleAfterTrim)
{
	constexpr size_t chunkSize = 32;
	std::u32string str;
	str.reserve(40);
	for (char32_t c = U'A'; str.size() < 40; ++c) {
		str += c;
	}

	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(str, chunkSize);

	ASSERT_EQ(40u, this->mEncodedStreamReader->PeekChars(40).size());
	this->mEncodedStreamReader->SkipChars(5);
	const size_t savedPos = this->mEncodedStreamReader->GetPosition();
	EXPECT_EQ(5u, savedPos);
	this->mEncodedStreamReader->SkipChars(35);
	this->mEncodedStreamReader->TrimConsumedData();
	ASSERT_GT(ReaderAccess::GetStreamOffset(*this->mEncodedStreamReader), savedPos);

	this->mEncodedStreamReader->SetPosition(savedPos);
	const auto view = this->mEncodedStreamReader->PeekChars(40);
	EXPECT_EQ(this->mExpectedString.substr(5), view);
}

//------------------------------------------------------------------------------
// Char-by-char API
//------------------------------------------------------------------------------

TYPED_TEST(EncodedStreamReaderTest, ShouldPeekCharWithoutAdvancing)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"ABC");

	EXPECT_EQ(static_cast<TypeParam>(U'A'), this->mEncodedStreamReader->PeekChar());

	// Second peek returns same char
	const auto ch1 = this->mEncodedStreamReader->PeekChar();
	const auto ch2 = this->mEncodedStreamReader->PeekChar();
	EXPECT_EQ(ch1, ch2);

	// Position unchanged
	const auto posBefore = this->mEncodedStreamReader->GetPosition();
	(void)this->mEncodedStreamReader->PeekChar();
	EXPECT_EQ(posBefore, this->mEncodedStreamReader->GetPosition());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldReadCharByChar)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"ABC");

	EXPECT_EQ(static_cast<TypeParam>(U'A'), this->mEncodedStreamReader->ReadChar());
	EXPECT_EQ(static_cast<TypeParam>(U'B'), this->mEncodedStreamReader->ReadChar());
	EXPECT_EQ(static_cast<TypeParam>(U'C'), this->mEncodedStreamReader->ReadChar());
	EXPECT_FALSE(this->mEncodedStreamReader->ReadChar().has_value());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldReadAllViaReadChar)
{
	constexpr size_t chunkSize = 32;
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"Съешь ещё этих мягких французских булок, да выпей чаю"
		U"Широкая электрификация южных губерний даст мощный толчок подъёму сельского хозяйства.", chunkSize);
	EXPECT_EQ(this->mExpectedString, this->ReadAllCharByChar());
}

//------------------------------------------------------------------------------
// Large data
//------------------------------------------------------------------------------

TYPED_TEST(EncodedStreamReaderTest, ShouldReadLargeDataAcrossMultipleChunks)
{
	std::u32string largeStr;
	largeStr.reserve(200);
	for (int i = 0; i < 200; ++i)
	{
		largeStr += U'А' + (i % 32);
	}
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(largeStr);
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldCompactRawBufferOnTrim)
{
	constexpr size_t chunkSize = 32;
	std::u32string source;
	source.reserve(200);
	for (int i = 0; i < 200; ++i) {
		source += U'A' + (i % 52);
	}
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(source, chunkSize);

	const auto inputSize = this->mInputString.size();
	this->ReadAll();
	// Manual trim compacts buffers, keeping them bounded
	this->mEncodedStreamReader->TrimConsumedData();
	EXPECT_LE(ReaderAccess::GetRawBufferSize(*this->mEncodedStreamReader), chunkSize * 2);
	if constexpr (std::is_same_v<TypeParam, char>)
	{
		// Raw mode: no decoded buffer, raw buffer must be compacted
		EXPECT_EQ(inputSize, this->mEncodedStreamReader->GetPosition());
		EXPECT_EQ(0, ReaderAccess::GetDecodedBufferSize(*this->mEncodedStreamReader));
	}
	else
	{
		// Decoded mode: both buffers must be compacted
		EXPECT_LE(ReaderAccess::GetDecodedBufferSize(*this->mEncodedStreamReader), chunkSize * 2);
	}
}

TYPED_TEST(EncodedStreamReaderTest, ShouldKeepPositionConsistentAfterTrimInRawMode)
{
	if constexpr (std::is_same_v<TypeParam, char>)
	{
		constexpr size_t chunkSize = 32;
		std::u32string source;
		source.reserve(200);
		for (int i = 0; i < 200; ++i) {
			source += U'A' + (i % 52);
		}
		this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(source, chunkSize);

		// Consume a bit more than one chunk, then trim
		const auto view = this->mEncodedStreamReader->PeekChars(100);
		this->mEncodedStreamReader->SkipChars(view.size());
		EXPECT_GT(ReaderAccess::GetRawBufferSize(*this->mEncodedStreamReader), chunkSize);

		this->mEncodedStreamReader->TrimConsumedData();
		EXPECT_EQ(view.size(), this->mEncodedStreamReader->GetPosition());
		EXPECT_LE(ReaderAccess::GetRawBufferSize(*this->mEncodedStreamReader), chunkSize * 2);

		// Continue reading from the trimmed position
		std::string result;
		while (true)
		{
			const auto nextView = this->mEncodedStreamReader->PeekChars(1);
			if (nextView.empty()) { break; }
			result.append(nextView.data(), nextView.size());
			this->mEncodedStreamReader->SkipChars(nextView.size());
		}
		EXPECT_EQ(this->mInputString.substr(view.size()), result);
	}
}

//------------------------------------------------------------------------------
// IsEnd tests
//------------------------------------------------------------------------------

TYPED_TEST(EncodedStreamReaderTest, ShouldReturnIsEndAfterFullRead)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"Hello");
	EXPECT_FALSE(this->mEncodedStreamReader->IsEnd());
	this->ReadAll();
	EXPECT_TRUE(this->mEncodedStreamReader->IsEnd());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldReturnIsEndFalseMidStream)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"Hello World");
	this->mEncodedStreamReader->SkipChars(5);
	EXPECT_FALSE(this->mEncodedStreamReader->IsEnd());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldReturnIsEndFalseBeforeAnyRead)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"Hello");
	EXPECT_FALSE(this->mEncodedStreamReader->IsEnd());
}

//------------------------------------------------------------------------------
// Stream EOF caching (fast path)
//------------------------------------------------------------------------------

TYPED_TEST(EncodedStreamReaderTest, ShouldSetStreamEofFlagWhenStreamExhausted)
{
	// Short stream is fully consumed during construction
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"Hello");
	EXPECT_TRUE(ReaderAccess::GetStreamEof(*this->mEncodedStreamReader));

	// Larger stream is not exhausted after the first chunk
	constexpr size_t chunkSize = 32;
	std::u32string source;
	source.reserve(100);
	for (char32_t c = U'A'; source.size() < 100; ++c) {
		source += c;
	}
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(source, chunkSize);
	EXPECT_FALSE(ReaderAccess::GetStreamEof(*this->mEncodedStreamReader));

	// Reading up to the end must set the cached flag
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
	EXPECT_TRUE(ReaderAccess::GetStreamEof(*this->mEncodedStreamReader));
}

TYPED_TEST(EncodedStreamReaderTest, ShouldResetStreamEofFlagOnSeekBackward)
{
	constexpr size_t chunkSize = 32;
	std::u32string source;
	source.reserve(100);
	for (char32_t c = U'A'; source.size() < 100; ++c) {
		source += c;
	}
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(source, chunkSize);

	EXPECT_EQ(this->mExpectedString, this->ReadAll());
	this->mEncodedStreamReader->TrimConsumedData();

	// After trim the reader is exhausted and positioned at the end of the stream
	ASSERT_GT(ReaderAccess::GetStreamOffset(*this->mEncodedStreamReader), 5u);
	ASSERT_TRUE(ReaderAccess::GetStreamEof(*this->mEncodedStreamReader));

	// Seeking back before the buffered window forces a re-read, which must clear the cached flag
	this->mEncodedStreamReader->SetPosition(5);
	EXPECT_FALSE(ReaderAccess::GetStreamEof(*this->mEncodedStreamReader));
	EXPECT_EQ(this->mExpectedString.substr(5), this->ReadAll());
}

//------------------------------------------------------------------------------
// Error handling
//------------------------------------------------------------------------------

TYPED_TEST(EncodedStreamReaderTest, ShouldSkipInvalidUtf8WithErrorMark)
{
	const std::string invalidUtf8("\xC0\xFFvalid");
	this->PrepareRawStream(invalidUtf8, Convert::Utf::UtfEncodingErrorPolicy::Skip);

	const auto result = this->ReadAll();

	if constexpr (std::is_same_v<TypeParam, char>)
	{
		// Raw mode: bytes pass through without validation
		EXPECT_EQ(7, result.size());
	}
	else
	{
		// Non-raw mode: 2-byte invalid sequence is replaced by error mark, "valid" is decoded
		EXPECT_EQ(6, result.size());
	}
}

TYPED_TEST(EncodedStreamReaderTest, ShouldNotThrowOnInvalidUtf8WhenPolicySkip)
{
	const std::string invalidUtf8("\xC0\xFF");
	this->PrepareRawStream(invalidUtf8, Convert::Utf::UtfEncodingErrorPolicy::Skip);

	EXPECT_NO_THROW(this->ReadAll());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldThrowOnInvalidUtf8WhenPolicyThrowError)
{
	const std::string invalidUtf8("\xC0\xFF");
	this->PrepareRawStream(invalidUtf8, Convert::Utf::UtfEncodingErrorPolicy::ThrowError);

	if constexpr (!std::is_same_v<TypeParam, char>)
	{
		EXPECT_THROW(this->ReadAll(), std::invalid_argument);
	}
}

//------------------------------------------------------------------------------
// Position tracking and seeking for valid multi-character groups
//------------------------------------------------------------------------------

TYPED_TEST(EncodedStreamReaderTest, ShouldTrackAndSeekUtf8NonBmpGroups)
{
	if constexpr (!std::is_same_v<TypeParam, char>)
	{
		this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"A\U0001F600B");
		std::vector<size_t> expectedPositions;
		if constexpr (sizeof(TypeParam) == sizeof(char16_t)) {
			expectedPositions = { 1, 1, 5, 6 };
		}
		else {
			expectedPositions = { 1, 5, 6 };
		}
		ASSERT_EQ(this->mExpectedString.size(), expectedPositions.size());
		for (size_t i = 0; i < expectedPositions.size(); ++i)
		{
			EXPECT_EQ(this->mExpectedString[i], this->mEncodedStreamReader->ReadChar());
			EXPECT_EQ(expectedPositions[i], this->mEncodedStreamReader->GetPosition());
		}
		EXPECT_EQ(this->mInputString.size(), this->mEncodedStreamReader->GetPosition());
		EXPECT_TRUE(this->mEncodedStreamReader->IsEnd());

		if constexpr (sizeof(TypeParam) == sizeof(char16_t))
		{
			// A partially consumed surrogate pair keeps the group start position.
			this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"A\U0001F600B");
			EXPECT_EQ(static_cast<TypeParam>(U'A'), this->mEncodedStreamReader->ReadChar());
			EXPECT_EQ(this->mExpectedString[1], this->mEncodedStreamReader->ReadChar());
			EXPECT_EQ(1u, this->mEncodedStreamReader->GetPosition());
			this->mEncodedStreamReader->SetPosition(this->mEncodedStreamReader->GetPosition());
			EXPECT_EQ(this->mExpectedString.substr(1), this->ReadAll());
			EXPECT_EQ(this->mInputString.size(), this->mEncodedStreamReader->GetPosition());
		}
	}
}

TYPED_TEST(EncodedStreamReaderTest, ShouldTrackUtf16MultibyteTargetGroups)
{
	const auto verifySource = [&](auto typeTag)
	{
		using TSourceUtf = typename decltype(typeTag)::type;
		this->template PrepareEncodedStreamReader<TSourceUtf>(U"A\u041F\u4E2DB");
		std::vector<size_t> expectedPositions;
		if constexpr (sizeof(TypeParam) == sizeof(char)) {
			expectedPositions = { 2, 2, 4, 4, 4, 6, 8 };
		}
		else {
			expectedPositions = { 2, 4, 6, 8 };
		}
		ASSERT_EQ(this->mExpectedString.size(), expectedPositions.size());
		for (size_t i = 0; i < expectedPositions.size(); ++i)
		{
			EXPECT_EQ(this->mExpectedString[i], this->mEncodedStreamReader->ReadChar());
			EXPECT_EQ(expectedPositions[i], this->mEncodedStreamReader->GetPosition());
		}
		EXPECT_EQ(this->mInputString.size(), this->mEncodedStreamReader->GetPosition());

		if constexpr (sizeof(TypeParam) == sizeof(char))
		{
			// A multi-byte UTF-8 character is one source group with several decoded chars.
			this->template PrepareEncodedStreamReader<TSourceUtf>(U"A\u041F\u4E2DB");
			EXPECT_EQ(static_cast<TypeParam>(U'A'), this->mEncodedStreamReader->ReadChar());
			EXPECT_EQ(this->mExpectedString[1], this->mEncodedStreamReader->ReadChar());
			EXPECT_EQ(2u, this->mEncodedStreamReader->GetPosition());
			this->mEncodedStreamReader->SetPosition(this->mEncodedStreamReader->GetPosition());
			EXPECT_EQ(this->mExpectedString.substr(1), this->ReadAll());
			EXPECT_EQ(this->mInputString.size(), this->mEncodedStreamReader->GetPosition());
		}
	};
	verifySource(UtfTypeTag<Convert::Utf::Utf16Le>{});
	verifySource(UtfTypeTag<Convert::Utf::Utf16Be>{});
}

TYPED_TEST(EncodedStreamReaderTest, ShouldTrackUtf32NonBmpGroups)
{
	const auto verifySource = [&](auto typeTag)
	{
		using TSourceUtf = typename decltype(typeTag)::type;
		this->template PrepareEncodedStreamReader<TSourceUtf>(U"A\U0001F600B");
		std::vector<size_t> expectedPositions;
		if constexpr (sizeof(TypeParam) == sizeof(char)) {
			expectedPositions = { 4, 4, 4, 4, 8, 12 };
		}
		else if constexpr (sizeof(TypeParam) == sizeof(char16_t)) {
			expectedPositions = { 4, 4, 8, 12 };
		}
		else {
			expectedPositions = { 4, 8, 12 };
		}
		ASSERT_EQ(this->mExpectedString.size(), expectedPositions.size());
		for (size_t i = 0; i < expectedPositions.size(); ++i)
		{
			EXPECT_EQ(this->mExpectedString[i], this->mEncodedStreamReader->ReadChar());
			EXPECT_EQ(expectedPositions[i], this->mEncodedStreamReader->GetPosition());
		}
		EXPECT_EQ(this->mInputString.size(), this->mEncodedStreamReader->GetPosition());
	};
	verifySource(UtfTypeTag<Convert::Utf::Utf32Le>{});
	verifySource(UtfTypeTag<Convert::Utf::Utf32Be>{});
}

TYPED_TEST(EncodedStreamReaderTest, ShouldTrackUtf16NonBmpGroupsForAllTargetWidths)
{
	const auto verifySource = [&](auto typeTag)
	{
		using TSourceUtf = typename decltype(typeTag)::type;
		this->template PrepareEncodedStreamReader<TSourceUtf>(U"A\U0001F600B");
		std::vector<size_t> expectedPositions;
		if constexpr (sizeof(TypeParam) == sizeof(char)) {
			expectedPositions = { 2, 2, 2, 2, 6, 8 };
		}
		else if constexpr (sizeof(TypeParam) == sizeof(char16_t)) {
			expectedPositions = { 2, 4, 6, 8 };
		}
		else {
			expectedPositions = { 2, 6, 8 };
		}
		ASSERT_EQ(this->mExpectedString.size(), expectedPositions.size());
		for (size_t i = 0; i < expectedPositions.size(); ++i)
		{
			EXPECT_EQ(this->mExpectedString[i], this->mEncodedStreamReader->ReadChar());
			EXPECT_EQ(expectedPositions[i], this->mEncodedStreamReader->GetPosition());
		}
		EXPECT_EQ(this->mInputString.size(), this->mEncodedStreamReader->GetPosition());
	};
	verifySource(UtfTypeTag<Convert::Utf::Utf16Le>{});
	verifySource(UtfTypeTag<Convert::Utf::Utf16Be>{});
}

TYPED_TEST(EncodedStreamReaderTest, ShouldTrimPartiallyConsumedGroup)
{
	if constexpr (sizeof(TypeParam) == sizeof(char))
	{
		const auto verifySource = [&](auto typeTag)
		{
			using TSourceUtf = typename decltype(typeTag)::type;
			std::u32string source = U"A";
			source.append(39, static_cast<char32_t>(0x0410));
			this->template PrepareEncodedStreamReader<TSourceUtf>(source, this->DefaultChunkSize);
			ASSERT_GE(this->mEncodedStreamReader->PeekChars(70).size(), 70u);
			this->mEncodedStreamReader->SkipChars(64);
			EXPECT_EQ(64u, this->mEncodedStreamReader->GetPosition());
			this->mEncodedStreamReader->TrimConsumedData();
			EXPECT_EQ(64u, this->mEncodedStreamReader->GetPosition());

			EXPECT_EQ(this->mExpectedString[64], this->mEncodedStreamReader->ReadChar());
			EXPECT_EQ(66u, this->mEncodedStreamReader->GetPosition());
			EXPECT_EQ(this->mExpectedString.substr(65), this->ReadAll());
			EXPECT_EQ(this->mInputString.size(), this->mEncodedStreamReader->GetPosition());
		};
		verifySource(UtfTypeTag<Convert::Utf::Utf16Le>{});
		verifySource(UtfTypeTag<Convert::Utf::Utf16Be>{});
	}
}

TYPED_TEST(EncodedStreamReaderTest, ShouldTrimPartiallyConsumedSurrogatePair)
{
	if constexpr (sizeof(TypeParam) == sizeof(char16_t))
	{
		const auto verifySource = [&](auto typeTag, bool addBom)
		{
			using TSourceUtf = typename decltype(typeTag)::type;
			const std::u32string source(40, static_cast<char32_t>(0x1F600));
			this->template PrepareEncodedStreamReader<TSourceUtf>(source, this->DefaultChunkSize, addBom);
			const size_t bomSize = addBom ? sizeof TSourceUtf::bom : 0;
			ASSERT_GE(this->mEncodedStreamReader->PeekChars(70).size(), 70u);
			this->mEncodedStreamReader->SkipChars(65);
			EXPECT_EQ(bomSize + 128u, this->mEncodedStreamReader->GetPosition());
			this->mEncodedStreamReader->TrimConsumedData();
			EXPECT_EQ(bomSize + 128u, this->mEncodedStreamReader->GetPosition());

			EXPECT_EQ(this->mExpectedString[65], this->mEncodedStreamReader->ReadChar());
			EXPECT_EQ(bomSize + 132u, this->mEncodedStreamReader->GetPosition());
			EXPECT_EQ(this->mExpectedString.substr(66), this->ReadAll());
			EXPECT_EQ(this->mInputString.size(), this->mEncodedStreamReader->GetPosition());
		};
		verifySource(UtfTypeTag<Convert::Utf::Utf8>{}, false);
		verifySource(UtfTypeTag<Convert::Utf::Utf32Le>{}, true);
		verifySource(UtfTypeTag<Convert::Utf::Utf32Be>{}, true);
	}
}

TYPED_TEST(EncodedStreamReaderTest, ShouldReadValidSequencesCrossingChunkBoundary)
{
	const std::u32string utf8Sources[] = {
		U"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\U0001F600B",
		U"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\u041FB",
		U"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\u4E2DB"
	};
	for (const auto& source : utf8Sources)
	{
		this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(source, this->DefaultChunkSize);
		EXPECT_EQ(this->mExpectedString, this->ReadAll());
		EXPECT_EQ(this->mInputString.size(), this->mEncodedStreamReader->GetPosition());
	}

	const auto verifyUtf16 = [&](auto typeTag)
	{
		using TSourceUtf = typename decltype(typeTag)::type;
		const std::u32string source = U"AAAAAAAAAAAAAAA\U0001F600B";
		this->template PrepareEncodedStreamReader<TSourceUtf>(source, this->DefaultChunkSize);
		EXPECT_EQ(this->mExpectedString, this->ReadAll());
		EXPECT_EQ(this->mInputString.size(), this->mEncodedStreamReader->GetPosition());
	};
	verifyUtf16(UtfTypeTag<Convert::Utf::Utf16Le>{});
	verifyUtf16(UtfTypeTag<Convert::Utf::Utf16Be>{});
}

TYPED_TEST(EncodedStreamReaderTest, ShouldSkipBomOnSetPositionZero)
{
	const auto verifySource = [&](auto typeTag)
	{
		using TSourceUtf = typename decltype(typeTag)::type;
		this->template PrepareEncodedStreamReader<TSourceUtf>(U"AB", this->DefaultChunkSize, true);
		const size_t bomSize = sizeof TSourceUtf::bom;
		EXPECT_EQ(bomSize, this->mEncodedStreamReader->GetPosition());
		EXPECT_EQ(static_cast<TypeParam>(U'A'), this->mEncodedStreamReader->ReadChar());
		this->mEncodedStreamReader->SetPosition(0);
		EXPECT_EQ(bomSize, this->mEncodedStreamReader->GetPosition());
		this->mEncodedStreamReader->SetPosition(1);
		EXPECT_EQ(bomSize, this->mEncodedStreamReader->GetPosition());
		EXPECT_EQ(this->mExpectedString, this->ReadAll());
		EXPECT_EQ(this->mInputString.size(), this->mEncodedStreamReader->GetPosition());
	};
	verifySource(UtfTypeTag<Convert::Utf::Utf8>{});
	verifySource(UtfTypeTag<Convert::Utf::Utf16Le>{});
	verifySource(UtfTypeTag<Convert::Utf::Utf16Be>{});
	verifySource(UtfTypeTag<Convert::Utf::Utf32Le>{});
	verifySource(UtfTypeTag<Convert::Utf::Utf32Be>{});
}

TYPED_TEST(EncodedStreamReaderTest, ShouldRestartFromBomAfterTrim)
{
	const std::u32string source(40, static_cast<char32_t>(0x0410));
	const auto verifySource = [&](auto typeTag)
	{
		using TSourceUtf = typename decltype(typeTag)::type;
		this->template PrepareEncodedStreamReader<TSourceUtf>(source, this->DefaultChunkSize, true);
		EXPECT_EQ(this->mExpectedString, this->ReadAll());
		this->mEncodedStreamReader->TrimConsumedData();
		const size_t bomSize = sizeof TSourceUtf::bom;
		EXPECT_GT(ReaderAccess::GetStreamOffset(*this->mEncodedStreamReader), bomSize);

		this->mEncodedStreamReader->SetPosition(0);
		EXPECT_EQ(bomSize, this->mEncodedStreamReader->GetPosition());
		EXPECT_EQ(this->mExpectedString, this->ReadAll());
		EXPECT_EQ(this->mInputString.size(), this->mEncodedStreamReader->GetPosition());
	};
	verifySource(UtfTypeTag<Convert::Utf::Utf8>{});
	verifySource(UtfTypeTag<Convert::Utf::Utf16Le>{});
	verifySource(UtfTypeTag<Convert::Utf::Utf16Be>{});
	verifySource(UtfTypeTag<Convert::Utf::Utf32Le>{});
	verifySource(UtfTypeTag<Convert::Utf::Utf32Be>{});
}

TYPED_TEST(EncodedStreamReaderTest, ShouldClampSkipCharsPastEndInAllModes)
{
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"Hi");
	this->mEncodedStreamReader->SkipChars(100);
	EXPECT_TRUE(this->mEncodedStreamReader->PeekChars(1).empty());
	EXPECT_TRUE(this->mEncodedStreamReader->IsEnd());
	EXPECT_NO_THROW(this->mEncodedStreamReader->TrimConsumedData());
	EXPECT_EQ(this->mInputString.size(), this->mEncodedStreamReader->GetPosition());

	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(U"Hi");
	this->mEncodedStreamReader->SkipChars((std::numeric_limits<size_t>::max)());
	EXPECT_TRUE(this->mEncodedStreamReader->PeekChars(1).empty());
	EXPECT_TRUE(this->mEncodedStreamReader->IsEnd());
	EXPECT_EQ(this->mInputString.size(), this->mEncodedStreamReader->GetPosition());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldHandleCustomErrorMarkWithTrim)
{
	if constexpr (std::is_same_v<TypeParam, char>)
	{
		std::string raw;
		raw.push_back('A');
		raw.push_back('\0');
		for (size_t i = 0; i < 64; ++i)
		{
			raw.push_back('\0');
			raw.push_back(static_cast<char>(0xDC));
		}
		const char* errorMarks[] = { "\xF0\x9F\x98\x80", "XY" };
		const size_t markSizes[] = { 4u, 2u };
		for (size_t markIndex = 0; markIndex < 2; ++markIndex)
		{
			this->PrepareRawStream(raw, Convert::Utf::UtfEncodingErrorPolicy::Skip,
				this->DefaultChunkSize, errorMarks[markIndex]);
			const auto result = this->ReadAll();
			EXPECT_EQ(1u + 64u * markSizes[markIndex], result.size());
			EXPECT_NO_THROW(this->mEncodedStreamReader->TrimConsumedData());
			EXPECT_LE(ReaderAccess::GetRawBufferSize(*this->mEncodedStreamReader), this->DefaultChunkSize * 2);
			EXPECT_LE(ReaderAccess::GetDecodedBufferSize(*this->mEncodedStreamReader), this->DefaultChunkSize * 2);
		}

		std::string zeroOutputRaw;
		for (size_t i = 0; i < 40; ++i)
		{
			zeroOutputRaw.push_back('A');
			zeroOutputRaw.push_back('\0');
		}
		zeroOutputRaw.push_back('\0');
		zeroOutputRaw.push_back(static_cast<char>(0xDC));
		const char* zeroOutputMarks[] = { nullptr, "" };
		for (const char* errorMark : zeroOutputMarks)
		{
			this->PrepareRawStream(zeroOutputRaw, Convert::Utf::UtfEncodingErrorPolicy::Skip,
				this->DefaultChunkSize, errorMark);
			const auto result = this->ReadAll();
			EXPECT_EQ(40u, result.size());
			EXPECT_NO_THROW(this->mEncodedStreamReader->TrimConsumedData());
			EXPECT_LE(ReaderAccess::GetRawBufferSize(*this->mEncodedStreamReader), this->DefaultChunkSize * 2);
			EXPECT_LE(ReaderAccess::GetDecodedBufferSize(*this->mEncodedStreamReader), this->DefaultChunkSize * 2);
		}
	}
}

namespace
{
	template <typename TSourceUtf>
	std::string BuildRawStreamWithTail(std::u32string_view prefix, const std::string& tailBytes, bool withBom)
	{
		using source_char_type = typename TSourceUtf::char_type;
		std::basic_string<source_char_type> encodedPrefix;
		TSourceUtf::Encode(prefix.cbegin(), prefix.cend(), encodedPrefix);
		std::string raw;
		if (withBom) {
			raw.append(TSourceUtf::bom, sizeof TSourceUtf::bom);
		}
		raw.append(reinterpret_cast<const char*>(encodedPrefix.data()), encodedPrefix.size() * sizeof(source_char_type));
		raw.append(tailBytes);
		return raw;
	}
}

TYPED_TEST(EncodedStreamReaderTest, ShouldHandleTruncatedUtf8SequenceAtEndOfStream)
{
	const std::string raw("\xF0\x9F", 2);
	if constexpr (std::is_same_v<TypeParam, char>)
	{
		this->PrepareRawStream(raw);
		EXPECT_EQ(raw, this->ReadAll());
		EXPECT_TRUE(this->mEncodedStreamReader->IsEnd());
	}
	else
	{
		const std::basic_string<TypeParam> expected(Convert::Utf::Detail::GetDefaultErrorMark<TypeParam>());
		this->PrepareRawStream(raw);
		EXPECT_EQ(expected, this->ReadAll());
		EXPECT_TRUE(this->mEncodedStreamReader->IsEnd());

		this->PrepareRawStream(raw);
		EXPECT_EQ(expected, this->ReadAllCharByChar());
		EXPECT_TRUE(this->mEncodedStreamReader->IsEnd());

		this->PrepareRawStream(raw, Convert::Utf::UtfEncodingErrorPolicy::ThrowError);
		EXPECT_THROW(this->ReadAll(), std::invalid_argument);

		this->PrepareRawStream(raw, Convert::Utf::UtfEncodingErrorPolicy::Skip, this->DefaultChunkSize, nullptr);
		EXPECT_TRUE(this->ReadAll().empty());
		EXPECT_TRUE(this->mEncodedStreamReader->IsEnd());
	}
}

TYPED_TEST(EncodedStreamReaderTest, ShouldHandleTruncatedSourceUnitAtEndOfStream)
{
	const auto verify = [this](auto sourceTag, const std::string& tailBytes)
	{
		using TSourceUtf = typename decltype(sourceTag)::type;
		const auto raw = BuildRawStreamWithTail<TSourceUtf>(U"A", tailBytes, true);
		std::basic_string<TypeParam> expected = Convert::To<std::basic_string<TypeParam>>(std::u32string_view(U"A"));
		expected.append(Convert::Utf::Detail::GetDefaultErrorMark<TypeParam>());

		this->PrepareRawStream(raw);
		EXPECT_EQ(expected, this->ReadAll());
		EXPECT_TRUE(this->mEncodedStreamReader->IsEnd());

		this->PrepareRawStream(raw);
		EXPECT_EQ(expected, this->ReadAllCharByChar());
		EXPECT_TRUE(this->mEncodedStreamReader->IsEnd());

		this->PrepareRawStream(raw, Convert::Utf::UtfEncodingErrorPolicy::ThrowError);
		EXPECT_THROW(this->ReadAll(), std::invalid_argument);
	};

	verify(UtfTypeTag<Convert::Utf::Utf16Le>{}, std::string("\x00\xD8", 2));
	verify(UtfTypeTag<Convert::Utf::Utf16Be>{}, std::string("\xD8\x00", 2));
	verify(UtfTypeTag<Convert::Utf::Utf16Le>{}, std::string("\x00", 1));
	verify(UtfTypeTag<Convert::Utf::Utf16Be>{}, std::string("\x00", 1));
	verify(UtfTypeTag<Convert::Utf::Utf32Le>{}, std::string("\x00\x00", 2));
	verify(UtfTypeTag<Convert::Utf::Utf32Be>{}, std::string("\x00\x00", 2));
}

TYPED_TEST(EncodedStreamReaderTest, ShouldDiscardTruncatedTailWithNullErrorMark)
{
	const std::string raw = BuildRawStreamWithTail<Convert::Utf::Utf16Le>(U"", std::string("\x00\xD8", 2), true);
	this->PrepareRawStream(raw, Convert::Utf::UtfEncodingErrorPolicy::Skip, this->DefaultChunkSize, nullptr);
	EXPECT_TRUE(this->ReadAll().empty());
	EXPECT_TRUE(this->mEncodedStreamReader->IsEnd());

	this->PrepareRawStream(raw, Convert::Utf::UtfEncodingErrorPolicy::Skip, this->DefaultChunkSize, nullptr);
	EXPECT_FALSE(this->mEncodedStreamReader->ReadChar().has_value());
	EXPECT_TRUE(this->mEncodedStreamReader->IsEnd());
}

TYPED_TEST(EncodedStreamReaderTest, ShouldLimitRawBufferForZeroOutputInvalidMultiChunkStream)
{
	constexpr size_t chunkSize = 32;
	std::string raw;
	if constexpr (std::is_same_v<TypeParam, char>)
	{
		raw.push_back(static_cast<char>(0xFF));
		raw.push_back(static_cast<char>(0xFE));
		for (size_t i = 0; i < chunkSize * 4; ++i)
		{
			raw.push_back('\0');
			raw.push_back(static_cast<char>(0xDC));
		}
	}
	else
	{
		raw.assign(chunkSize * 8, static_cast<char>(0x80));
	}
	this->PrepareRawStream(raw, Convert::Utf::UtfEncodingErrorPolicy::Skip, chunkSize, nullptr);
	EXPECT_TRUE(this->mEncodedStreamReader->PeekChars(1).empty());
	EXPECT_TRUE(this->mEncodedStreamReader->IsEnd());
	EXPECT_LE(ReaderAccess::GetRawBufferSize(*this->mEncodedStreamReader), chunkSize * 2);
	EXPECT_LE(ReaderAccess::GetDecodedBufferSize(*this->mEncodedStreamReader), chunkSize * 2);
}

TYPED_TEST(EncodedStreamReaderTest, ShouldLimitBuffersWhenEveryChunkSplitsSequence)
{
	constexpr size_t chunkSize = 32;

	std::u32string utf8Source(30, U'A');
	utf8Source.append(64, static_cast<char32_t>(0x1F600));
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(utf8Source, chunkSize);
	auto view = this->mEncodedStreamReader->PeekChars(1);
	ASSERT_FALSE(view.empty());
	EXPECT_LE(ReaderAccess::GetRawBufferSize(*this->mEncodedStreamReader), chunkSize * 2);
	EXPECT_LE(ReaderAccess::GetDecodedBufferSize(*this->mEncodedStreamReader), chunkSize * 2);
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
	EXPECT_EQ(this->mInputString.size(), this->mEncodedStreamReader->GetPosition());
	EXPECT_TRUE(this->mEncodedStreamReader->IsEnd());

	std::u32string utf16Source(15, U'A');
	utf16Source.append(64, static_cast<char32_t>(0x1F600));
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf16Le>(utf16Source, chunkSize);
	view = this->mEncodedStreamReader->PeekChars(1);
	ASSERT_FALSE(view.empty());
	EXPECT_LE(ReaderAccess::GetRawBufferSize(*this->mEncodedStreamReader), chunkSize * 2);
	EXPECT_LE(ReaderAccess::GetDecodedBufferSize(*this->mEncodedStreamReader), chunkSize * 2);
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
	EXPECT_EQ(this->mInputString.size(), this->mEncodedStreamReader->GetPosition());
	EXPECT_TRUE(this->mEncodedStreamReader->IsEnd());

	this->template PrepareEncodedStreamReader<Convert::Utf::Utf8>(utf8Source, chunkSize, false,
		Convert::Utf::UtfEncodingErrorPolicy::ThrowError);
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
	EXPECT_EQ(this->mInputString.size(), this->mEncodedStreamReader->GetPosition());
	this->template PrepareEncodedStreamReader<Convert::Utf::Utf16Le>(utf16Source, chunkSize, false,
		Convert::Utf::UtfEncodingErrorPolicy::ThrowError);
	EXPECT_EQ(this->mExpectedString, this->ReadAll());
	EXPECT_EQ(this->mInputString.size(), this->mEncodedStreamReader->GetPosition());
}
