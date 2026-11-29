#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "fwd.hpp"

#include "Writer.hpp"

NAMESPACE_SOUP
{
	/*
	 * Original source: https://www.nayuki.io/page/tiny-png-output
	 * Original licence follows.
	 *
	 * Copyright (c) 2018 Project Nayuki
	 *
	 * This program is free software: you can redistribute it and/or modify
	 * it under the terms of the GNU Lesser General Public License as published by
	 * the Free Software Foundation, either version 3 of the License, or
	 * (at your option) any later version.
	 *
	 * This program is distributed in the hope that it will be useful,
	 * but WITHOUT ANY WARRANTY; without even the implied warranty of
	 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	 * GNU Lesser General Public License for more details.
	 *
	 * You should have received a copy of the GNU Lesser General Public License
	 * along with this program (see COPYING.txt and COPYING.LESSER.txt).
	 * If not, see <http://www.gnu.org/licenses/>.
	 */

	/*
	 * Takes image pixel data in raw RGB8.8.8 format and writes a PNG file to a byte output stream.
	 * The scanlines are buffered and compressed with deflate::compress once the last pixel has been written.
	 */
	class TinyPngOut
	{
	private:
		const uint32_t width;
		const uint32_t height;
		Writer& output;
		const uint_fast8_t compression_level;
		uint32_t lineSize;   // Measured in bytes, equal to (width * 3 + 1)
		uint32_t positionX;  // Next byte index in current line
		uint32_t positionY;  // Line index of next byte
		std::string raw;     // Filtered scanlines (uncompressed IDAT data), buffered until the image is complete

	public:
		/*
		 * Creates a PNG writer with the given width and height (both non-zero) and byte output stream.
		 * TinyPngOut will leave the output stream still open once it finishes writing the PNG file data.
		 * Throws an exception if the dimensions exceed certain limits (e.g. w * h > 700 million).
		 */
		explicit TinyPngOut(uint32_t w, uint32_t h, Writer& out, uint_fast8_t compression_level/*0..9*/ = 6);
		TinyPngOut(const TinyPngOut& other) = delete;
		TinyPngOut(TinyPngOut&& other) = default;

		void write(const Rgb* pixels, size_t count);
		void write(const uint8_t* pixels, size_t count);

	private:
		void finish();

		template <size_t N>
		void write(const uint8_t(&data)[N])
		{
			output.raw(const_cast<char*>(reinterpret_cast<const char*>(data)), sizeof(data));
		}

		static void putBigUint32(uint32_t val, uint8_t arr[4]);
	};
}
