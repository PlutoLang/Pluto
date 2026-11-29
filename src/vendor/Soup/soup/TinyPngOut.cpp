#include "TinyPngOut.hpp"

#include <algorithm>

#include "crc32.hpp"
#include "deflate.hpp"
#include "Endian.hpp"

NAMESPACE_SOUP
{
	TinyPngOut::TinyPngOut(uint32_t w, uint32_t h, Writer& out, uint_fast8_t compression_level)
		: width(w),
		height(h),
		output(out),
		compression_level(compression_level),
		lineSize(0),
		positionX(0),
		positionY(0)
	{
		SOUP_ASSERT(width != 0 && height != 0); // Bad resolution?

		// Compute and check data sizes
		uint64_t lineSz = static_cast<uint64_t>(width) * 3 + 1;
		SOUP_ASSERT(lineSz <= UINT32_MAX); // Image too large?
		lineSize = static_cast<uint32_t>(lineSz);

		uint64_t uncompSz = static_cast<uint64_t>(lineSize) * height;
		SOUP_ASSERT(uncompSz <= static_cast<uint32_t>(INT32_MAX)); // Image too large?
		raw.reserve(static_cast<size_t>(uncompSz));

		// Write PNG signature and IHDR chunk (33 bytes long)
		uint8_t header[] = {
			// PNG header
			0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A,
			// IHDR chunk
			0x00, 0x00, 0x00, 0x0D,
			0x49, 0x48, 0x44, 0x52,
			0, 0, 0, 0,  // 'width' placeholder
			0, 0, 0, 0,  // 'height' placeholder
			0x08, 0x02, 0x00, 0x00, 0x00,
			0, 0, 0, 0,  // IHDR CRC-32 placeholder
		};
		putBigUint32(width, &header[16]);
		putBigUint32(height, &header[20]);
		putBigUint32(crc32::hash(&header[12], 17), &header[29]); // Type + data
		write(header);
	}

	void TinyPngOut::write(const Rgb* pixels, size_t count)
	{
		write(reinterpret_cast<const uint8_t*>(pixels), count);
	}

	void TinyPngOut::write(const uint8_t* pixels, size_t count)
	{
		SOUP_ASSERT(count <= SIZE_MAX / 3);
		count *= 3;  // Convert pixel count to byte count
		while (count > 0)
		{
			SOUP_ASSERT(positionY < height); // All image pixels already written?

			if (positionX == 0) // Beginning of line - write filter method byte
			{
				raw.push_back(0); // Filter type 0 (None)
				positionX++;
			}

			// Copy some pixel bytes for current line
			size_t n = std::min(count, static_cast<size_t>(lineSize - positionX));
			raw.append(reinterpret_cast<const char*>(pixels), n);

			// Increment positions
			count -= n;
			pixels += n;
			positionX += static_cast<uint32_t>(n);

			if (positionX == lineSize) // Increment line
			{
				positionX = 0;
				positionY++;
				if (positionY == height) // Reached end of pixels
				{
					finish();
				}
			}
		}
	}

	void TinyPngOut::finish()
	{
		// Compress the whole filtered image as a zlib stream
		std::string compressed = deflate::compress(raw.data(), raw.size(), compression_level, deflate::WT_ZLIB);
		std::string().swap(raw); // Release the uncompressed buffer

		SOUP_ASSERT(compressed.size() <= static_cast<size_t>(INT32_MAX)); // Compressed image too large for a PNG chunk?

		// IDAT chunk: length, type, data, CRC-32 (over type + data)
		uint8_t idatLen[4];
		putBigUint32(static_cast<uint32_t>(compressed.size()), idatLen);
		write(idatLen);

		const uint8_t idatType[4] = { 0x49, 0x44, 0x41, 0x54 }; // "IDAT"
		write(idatType);

		output.raw(const_cast<char*>(compressed.data()), compressed.size());

		uint32_t crc = crc32::hash(idatType, sizeof(idatType));
		crc = crc32::hash(reinterpret_cast<const uint8_t*>(compressed.data()), compressed.size(), crc);
		uint8_t idatCrc[4];
		putBigUint32(crc, idatCrc);
		write(idatCrc);

		// IEND chunk
		const uint8_t iend[] = {
			0x00, 0x00, 0x00, 0x00,
			0x49, 0x45, 0x4E, 0x44,
			0xAE, 0x42, 0x60, 0x82,
		};
		write(iend);
	}

	void TinyPngOut::putBigUint32(uint32_t val, uint8_t arr[4])
	{
		*reinterpret_cast<uint32_t*>(&arr[0]) = Endianness::toBig(val);
	}
}
