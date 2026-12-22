/*******************************************************************************
* Copyright (C) 2018-2024 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include "bitserializer/msgpack_archive.h"
#include "common/binary_stream_reader.h"


namespace BitSerializer::MsgPack::Detail
{
	class MsgPackStringReader final : public IMsgPackReader
	{
	public:
		MsgPackStringReader(std::string_view inputData, const SerializationOptions& serializationOptions) noexcept;

		[[nodiscard]] size_t GetPosition() const noexcept override { return mPos; }
		void SetPosition(size_t pos) override;
		[[nodiscard]] ValueType ReadValueType() override;
		[[nodiscard]] bool IsEnd() const noexcept override { return mPos == mInputData.size(); }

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

		SerializationResult ReadValue(std::string_view& value) override;

		SerializationResult ReadValue(BinTimestamp& timestamp) override;

		SerializationResult ReadValue(MsgPackArchiveTraits::raw_type& value) override;

		SerializationResult ReadArraySize(size_t& arraySize) override;
		SerializationResult ReadMapSize(size_t& mapSize) override;

		SerializationResult ReadBinarySize(size_t& binarySize) override;
		char ReadBinary() override;

		void SkipValue() override;

	private:
		size_t mPos = 0;
		std::string_view mInputData;
		const SerializationOptions& mSerializationOptions;
	};

	class MsgPackStreamReader final : public IMsgPackReader
	{
	public:
		MsgPackStreamReader(std::istream& inputStream, const SerializationOptions& serializationOptions) noexcept;

		[[nodiscard]] size_t GetPosition() const noexcept override {
			return mBinaryStreamReader.GetPosition();
		}
		void SetPosition(size_t pos) override {
			mBinaryStreamReader.SetPosition(pos);
		}
		[[nodiscard]] bool IsEnd() const noexcept override {
			return mBinaryStreamReader.IsEnd();
		}

		[[nodiscard]] ValueType ReadValueType() override;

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

		SerializationResult ReadValue(std::string_view& value) override;

		SerializationResult ReadValue(BinTimestamp& timestamp) override;

		SerializationResult ReadValue(MsgPackArchiveTraits::raw_type& value) override;

		SerializationResult ReadArraySize(size_t& arraySize) override;
		SerializationResult ReadMapSize(size_t& mapSize) override;

		SerializationResult ReadBinarySize(size_t& binarySize) override;
		char ReadBinary() override;

		void SkipValue() override;

	private:
		BitSerializer::Detail::BinaryStreamReader mBinaryStreamReader;
		const SerializationOptions& mSerializationOptions;
		std::string mBuffer;
	};
}
