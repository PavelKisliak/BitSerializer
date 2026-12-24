/*******************************************************************************
* Copyright (C) 2018-2025 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include "msgpack_readers.h"
#include "bitserializer/common/memory.h"

/*
-----------------------------------------------------------
Format name 	First byte(in binary) 	First byte(in hex)
-----------------------------------------------------------
positive fixint 0xxxxxxx				0x00 - 0x7f
fixmap 			1000xxxx 				0x80 - 0x8f
fixarray		1001xxxx 				0x90 - 0x9f
fixstr 			101xxxxx 				0xa0 - 0xbf
nil 			11000000 				0xc0
(never used)	11000001 				0xc1
false 			11000010 				0xc2
true 			11000011 				0xc3
bin 8 			11000100 				0xc4
bin 16 			11000101 				0xc5
bin 32 			11000110 				0xc6
ext 8 			11000111 				0xc7
ext 16 			11001000 				0xc8
ext 32 			11001001 				0xc9
float 32		11001010 				0xca
float 64		11001011 				0xcb
uint 8 			11001100 				0xcc
uint 16			11001101 				0xcd
uint 32			11001110 				0xce
uint 64			11001111 				0xcf
int 8 			11010000 				0xd0
int 16 			11010001 				0xd1
int 32 			11010010 				0xd2
int 64 			11010011 				0xd3
fixext 1		11010100 				0xd4
fixext 2		11010101 				0xd5
fixext 4		11010110 				0xd6
fixext 8		11010111 				0xd7
fixext 16 		11011000 				0xd8
str 8 			11011001 				0xd9
str 16 			11011010 				0xda
str 32 			11011011 				0xdb
array 16		11011100 				0xdc
array 32		11011101 				0xdd
map 16 			11011110 				0xde
map 32 			11011111 				0xdf
negative fixint 111xxxxx				0xe0 - 0xff
*/

namespace
{
	using namespace BitSerializer;
	using ValueType = MsgPack::Detail::ValueType;

	struct ByteCodeMetaInfo
	{
		ValueType Type = ValueType::Unknown;
		uint_fast8_t FixedSeq = 0;		// Size of fixed bytes sequence
		uint_fast8_t DataSize = 0;		// Size of data (like int, float, etc)
		uint_fast8_t ExtSize = 0;		// Number of bytes which is used for represent length of sequence like array or map
	};

	constexpr ValueType UInt = ValueType::UnsignedInteger;
	constexpr ValueType SInt = ValueType::SignedInteger;

	const ByteCodeMetaInfo ByteCodeTable[256] =
	{
		// Fixed positive int (0x0 - 0x7f)
		{ UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt },
		{ UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt },
		{ UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt },
		{ UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt },
		{ UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt },
		{ UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt },
		{ UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt },
		{ UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt },
		{ UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt },
		{ UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt },
		{ UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt },
		{ UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt },
		{ UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt },
		{ UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt },
		{ UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt },
		{ UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt }, { UInt },

		// Fixed map 0x80 - 0x8f
		{ ValueType::Map, 0 }, { ValueType::Map, 1 }, { ValueType::Map, 2 }, { ValueType::Map, 3 },
		{ ValueType::Map, 4 }, { ValueType::Map, 5 }, { ValueType::Map, 6 }, { ValueType::Map, 7 },
		{ ValueType::Map, 8 }, { ValueType::Map, 9 }, { ValueType::Map, 10 }, { ValueType::Map, 11 },
		{ ValueType::Map, 12 }, { ValueType::Map, 13 }, { ValueType::Map, 14 }, { ValueType::Map, 15 },

		// Fixed array 0x90 - 0x9f
		{ ValueType::Array, 0 }, { ValueType::Array, 1 }, { ValueType::Array, 2 }, { ValueType::Array, 3 },
		{ ValueType::Array, 4 }, { ValueType::Array, 5 }, { ValueType::Array, 6 }, { ValueType::Array, 7 },
		{ ValueType::Array, 8 }, { ValueType::Array, 9 }, { ValueType::Array, 10 }, { ValueType::Array, 11 },
		{ ValueType::Array, 12 }, { ValueType::Array, 13 }, { ValueType::Array, 14 }, { ValueType::Array, 15 },

		// Fixed string (0xa0 - 0xbf)
		{ ValueType::String, 0 }, { ValueType::String, 1 }, { ValueType::String, 2 }, { ValueType::String, 3 },
		{ ValueType::String, 4 }, { ValueType::String, 5 }, { ValueType::String, 6 }, { ValueType::String, 7 },
		{ ValueType::String, 8 }, { ValueType::String, 9 }, { ValueType::String, 10 }, { ValueType::String, 11 },
		{ ValueType::String, 12 }, { ValueType::String, 13 }, { ValueType::String, 14 }, { ValueType::String, 15 },
		{ ValueType::String, 16 }, { ValueType::String, 17 }, { ValueType::String, 18 }, { ValueType::String, 19 },
		{ ValueType::String, 20 }, { ValueType::String, 21 }, { ValueType::String, 22 }, { ValueType::String, 23 },
		{ ValueType::String, 24 }, { ValueType::String, 25 }, { ValueType::String, 26 }, { ValueType::String, 27 },
		{ ValueType::String, 28 }, { ValueType::String, 29 }, { ValueType::String, 30 }, { ValueType::String, 31 },

		// Nil (0xc0)
		{ ValueType::Nil },

		// Never used (0xc1)
		{ ValueType::Unknown },

		// Boolean (false) 0xc2
		{ ValueType::Boolean },
		// Boolean (true) 0xc3
		{ ValueType::Boolean },

		// Binary 8 (0xc4)
		{ ValueType::BinaryArray, 0, 0, 1 },
		// Binary 16 (0xc5)
		{ ValueType::BinaryArray, 0, 0, 2 },
		// Binary 32 (0xc6)
		{ ValueType::BinaryArray, 0, 0, 4 },

		// ext 8 (0xc7)
		{ ValueType::Ext, 0, 1, 1 },
		// ext 16 (0xc8)
		{ ValueType::Ext, 0, 1, 2 },
		// ext 32 (0xc9)
		{ ValueType::Ext, 0, 1, 4 },

		// float 32 (0xca)
		{ ValueType::Float, 0, 4 },
		// double 64 (0xcb)
		{ ValueType::Double, 0, 8 },

		// uint 8 (0xcc)
		{ ValueType::UnsignedInteger, 0, 1 },
		// uint 16 (0xcd)
		{ ValueType::UnsignedInteger, 0, 2 },
		// uint 32 (0xce)
		{ ValueType::UnsignedInteger, 0, 4 },
		// uint 64 (0xcf)
		{ ValueType::UnsignedInteger, 0, 8 },

		// int 8 (0xd0)
		{ ValueType::SignedInteger, 0, 1 },
		// int 16 (0xd1)
		{ ValueType::SignedInteger, 0, 2 },
		// int 32 (0xd2)
		{ ValueType::SignedInteger, 0, 4 },
		// int 64 (0xd3)
		{ ValueType::SignedInteger, 0, 8 },

		// fixext 1 (0xd4)
		{ ValueType::Ext, 1, 1 },
		// fixext 2 (0xd5)
		{ ValueType::Ext, 2, 1 },
		// fixext 4 (0xd6)
		{ ValueType::Ext, 4, 1 },
		// fixext 8 (0xd7)
		{ ValueType::Ext, 8, 1 },
		// fixext 16 (0xd8)
		{ ValueType::Ext, 16, 1 },

		// str 8 (0xd9)
		{ ValueType::String, 0, 0, 1 },
		// str 16 (0xda)
		{ ValueType::String, 0, 0, 2 },
		// str 32 (0xdb)
		{ ValueType::String, 0, 0, 4 },

		// array 16 (0xdc)
		{ ValueType::Array, 0, 0, 2 },
		// array 32 (0xdd)
		{ ValueType::Array, 0, 0, 4 },

		// map 16 (0xde)
		{ ValueType::Map, 0, 0, 2 },
		// map 32 (0xdf)
		{ ValueType::Map, 0, 0, 4 },

		// Fixed negative int (0xe0 - 0xff)
		{ SInt }, { SInt }, { SInt }, { SInt }, { SInt }, { SInt }, { SInt }, { SInt },
		{ SInt }, { SInt }, { SInt }, { SInt }, { SInt }, { SInt }, { SInt }, { SInt },
		{ SInt }, { SInt }, { SInt }, { SInt }, { SInt }, { SInt }, { SInt }, { SInt },
		{ SInt }, { SInt }, { SInt }, { SInt }, { SInt }, { SInt }, { SInt }, { SInt }
	};

	struct ExtTypeInfo
	{
		MsgPack::Detail::ValueType ValueType = ValueType::Ext;
		uint_fast8_t DataOffset = 0;
		uint_fast32_t Size = 0;
		char ByteCode = 0;
		char ExtTypeCode = 0;
	};
}


//-----------------------------------------------------------------------------
// MsgPackStringReader
//-----------------------------------------------------------------------------
namespace
{
	template <typename T, std::enable_if_t<sizeof(T) == 1 && std::is_integral_v<T>, int> = 0>
	void GetValue(std::string_view inputData, size_t& pos, T& outValue)
	{
		if (pos < inputData.size())
		{
			outValue = static_cast<unsigned char>(inputData[pos++]);
		}
		else {
			throw ParsingException("Unexpected end of input archive", 0, pos);
		}
	}

	template <typename T, std::enable_if_t<sizeof(T) >= 2 && std::is_integral_v<T>, int> = 0>
	void GetValue(std::string_view inputData, size_t& pos, T& outValue)
	{
		if (pos + sizeof(T) <= inputData.size())
		{
			outValue = Memory::BigEndianToNative(*reinterpret_cast<const T*>(inputData.data() + pos));
			pos += sizeof(T);
		}
		else {
			throw ParsingException("Unexpected end of input archive", 0, pos);
		}
	}

	uint32_t ReadExtSize(uint_fast8_t extSizeBytesNum, std::string_view inputData, size_t pos)
	{
		if (extSizeBytesNum == 1)
		{
			uint8_t sz8;
			GetValue(inputData, pos, sz8);
			return sz8;
		}
		if (extSizeBytesNum == 2)
		{
			uint16_t sz16;
			GetValue(inputData, pos, sz16);
			return sz16;
		}
		if (extSizeBytesNum == 4)
		{
			uint32_t sz32;
			GetValue(inputData, pos, sz32);
			return sz32;
		}
		throw std::invalid_argument("Internal error: invalid range of 'extSizeBytesNum'");
	}

	void SkipValueImpl(std::string_view inputData, size_t& pos)
	{
		if (pos < inputData.size())
		{
			const auto& byteCodeInfo = ByteCodeTable[static_cast<uint_fast8_t>(inputData[pos++])];

			size_t size = byteCodeInfo.DataSize;
			uint32_t extSize = 0;
			if (byteCodeInfo.FixedSeq)
			{
				extSize += byteCodeInfo.FixedSeq;
			}
			else if (byteCodeInfo.ExtSize)
			{
				size += byteCodeInfo.ExtSize;
				extSize = ReadExtSize(byteCodeInfo.ExtSize, inputData, pos);
			}

			if (byteCodeInfo.Type == ValueType::String || byteCodeInfo.Type == ValueType::BinaryArray || byteCodeInfo.Type == ValueType::Ext)
			{
				size += extSize;
				extSize = 0;
			}

			if (pos + size <= inputData.size())
			{
				pos += size;
				if (extSize)
				{
					if (byteCodeInfo.Type == ValueType::Map)
					{
						for (uint32_t i = 0; i < extSize; ++i)
						{
							SkipValueImpl(inputData, pos);
							SkipValueImpl(inputData, pos);
						}
					}
					else if (byteCodeInfo.Type == ValueType::Array)
					{
						for (uint32_t i = 0; i < extSize; ++i)
						{
							SkipValueImpl(inputData, pos);
						}
					}
				}
				return;
			}
			throw ParsingException("Unexpected end of input archive", 0, pos);
		}
		throw ParsingException("No more values to read", 0, pos);
	}

	SerializationResult HandleMismatchedTypesPolicy(std::string_view inputData, size_t& pos, ValueType actualType, MismatchedTypesPolicy mismatchedTypesPolicy)
	{
		// Null value is excluded from MismatchedTypesPolicy processing
		if (actualType != ValueType::Nil && mismatchedTypesPolicy == MismatchedTypesPolicy::ThrowError)
		{
			throw SerializationException(SerializationErrorCode::MismatchedTypes,
				"The type of target field does not match the value being loaded");
		}
		SkipValueImpl(inputData, pos);
		return actualType == ValueType::Nil ? SerializationResult::Null : SerializationResult::Mismatch;
	}

	template <typename T>
	SerializationResult ReadInteger(std::string_view inputData, size_t& pos, T& outValue, const SerializationOptions& serializationOptions)
	{
		if (pos < inputData.size())
		{
			const auto byteCode = static_cast<uint_fast8_t>(inputData[pos]);
			if (byteCode < 0x80 || byteCode >= 0xE0)
			{
				++pos;
				return Detail::ConvertByPolicy(static_cast<int8_t>(byteCode), outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			if (byteCode == 0xCC)
			{
				++pos;
				uint8_t val;
				GetValue(inputData, pos, val);
				return Detail::ConvertByPolicy(val, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			if (byteCode == 0xCD)
			{
				++pos;
				uint16_t val;
				GetValue(inputData, pos, val);
				return Detail::ConvertByPolicy(val, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			if (byteCode == 0xCE)
			{
				++pos;
				uint32_t val;
				GetValue(inputData, pos, val);
				return Detail::ConvertByPolicy(val, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			if (byteCode == 0xCF)
			{
				++pos;
				uint64_t val;
				GetValue(inputData, pos, val);
				return Detail::ConvertByPolicy(val, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			if (byteCode == 0xD0)
			{
				++pos;
				int8_t val;
				GetValue(inputData, pos, val);
				return Detail::ConvertByPolicy(val, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			if (byteCode == 0xD1)
			{
				++pos;
				int16_t val;
				GetValue(inputData, pos, val);
				return Detail::ConvertByPolicy(val, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			if (byteCode == 0xD2)
			{
				++pos;
				int32_t val;
				GetValue(inputData, pos, val);
				return Detail::ConvertByPolicy(val, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			if (byteCode == 0xD3)
			{
				++pos;
				int64_t val;
				GetValue(inputData, pos, val);
				return Detail::ConvertByPolicy(val, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			// Read from boolean
			if (byteCode == 0xC2)
			{
				++pos;
				return Detail::ConvertByPolicy(0, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			if (byteCode == 0xC3)
			{
				++pos;
				return Detail::ConvertByPolicy(1, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			return HandleMismatchedTypesPolicy(inputData, pos, ByteCodeTable[static_cast<uint_fast8_t>(byteCode)].Type, serializationOptions.mismatchedTypesPolicy);
		}
		throw ParsingException("No more values to read", 0, pos);
	}

	bool ReadExtFamilyType(std::string_view inputData, size_t pos, ExtTypeInfo& extTypeInfo)
	{
		if (pos < inputData.size())
		{
			extTypeInfo.ByteCode = inputData[pos];
			const auto& metaInfo = ByteCodeTable[static_cast<uint8_t>(extTypeInfo.ByteCode)];
			if (metaInfo.Type != ValueType::Ext) {
				return false;
			}

			// Ext format family with fixed data size
			if (metaInfo.FixedSeq)
			{
				extTypeInfo.Size = metaInfo.FixedSeq;
				extTypeInfo.DataOffset = 1 + metaInfo.DataSize;
				if (pos + extTypeInfo.DataOffset < inputData.size())
				{
					extTypeInfo.ExtTypeCode = inputData[pos + 1];
					// Currently only timestamp is specified as extension type
					if (extTypeInfo.ExtTypeCode == '\xFF') {
						extTypeInfo.ValueType = ValueType::Timestamp;
					}
					return true;
				}
				throw ParsingException("Unexpected end of input archive", 0, pos);
			}

			// Ext format family with specified size
			if (metaInfo.ExtSize)
			{
				extTypeInfo.Size = ReadExtSize(metaInfo.ExtSize, inputData, pos + 1);
				extTypeInfo.DataOffset = 1 + metaInfo.DataSize + metaInfo.ExtSize;
				if (pos + extTypeInfo.DataOffset < inputData.size())
				{
					extTypeInfo.ExtTypeCode = inputData[pos + 1 + metaInfo.DataSize];
					// Currently only timestamp is specified as extension type
					if (extTypeInfo.ExtTypeCode == '\xFF') {
						extTypeInfo.ValueType = ValueType::Timestamp;
					}
					return true;
				}
				throw ParsingException("Unexpected end of input archive", 0, pos);
			}
			throw std::runtime_error("Internal error: invalid external type descriptor");
		}
		throw ParsingException("No more values to read", 0, pos);
	}
}

namespace BitSerializer::MsgPack::Detail
{
	MsgPackStringReader::MsgPackStringReader(std::string_view inputData, const SerializationOptions& serializationOptions) noexcept
		: mInputData(inputData)
		, mSerializationOptions(serializationOptions)
	{ }

	void MsgPackStringReader::SetPosition(size_t pos)
	{
		if (pos <= mInputData.size()) {
			mPos = pos;
		}
		else {
			throw std::invalid_argument("Internal error: position is out of range of input data");
		}
	}

	ValueType MsgPackStringReader::ReadValueType()
	{
		if (mPos < mInputData.size())
		{
			const char byteCode = mInputData[mPos];
			const auto& metaInfo = ByteCodeTable[static_cast<uint8_t>(byteCode)];
			if (metaInfo.Type == ValueType::Ext)
			{
				ExtTypeInfo extTypeInfo;
				ReadExtFamilyType(mInputData, mPos, extTypeInfo);
				return extTypeInfo.ValueType;
			}
			return metaInfo.Type;
		}
		throw ParsingException("No more values to read", 0, mPos);
	}

	SerializationResult MsgPackStringReader::ReadValue(std::nullptr_t&)
	{
		if (mPos < mInputData.size())
		{
			const auto ch = mInputData[mPos];
			if (ch == '\xC0')
			{
				++mPos;
				return SerializationResult::Value;
			}

			return HandleMismatchedTypesPolicy(mInputData, mPos, ReadValueType(), mSerializationOptions.mismatchedTypesPolicy);
		}
		throw ParsingException("No more values to read", 0, mPos);
	}

	SerializationResult MsgPackStringReader::ReadValue(bool& value)
	{
		return ReadInteger(mInputData, mPos, value, mSerializationOptions);
	}

	SerializationResult MsgPackStringReader::ReadValue(uint8_t& value)
	{
		return ReadInteger(mInputData, mPos, value, mSerializationOptions);
	}

	SerializationResult MsgPackStringReader::ReadValue(uint16_t& value)
	{
		return ReadInteger(mInputData, mPos, value, mSerializationOptions);
	}

	SerializationResult MsgPackStringReader::ReadValue(uint32_t& value)
	{
		return ReadInteger(mInputData, mPos, value, mSerializationOptions);
	}

	SerializationResult MsgPackStringReader::ReadValue(uint64_t& value)
	{
		return ReadInteger(mInputData, mPos, value, mSerializationOptions);
	}

	SerializationResult MsgPackStringReader::ReadValue(char& value)
	{
		return ReadInteger(mInputData, mPos, value, mSerializationOptions);
	}

	SerializationResult MsgPackStringReader::ReadValue(int8_t& value)
	{
		return ReadInteger(mInputData, mPos, value, mSerializationOptions);
	}

	SerializationResult MsgPackStringReader::ReadValue(int16_t& value)
	{
		return ReadInteger(mInputData, mPos, value, mSerializationOptions);
	}

	SerializationResult MsgPackStringReader::ReadValue(int32_t& value)
	{
		return ReadInteger(mInputData, mPos, value, mSerializationOptions);
	}

	SerializationResult MsgPackStringReader::ReadValue(int64_t& value)
	{
		return ReadInteger(mInputData, mPos, value, mSerializationOptions);
	}

	SerializationResult MsgPackStringReader::ReadValue(float& value)
	{
		if (mPos < mInputData.size())
		{
			const auto ch = mInputData[mPos];
			if (ch == '\xCA')
			{
				++mPos;
				uint32_t buf;
				GetValue(mInputData, mPos, buf);
				std::memcpy(&value, &buf, sizeof(uint32_t));
				return SerializationResult::Value;
			}
			if (ch == '\xCB')
			{
				++mPos;
				uint64_t buf;
				GetValue(mInputData, mPos, buf);
				double temp;
				std::memcpy(&temp, &buf, sizeof(uint64_t));
				return BitSerializer::Detail::ConvertByPolicy(temp, value, mSerializationOptions.mismatchedTypesPolicy, mSerializationOptions.overflowNumberPolicy);
			}

			return HandleMismatchedTypesPolicy(mInputData, mPos, ReadValueType(), mSerializationOptions.mismatchedTypesPolicy);
		}
		throw ParsingException("No more values to read", 0, mPos);
	}

	SerializationResult MsgPackStringReader::ReadValue(double& value)
	{
		if (mPos < mInputData.size())
		{
			const auto ch = mInputData[mPos];
			if (ch == '\xCB')
			{
				++mPos;
				uint64_t buf;
				GetValue(mInputData, mPos, buf);
				std::memcpy(&value, &buf, sizeof(uint64_t));
				return SerializationResult::Value;
			}
			if (ch == '\xCA')
			{
				++mPos;
				uint32_t buf;
				GetValue(mInputData, mPos, buf);
				float temp;
				std::memcpy(&temp, &buf, sizeof(uint32_t));
				value = static_cast<double>(temp);
				return SerializationResult::Value;
			}

			return HandleMismatchedTypesPolicy(mInputData, mPos, ReadValueType(), mSerializationOptions.mismatchedTypesPolicy);
		}
		throw ParsingException("No more values to read", 0, mPos);
	}

	SerializationResult MsgPackStringReader::ReadValue(std::string_view& value)
	{
		if (mPos < mInputData.size())
		{
			size_t size;
			const auto ch = mInputData[mPos];
			if ((static_cast<uint8_t>(ch) & 0b11100000u) == 0b10100000u)
			{
				size = static_cast<uint8_t>(ch) & 0b00011111u;
				++mPos;
			}
			else if (ch == '\xD9')
			{
				++mPos;
				uint8_t sz8;
				GetValue(mInputData, mPos, sz8);
				size = sz8;
			}
			else if (ch == '\xDA')
			{
				++mPos;
				uint16_t sz16;
				GetValue(mInputData, mPos, sz16);
				size = sz16;
			}
			else if (ch == '\xDB')
			{
				++mPos;
				uint32_t sz32;
				GetValue(mInputData, mPos, sz32);
				size = sz32;
			}
			else
			{
				return HandleMismatchedTypesPolicy(mInputData, mPos, ReadValueType(), mSerializationOptions.mismatchedTypesPolicy);
			}

			if (mPos + size <= mInputData.size())
			{
				value = std::string_view(mInputData.data() + mPos, size);
				mPos += size;
				return SerializationResult::Value;
			}
			throw ParsingException("Unexpected end of input archive", 0, mPos);
		}
		throw ParsingException("No more values to read", 0, mPos);
	}

	SerializationResult MsgPackStringReader::ReadValue(BinTimestamp& timestamp)
	{
		ExtTypeInfo extTypeInfo;
		if (ReadExtFamilyType(mInputData, mPos, extTypeInfo) && extTypeInfo.ExtTypeCode == '\xFF')
		{
			mPos += extTypeInfo.DataOffset;
			if (extTypeInfo.Size == 4)
			{
				uint32_t data32;
				GetValue(mInputData, mPos, data32);
				timestamp.seconds = data32;
				timestamp.nanoseconds = 0;
				return SerializationResult::Value;
			}
			if (extTypeInfo.Size == 8)
			{
				uint64_t data64;
				GetValue(mInputData, mPos, data64);
				timestamp.seconds = static_cast<int64_t>(data64 & 0x00000003FFFFFFFFul);
				timestamp.nanoseconds = static_cast<int32_t>(data64 >> 34u);
				return SerializationResult::Value;
			}
			if (extTypeInfo.Size == 12)
			{
				GetValue(mInputData, mPos, timestamp.seconds);
				GetValue(mInputData, mPos, timestamp.nanoseconds);
				return SerializationResult::Value;
			}
			throw SerializationException(SerializationErrorCode::ParsingError,
				"Invalid size of timestamp: " + Convert::ToString(extTypeInfo.Size));
		}
		return HandleMismatchedTypesPolicy(mInputData, mPos, ReadValueType(), mSerializationOptions.mismatchedTypesPolicy);
	}

	SerializationResult MsgPackStringReader::ReadValue(MsgPackArchiveTraits::raw_type& value)
	{
		const size_t startPos = mPos;
		SkipValueImpl(mInputData, mPos);
		const size_t size = mPos - startPos;
		auto& bytes = value.Get();
		bytes.resize(size);
		std::memcpy(bytes.data(), mInputData.data() + startPos, size);
		return SerializationResult::Value;
	}

	SerializationResult MsgPackStringReader::ReadArraySize(size_t& arraySize)
	{
		if (mPos < mInputData.size())
		{
			const auto ch = mInputData[mPos];
			if ((static_cast<uint8_t>(ch) & 0b11110000u) == 0b10010000u)
			{
				++mPos;
				arraySize = static_cast<uint8_t>(ch) & 0b00001111u;
				return SerializationResult::Value;
			}
			if (ch == '\xDC')
			{
				++mPos;
				uint16_t sz16;
				GetValue(mInputData, mPos, sz16);
				arraySize = sz16;
				return SerializationResult::Value;
			}
			if (ch == '\xDD')
			{
				++mPos;
				uint32_t sz32;
				GetValue(mInputData, mPos, sz32);
				arraySize = sz32;
				return SerializationResult::Value;
			}

			return HandleMismatchedTypesPolicy(mInputData, mPos, ReadValueType(), mSerializationOptions.mismatchedTypesPolicy);
		}
		throw ParsingException("No more values to read", 0, mPos);
	}

	SerializationResult MsgPackStringReader::ReadMapSize(size_t& mapSize)
	{
		if (mPos < mInputData.size())
		{
			const auto ch = mInputData[mPos];
			if ((static_cast<uint8_t>(ch) & 0b11110000u) == 0b10000000u)
			{
				++mPos;
				mapSize = static_cast<uint8_t>(ch) & 0b00001111u;
				return SerializationResult::Value;
			}
			if (ch == '\xDE')
			{
				++mPos;
				uint16_t sz16;
				GetValue(mInputData, mPos, sz16);
				mapSize = sz16;
				return SerializationResult::Value;
			}
			if (ch == '\xDF')
			{
				++mPos;
				uint32_t sz32;
				GetValue(mInputData, mPos, sz32);
				mapSize = sz32;
				return SerializationResult::Value;
			}

			return HandleMismatchedTypesPolicy(mInputData, mPos, ReadValueType(), mSerializationOptions.mismatchedTypesPolicy);
		}
		throw ParsingException("No more values to read", 0, mPos);
	}

	SerializationResult MsgPackStringReader::ReadBinarySize(size_t& binarySize)
	{
		if (mPos < mInputData.size())
		{
			const auto ch = mInputData[mPos];
			if (ch == '\xC4')
			{
				++mPos;
				uint8_t sz8;
				GetValue(mInputData, mPos, sz8);
				binarySize = sz8;
				return SerializationResult::Value;
			}
			if (ch == '\xC5')
			{
				++mPos;
				uint16_t sz16;
				GetValue(mInputData, mPos, sz16);
				binarySize = sz16;
				return SerializationResult::Value;
			}
			if (ch == '\xC6')
			{
				++mPos;
				uint32_t sz32;
				GetValue(mInputData, mPos, sz32);
				binarySize = sz32;
				return SerializationResult::Value;
			}
			return HandleMismatchedTypesPolicy(mInputData, mPos, ReadValueType(), mSerializationOptions.mismatchedTypesPolicy);
		}
		throw ParsingException("No more values to read", 0, mPos);
	}

	char MsgPackStringReader::ReadBinary()
	{
		if (mPos < mInputData.size())
		{
			return mInputData[mPos++];
		}
		throw ParsingException("No more values to read", 0, mPos);
	}

	void MsgPackStringReader::SkipValue()
	{
		SkipValueImpl(mInputData, mPos);
	}
}


//-----------------------------------------------------------------------------
// MsgPackStreamReader
//-----------------------------------------------------------------------------
namespace
{
	template <typename T, std::enable_if_t<sizeof(T) == 1 && std::is_integral_v<T>, int> = 0>
	void GetValue(Detail::BinaryStreamReader& binaryStreamReader, T& outValue)
	{
		if (const auto value = binaryStreamReader.ReadByte())
		{
			outValue = static_cast<unsigned char>(*value);
		}
		else {
			throw ParsingException("Unexpected end of input archive", 0, binaryStreamReader.GetPosition());
		}
	}

	template <typename T, std::enable_if_t<sizeof(T) >= 2 && std::is_integral_v<T>, int> = 0>
	void GetValue(Detail::BinaryStreamReader& binaryStreamReader, T& outValue)
	{
		if (const auto data = binaryStreamReader.ReadExactly(sizeof(T)); !data.empty())
		{
			outValue = Memory::BigEndianToNative(*reinterpret_cast<const T*>(data.data()));
		}
		else {
			throw ParsingException("Unexpected end of input archive", 0, binaryStreamReader.GetPosition());
		}
	}

	uint32_t ReadExtSize(Detail::BinaryStreamReader& binaryStreamReader, uint_fast8_t extSizeBytesNum)
	{
		if (extSizeBytesNum == 1)
		{
			uint8_t sz8;
			GetValue(binaryStreamReader, sz8);
			return sz8;
		}
		if (extSizeBytesNum == 2)
		{
			uint16_t sz16;
			GetValue(binaryStreamReader, sz16);
			return sz16;
		}
		if (extSizeBytesNum == 4)
		{
			uint32_t sz32;
			GetValue(binaryStreamReader, sz32);
			return sz32;
		}
		throw std::invalid_argument("Internal error: invalid range of 'extSizeBytesNum'");
	}

	void SkipValueImpl(Detail::BinaryStreamReader& binaryStreamReader)
	{
		if (const auto byteCode = binaryStreamReader.ReadByte())
		{
			const auto& byteCodeInfo = ByteCodeTable[static_cast<uint_fast8_t>(*byteCode)];

			size_t size = byteCodeInfo.DataSize;
			uint32_t extSize = 0;
			if (byteCodeInfo.FixedSeq)
			{
				extSize += byteCodeInfo.FixedSeq;
			}
			else if (byteCodeInfo.ExtSize)
			{
				extSize = ReadExtSize(binaryStreamReader, byteCodeInfo.ExtSize);
			}

			if (byteCodeInfo.Type == ValueType::String || byteCodeInfo.Type == ValueType::BinaryArray || byteCodeInfo.Type == ValueType::Ext)
			{
				size += extSize;
				extSize = 0;
			}

			if (size == 0 || binaryStreamReader.SetPosition(binaryStreamReader.GetPosition() + size))
			{
				if (extSize)
				{
					if (byteCodeInfo.Type == ValueType::Map)
					{
						for (uint32_t i = 0; i < extSize; ++i)
						{
							SkipValueImpl(binaryStreamReader);
							SkipValueImpl(binaryStreamReader);
						}
					}
					else if (byteCodeInfo.Type == ValueType::Array)
					{
						for (uint32_t i = 0; i < extSize; ++i)
						{
							SkipValueImpl(binaryStreamReader);
						}
					}
				}
				return;
			}
			throw ParsingException("Unexpected end of input archive", 0, binaryStreamReader.GetPosition());
		}
		throw ParsingException("No more values to read", 0, binaryStreamReader.GetPosition());
	}

	SerializationResult HandleMismatchedTypesPolicy(Detail::BinaryStreamReader& binaryStreamReader, ValueType actualType, MismatchedTypesPolicy mismatchedTypesPolicy)
	{
		// Null value is excluded from MismatchedTypesPolicy processing
		if (actualType != ValueType::Nil && mismatchedTypesPolicy == MismatchedTypesPolicy::ThrowError)
		{
			throw SerializationException(SerializationErrorCode::MismatchedTypes,
				"The type of target field does not match the value being loaded");
		}
		SkipValueImpl(binaryStreamReader);
		return actualType == ValueType::Nil ? SerializationResult::Null : SerializationResult::Mismatch;
	}

	template <typename T>
	SerializationResult ReadInteger(Detail::BinaryStreamReader& binaryStreamReader, T& outValue, const SerializationOptions& serializationOptions)
	{
		if (const auto optByteCode = binaryStreamReader.PeekByte())
		{
			const auto byteCode = static_cast<uint_fast8_t>(optByteCode.value());
			if (byteCode < 0x80 || byteCode >= 0xE0)
			{
				binaryStreamReader.GotoNextByte();
				return Detail::ConvertByPolicy(static_cast<int8_t>(byteCode), outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			if (byteCode == 0xCC)
			{
				binaryStreamReader.GotoNextByte();
				uint8_t val;
				GetValue(binaryStreamReader, val);
				return Detail::ConvertByPolicy(val, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			if (byteCode == 0xCD)
			{
				binaryStreamReader.GotoNextByte();
				uint16_t val;
				GetValue(binaryStreamReader, val);
				return Detail::ConvertByPolicy(val, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			if (byteCode == 0xCE)
			{
				binaryStreamReader.GotoNextByte();
				uint32_t val;
				GetValue(binaryStreamReader, val);
				return Detail::ConvertByPolicy(val, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			if (byteCode == 0xCF)
			{
				binaryStreamReader.GotoNextByte();
				uint64_t val;
				GetValue(binaryStreamReader, val);
				return Detail::ConvertByPolicy(val, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			if (byteCode == 0xD0)
			{
				binaryStreamReader.GotoNextByte();
				int8_t val;
				GetValue(binaryStreamReader, val);
				return Detail::ConvertByPolicy(val, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			if (byteCode == 0xD1)
			{
				binaryStreamReader.GotoNextByte();
				int16_t val;
				GetValue(binaryStreamReader, val);
				return Detail::ConvertByPolicy(val, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			if (byteCode == 0xD2)
			{
				binaryStreamReader.GotoNextByte();
				int32_t val;
				GetValue(binaryStreamReader, val);
				return Detail::ConvertByPolicy(val, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			if (byteCode == 0xD3)
			{
				binaryStreamReader.GotoNextByte();
				int64_t val;
				GetValue(binaryStreamReader, val);
				return Detail::ConvertByPolicy(val, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			// Read from boolean
			if (byteCode == 0xC2)
			{
				binaryStreamReader.GotoNextByte();
				return Detail::ConvertByPolicy(0, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			if (byteCode == 0xC3)
			{
				binaryStreamReader.GotoNextByte();
				return Detail::ConvertByPolicy(1, outValue, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}
			return HandleMismatchedTypesPolicy(binaryStreamReader, ByteCodeTable[byteCode].Type, serializationOptions.mismatchedTypesPolicy);
		}
		throw ParsingException("No more values to read", 0, binaryStreamReader.GetPosition());
	}

	bool ReadExtFamilyType(Detail::BinaryStreamReader& binaryStreamReader, ExtTypeInfo& extTypeInfo)
	{
		if (const auto byteCode = binaryStreamReader.PeekByte())
		{
			extTypeInfo.ByteCode = *byteCode;
			const auto& metaInfo = ByteCodeTable[static_cast<uint8_t>(extTypeInfo.ByteCode)];
			if (metaInfo.Type != ValueType::Ext) {
				return false;
			}

			// Ext format family with fixed data size
			const auto prevPos = binaryStreamReader.GetPosition();
			binaryStreamReader.GotoNextByte();
			if (metaInfo.FixedSeq)
			{
				extTypeInfo.Size = metaInfo.FixedSeq;
				extTypeInfo.DataOffset = 1 + metaInfo.DataSize;
				if (const auto extCode = binaryStreamReader.ReadByte())
				{
					extTypeInfo.ExtTypeCode = *extCode;
					// Currently only timestamp is specified as extension type
					if (extTypeInfo.ExtTypeCode == '\xFF') {
						extTypeInfo.ValueType = ValueType::Timestamp;
					}
					binaryStreamReader.SetPosition(prevPos);
					return true;
				}
				throw ParsingException("Unexpected end of input archive", 0, binaryStreamReader.GetPosition());
			}

			// Ext format family with specified size
			if (metaInfo.ExtSize)
			{
				extTypeInfo.Size = ReadExtSize(binaryStreamReader, metaInfo.ExtSize);
				extTypeInfo.DataOffset = 1 + metaInfo.DataSize + metaInfo.ExtSize;
				if (const auto extCode = binaryStreamReader.ReadByte())
				{
					extTypeInfo.ExtTypeCode = *extCode;
					// Currently only timestamp is specified as extension type
					if (extTypeInfo.ExtTypeCode == '\xFF') {
						extTypeInfo.ValueType = ValueType::Timestamp;
					}
					binaryStreamReader.SetPosition(prevPos);
					return true;
				}
				throw ParsingException("Unexpected end of input archive", 0, binaryStreamReader.GetPosition());
			}
			throw std::runtime_error("Internal error: invalid external type descriptor");
		}
		throw ParsingException("No more values to read", 0, binaryStreamReader.GetPosition());
	}
}

namespace BitSerializer::MsgPack::Detail
{
	MsgPackStreamReader::MsgPackStreamReader(std::istream& inputStream, const SerializationOptions& serializationOptions) noexcept
		: mBinaryStreamReader(inputStream)
		, mSerializationOptions(serializationOptions)
	{ }

	ValueType MsgPackStreamReader::ReadValueType()
	{
		if (const auto byteCode = mBinaryStreamReader.PeekByte())
		{
			const auto& metaInfo = ByteCodeTable[static_cast<uint8_t>(*byteCode)];
			if (metaInfo.Type == ValueType::Ext)
			{
				ExtTypeInfo extTypeInfo;
				ReadExtFamilyType(mBinaryStreamReader, extTypeInfo);
				return extTypeInfo.ValueType;
			}
			return metaInfo.Type;
		}
		throw ParsingException("No more values to read", 0, mBinaryStreamReader.GetPosition());
	}

	SerializationResult MsgPackStreamReader::ReadValue(std::nullptr_t&)
	{
		if (const auto byteCode = mBinaryStreamReader.PeekByte())
		{
			if (byteCode.value() == '\xC0')
			{
				mBinaryStreamReader.GotoNextByte();
				return SerializationResult::Value;
			}
			return HandleMismatchedTypesPolicy(mBinaryStreamReader, ByteCodeTable[static_cast<uint8_t>(*byteCode)].Type, mSerializationOptions.mismatchedTypesPolicy);
		}
		throw ParsingException("No more values to read", 0, mBinaryStreamReader.GetPosition());
	}

	SerializationResult MsgPackStreamReader::ReadValue(bool& value)
	{
		return ReadInteger(mBinaryStreamReader, value, mSerializationOptions);
	}

	SerializationResult MsgPackStreamReader::ReadValue(uint8_t& value)
	{
		return ReadInteger(mBinaryStreamReader, value, mSerializationOptions);
	}

	SerializationResult MsgPackStreamReader::ReadValue(uint16_t& value)
	{
		return ReadInteger(mBinaryStreamReader, value, mSerializationOptions);
	}

	SerializationResult MsgPackStreamReader::ReadValue(uint32_t& value)
	{
		return ReadInteger(mBinaryStreamReader, value, mSerializationOptions);
	}

	SerializationResult MsgPackStreamReader::ReadValue(uint64_t& value)
	{
		return ReadInteger(mBinaryStreamReader, value, mSerializationOptions);
	}

	SerializationResult MsgPackStreamReader::ReadValue(char& value)
	{
		return ReadInteger(mBinaryStreamReader, value, mSerializationOptions);
	}

	SerializationResult MsgPackStreamReader::ReadValue(int8_t& value)
	{
		return ReadInteger(mBinaryStreamReader, value, mSerializationOptions);
	}

	SerializationResult MsgPackStreamReader::ReadValue(int16_t& value)
	{
		return ReadInteger(mBinaryStreamReader, value, mSerializationOptions);
	}

	SerializationResult MsgPackStreamReader::ReadValue(int32_t& value)
	{
		return ReadInteger(mBinaryStreamReader, value, mSerializationOptions);
	}

	SerializationResult MsgPackStreamReader::ReadValue(int64_t& value)
	{
		return ReadInteger(mBinaryStreamReader, value, mSerializationOptions);
	}

	SerializationResult MsgPackStreamReader::ReadValue(float& value)
	{
		if (const auto byteCode = mBinaryStreamReader.PeekByte())
		{
			if (*byteCode == '\xCA')
			{
				mBinaryStreamReader.GotoNextByte();
				uint32_t buf;
				GetValue(mBinaryStreamReader, buf);
				std::memcpy(&value, &buf, sizeof(uint32_t));
				return SerializationResult::Value;
			}
			if (*byteCode == '\xCB')
			{
				mBinaryStreamReader.GotoNextByte();
				uint64_t buf;
				GetValue(mBinaryStreamReader, buf);
				double temp;
				std::memcpy(&temp, &buf, sizeof(uint64_t));
				return BitSerializer::Detail::ConvertByPolicy(temp, value, mSerializationOptions.mismatchedTypesPolicy, mSerializationOptions.overflowNumberPolicy);
			}

			return HandleMismatchedTypesPolicy(mBinaryStreamReader, ReadValueType(), mSerializationOptions.mismatchedTypesPolicy);
		}
		throw ParsingException("No more values to read", 0, mBinaryStreamReader.GetPosition());
	}

	SerializationResult MsgPackStreamReader::ReadValue(double& value)
	{
		if (const auto byteCode = mBinaryStreamReader.PeekByte())
		{
			if (*byteCode == '\xCB')
			{
				mBinaryStreamReader.GotoNextByte();
				uint64_t buf;
				GetValue(mBinaryStreamReader, buf);
				std::memcpy(&value, &buf, sizeof(uint64_t));
				return SerializationResult::Value;
			}
			if (*byteCode == '\xCA')
			{
				mBinaryStreamReader.GotoNextByte();
				uint32_t buf;
				GetValue(mBinaryStreamReader, buf);
				float temp;
				std::memcpy(&temp, &buf, sizeof(uint32_t));
				value = static_cast<double>(temp);
				return SerializationResult::Value;
			}

			return HandleMismatchedTypesPolicy(mBinaryStreamReader, ReadValueType(), mSerializationOptions.mismatchedTypesPolicy);
		}
		throw ParsingException("No more values to read", 0, mBinaryStreamReader.GetPosition());
	}

	SerializationResult MsgPackStreamReader::ReadValue(std::string_view& value)
	{
		if (const auto byteCode = mBinaryStreamReader.PeekByte())
		{
			size_t remainingSize;
			if ((static_cast<uint8_t>(*byteCode) & 0b11100000u) == 0b10100000u)
			{
				remainingSize = static_cast<uint8_t>(*byteCode) & 0b00011111u;
				mBinaryStreamReader.GotoNextByte();
			}
			else if (*byteCode == '\xD9')
			{
				mBinaryStreamReader.GotoNextByte();
				uint8_t sz8;
				GetValue(mBinaryStreamReader, sz8);
				remainingSize = sz8;
			}
			else if (*byteCode == '\xDA')
			{
				mBinaryStreamReader.GotoNextByte();
				uint16_t sz16;
				GetValue(mBinaryStreamReader, sz16);
				remainingSize = sz16;
			}
			else if (*byteCode == '\xDB')
			{
				mBinaryStreamReader.GotoNextByte();
				uint32_t sz32;
				GetValue(mBinaryStreamReader, sz32);
				remainingSize = sz32;
			}
			else
			{
				return HandleMismatchedTypesPolicy(mBinaryStreamReader, ReadValueType(), mSerializationOptions.mismatchedTypesPolicy);
			}

			mBuffer.clear();
			mBuffer.reserve(remainingSize);
			while (remainingSize != 0)
			{
				if (const std::string_view chunk = mBinaryStreamReader.ReadUpTo(remainingSize); !chunk.empty())
				{
					mBuffer += chunk;
					remainingSize -= chunk.size();
				}
				else
				{
					throw ParsingException("Unexpected end of input archive", 0, mBinaryStreamReader.GetPosition());
				}
			}
			value = mBuffer;
			return SerializationResult::Value;
		}
		throw ParsingException("No more values to read", 0, mBinaryStreamReader.GetPosition());
	}

	SerializationResult MsgPackStreamReader::ReadValue(BinTimestamp& timestamp)
	{
		ExtTypeInfo extTypeInfo;
		if (ReadExtFamilyType(mBinaryStreamReader, extTypeInfo) && extTypeInfo.ExtTypeCode == '\xFF')
		{
			mBinaryStreamReader.SetPosition(mBinaryStreamReader.GetPosition() + extTypeInfo.DataOffset);
			if (extTypeInfo.Size == 4)
			{
				uint32_t data32;
				GetValue(mBinaryStreamReader, data32);
				timestamp.seconds = data32;
				timestamp.nanoseconds = 0;
				return SerializationResult::Value;
			}
			if (extTypeInfo.Size == 8)
			{
				uint64_t data64;
				GetValue(mBinaryStreamReader, data64);
				timestamp.seconds = static_cast<int64_t>(data64 & 0x00000003FFFFFFFFul);
				timestamp.nanoseconds = static_cast<int32_t>(data64 >> 34u);
				return SerializationResult::Value;
			}
			if (extTypeInfo.Size == 12)
			{
				GetValue(mBinaryStreamReader, timestamp.seconds);
				GetValue(mBinaryStreamReader, timestamp.nanoseconds);
				return SerializationResult::Value;
			}
			throw SerializationException(SerializationErrorCode::ParsingError,
				"Invalid size of timestamp: " + Convert::ToString(extTypeInfo.Size));
		}
		return HandleMismatchedTypesPolicy(mBinaryStreamReader, ReadValueType(), mSerializationOptions.mismatchedTypesPolicy);
	}

	SerializationResult MsgPackStreamReader::ReadValue(MsgPackArchiveTraits::raw_type& value)
	{
		const size_t startPos = mBinaryStreamReader.GetPosition();
		SkipValueImpl(mBinaryStreamReader);
		const size_t size = mBinaryStreamReader.GetPosition() - startPos;

		auto& bytes = value.Get();
		bytes.clear();
		bytes.reserve(size);

		// Rewind to the start of the value and copy its raw bytes
		if (!mBinaryStreamReader.SetPosition(startPos))
		{
			throw ParsingException("Cannot read raw value: the input stream is not seekable", 0, startPos);
		}

		size_t remainingSize = size;
		while (remainingSize != 0)
		{
			if (const std::string_view chunk = mBinaryStreamReader.ReadUpTo(remainingSize); !chunk.empty())
			{
				const auto* chunkBegin = reinterpret_cast<const uint8_t*>(chunk.data());
				bytes.insert(bytes.end(), chunkBegin, chunkBegin + chunk.size());
				remainingSize -= chunk.size();
			}
			else
			{
				throw ParsingException("Unexpected end of input archive", 0, mBinaryStreamReader.GetPosition());
			}
		}
		return SerializationResult::Value;
	}

	SerializationResult MsgPackStreamReader::ReadArraySize(size_t& arraySize)
	{
		if (const auto byteCode = mBinaryStreamReader.PeekByte())
		{
			if ((static_cast<uint8_t>(*byteCode) & 0b11110000u) == 0b10010000u)
			{
				mBinaryStreamReader.GotoNextByte();
				arraySize = static_cast<uint8_t>(*byteCode) & 0b00001111u;
				return SerializationResult::Value;
			}
			if (*byteCode == '\xDC')
			{
				mBinaryStreamReader.GotoNextByte();
				uint16_t sz16;
				GetValue(mBinaryStreamReader, sz16);
				arraySize = sz16;
				return SerializationResult::Value;
			}
			if (*byteCode == '\xDD')
			{
				mBinaryStreamReader.GotoNextByte();
				uint32_t sz32;
				GetValue(mBinaryStreamReader, sz32);
				arraySize = sz32;
				return SerializationResult::Value;
			}

			return HandleMismatchedTypesPolicy(mBinaryStreamReader, ReadValueType(), mSerializationOptions.mismatchedTypesPolicy);
		}
		throw ParsingException("No more values to read", 0, mBinaryStreamReader.GetPosition());
	}

	SerializationResult MsgPackStreamReader::ReadMapSize(size_t& mapSize)
	{
		if (const auto byteCode = mBinaryStreamReader.PeekByte())
		{
			if ((static_cast<uint8_t>(*byteCode) & 0b11110000u) == 0b10000000u)
			{
				mBinaryStreamReader.GotoNextByte();
				mapSize = static_cast<uint8_t>(*byteCode) & 0b00001111u;
				return SerializationResult::Value;
			}
			if (*byteCode == '\xDE')
			{
				mBinaryStreamReader.GotoNextByte();
				uint16_t sz16;
				GetValue(mBinaryStreamReader, sz16);
				mapSize = sz16;
				return SerializationResult::Value;
			}
			if (*byteCode == '\xDF')
			{
				mBinaryStreamReader.GotoNextByte();
				uint32_t sz32;
				GetValue(mBinaryStreamReader, sz32);
				mapSize = sz32;
				return SerializationResult::Value;
			}

			return HandleMismatchedTypesPolicy(mBinaryStreamReader, ReadValueType(), mSerializationOptions.mismatchedTypesPolicy);
		}
		throw ParsingException("No more values to read", 0, mBinaryStreamReader.GetPosition());
	}

	SerializationResult MsgPackStreamReader::ReadBinarySize(size_t& binarySize)
	{
		if (const auto byteCode = mBinaryStreamReader.PeekByte())
		{
			if (*byteCode == '\xC4')
			{
				mBinaryStreamReader.GotoNextByte();
				uint8_t sz8;
				GetValue(mBinaryStreamReader, sz8);
				binarySize = sz8;
				return SerializationResult::Value;
			}
			if (*byteCode == '\xC5')
			{
				mBinaryStreamReader.GotoNextByte();
				uint16_t sz16;
				GetValue(mBinaryStreamReader, sz16);
				binarySize = sz16;
				return SerializationResult::Value;
			}
			if (*byteCode == '\xC6')
			{
				mBinaryStreamReader.GotoNextByte();
				uint32_t sz32;
				GetValue(mBinaryStreamReader, sz32);
				binarySize = sz32;
				return SerializationResult::Value;
			}

			return HandleMismatchedTypesPolicy(mBinaryStreamReader, ReadValueType(), mSerializationOptions.mismatchedTypesPolicy);
		}
		throw ParsingException("No more values to read", 0, mBinaryStreamReader.GetPosition());
	}

	char MsgPackStreamReader::ReadBinary()
	{
		if (const auto byteCode = mBinaryStreamReader.ReadByte())
		{
			return *byteCode;
		}
		throw ParsingException("No more values to read", 0, mBinaryStreamReader.GetPosition());
	}

	void MsgPackStreamReader::SkipValue()
	{
		SkipValueImpl(mBinaryStreamReader);
	}
}
