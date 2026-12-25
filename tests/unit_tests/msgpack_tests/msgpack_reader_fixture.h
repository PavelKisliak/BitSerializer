/*******************************************************************************
* Copyright (C) 2018-2024 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <memory>
#include "gtest/gtest.h"
#include "msgpack/msgpack_readers.h"


template <class TReader>
class MsgPackReaderTest : public ::testing::Test
{
public:
	void PrepareReader(std::string testMsgPack)
	{
		mTestMsgPack = std::move(testMsgPack);
		if constexpr (std::is_same_v<TReader, BitSerializer::MsgPack::Detail::MsgPackStringReader>)
		{
			mMsgPackReader = std::make_shared<TReader>(mTestMsgPack);
		}
		else if constexpr (std::is_same_v<TReader, BitSerializer::MsgPack::Detail::MsgPackStreamReader>)
		{
			mInputStream = std::make_optional<std::istringstream>(mTestMsgPack);
			mMsgPackReader = std::make_shared<TReader>(mInputStream.value());
		}
	}

	static std::string GenTestString(size_t size)
	{
		std::string testStr(size, '_');
		for (size_t i = 0; i < size; ++i) {
			testStr[i] = static_cast<char>('A' + i % 26);
		}
		return testStr;
	}

protected:
	std::string mTestMsgPack;
	std::shared_ptr<TReader> mMsgPackReader;
	std::optional<std::istringstream> mInputStream;
};
