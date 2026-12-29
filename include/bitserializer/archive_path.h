/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include "bitserializer/convert.h"

namespace BitSerializer
{
	/**
	 * @brief Builds an archive path string on demand.
	 *
	 * The path is stored as a string and is extended segment by segment while
	 * `GetPath()` walks the scope chain. Key segments are escaped according to
	 * JSON Pointer (RFC 6901): `~` becomes `~0` and `/` becomes `~1`.
	 */
	class ArchivePath
	{
	public:
		ArchivePath() = default;

		/**
		 * @brief Creates a path from an already formatted raw path (used by formats with their own path syntax).
		 */
		[[nodiscard]] static ArchivePath FromRaw(std::string rawPath)
		{
			ArchivePath path;
			path.mPath = std::move(rawPath);
			return path;
		}

		/**
		 * @brief Appends a key segment and escapes it for JSON Pointer.
		 */
		ArchivePath& AppendKey(std::string_view key)
		{
			mPath.push_back('/');
			for (const char ch : key)
			{
				if (ch == '~') {
					mPath += "~0";
				}
				else if (ch == '/') {
					mPath += "~1";
				}
				else {
					mPath.push_back(ch);
				}
			}
			return *this;
		}

		/**
		 * @brief Appends a zero-based array/sequence index segment.
		 */
		ArchivePath& AppendIndex(size_t index)
		{
			mPath.push_back('/');
			mPath += Convert::ToString(index);
			return *this;
		}

		/**
		 * @brief Gets the built path as a string.
		 */
		[[nodiscard]] const std::string& ToString() const noexcept
		{
			return mPath;
		}

		/**
		 * @brief Gets a view of the built path string.
		 */
		[[nodiscard]] std::string_view View() const noexcept
		{
			return mPath;
		}

		/**
		 * @brief Determines whether the path is empty (points to the archive root).
		 */
		[[nodiscard]] bool IsEmpty() const noexcept
		{
			return mPath.empty();
		}

	private:
		std::string mPath;
	};
}
