/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace BitSerializer::Detail
{
	/**
	 * @brief Keeps separate key buffers for each nesting level of object scopes.
	 *
	 * Parent scopes hold views into their key buffers while child objects are read.
	 * Separate buffers per nesting level prevent child keys from overwriting the
	 * keys of their parents.
	 */
	class KeyBufferStack
	{
	public:
		[[nodiscard]] std::string& GetFirstBuffer() noexcept
		{
			return mFirst;
		}

		/**
		 * @brief Gets the key buffer for a 1-based object nesting depth.
		 */
		[[nodiscard]] std::string& GetBuffer(size_t objectDepth)
		{
			if (objectDepth <= 1)
			{
				return mFirst;
			}
			const size_t nestedIndex = objectDepth - 2;
			while (mNested.size() <= nestedIndex)
			{
				mNested.emplace_back(std::make_unique<std::string>());
			}
			return *mNested[nestedIndex];
		}

	private:
		std::string mFirst;
		std::vector<std::unique_ptr<std::string>> mNested;
	};
}
