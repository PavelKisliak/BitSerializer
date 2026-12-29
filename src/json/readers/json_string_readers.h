/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include "bitserializer/json_archive.h"
#include "common/key_buffer_stack.h"


namespace BitSerializer::Json::Detail
{
	// This reader is an internal implementation detail, used only inside the library (unit tests
	// compile the implementation directly), so it's deliberately not exported from the DLL.
	// Marking the class BITSERIALIZER_API would trigger MSVC C4251/C4910 and GCC -Wattributes.
	template <ArchiveType TFormat>
	class JsonStringReader final : public IJsonReader
	{
		static_assert(TFormat == ArchiveType::Json || TFormat == ArchiveType::Jsonc, "BitSerializer. The specified archive type is not supported by the JSON reader");

	public:
		static constexpr bool is_stream_based = false;

		JsonStringReader(std::string_view inputData) noexcept;

		JsonStringReader(const JsonStringReader&) = delete;
		JsonStringReader(JsonStringReader&&) = delete;
		JsonStringReader& operator=(const JsonStringReader&) = delete;
		JsonStringReader& operator=(JsonStringReader&&) = delete;

		[[nodiscard]] size_t GetPosition() const noexcept override { return mPos; }
		void SetPosition(size_t pos) override;
		[[nodiscard]] size_t GetLineNumber() const noexcept override { return mLineNumber; }
		[[nodiscard]] bool IsEnd() const override { return mPos == mInputData.size(); }
		void VerifyEnd() override;

		void ReadKey(std::string_view& key) override;

		SerializationResult ReadValue(std::nullptr_t&) override;
		SerializationResult ReadValue(bool& value) override;

		SerializationResult ReadValue(uint8_t& value) override;
		SerializationResult ReadValue(uint16_t& value) override;
		SerializationResult ReadValue(uint32_t& value) override;
		SerializationResult ReadValue(uint64_t& value) override;

		SerializationResult ReadValue(char& value) override;
		SerializationResult ReadValue(int8_t& value) override;
		SerializationResult ReadValue(int16_t& value) override;
		SerializationResult ReadValue(int32_t& value) override;
		SerializationResult ReadValue(int64_t& value) override;

		SerializationResult ReadValue(float& value) override;
		SerializationResult ReadValue(double& value) override;
		SerializationResult ReadValue(long double& value) override;

		SerializationResult ReadValue(std::string_view& value) override;
		SerializationResult ReadValue(std::string& value) override;

		SerializationResult ReadRawValue(std::string& value) override;

		[[nodiscard]] ValueType ReadValueType() override;

		void SkipValue() override;

		void ReadValueSeparator() override;

		SerializationResult OpenArray() override;
		bool IsArrayEnd() override;
		void CloseArray(bool expectedComma) override;

		SerializationResult OpenObject() override;
		bool IsObjectEnd() override;
		void CloseObject(bool expectedComma) override;

	private:
		size_t mPos = 0;
		size_t mLineNumber = 1;
		std::string_view mInputData;
		BitSerializer::Detail::KeyBufferStack mKeyBuffers;
		std::string mValueBuffer;
		std::string* mCurrentKeyBuffer = nullptr;
		size_t mObjectDepth = 0;
	};

	extern template class JsonStringReader<ArchiveType::Json>;
	extern template class JsonStringReader<ArchiveType::Jsonc>;
}
