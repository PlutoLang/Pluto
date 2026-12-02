#include "Canvas.hpp"

#include "base.hpp"

#include "console.hpp"
#include "crc32.hpp"
#include "deflate.hpp"
#include "MemoryRefReader.hpp"
#include "RasterFont.hpp"
#include "Reader.hpp"
#include "StringWriter.hpp"
#include "unicode.hpp"

NAMESPACE_SOUP
{
	void Canvas::fill(const Rgb colour)
	{
		for (auto& p : pixels)
		{
			p = colour;
		}
	}

	void Canvas::set(unsigned int x, unsigned int y, Rgb colour) noexcept
	{
		SOUP_IF_LIKELY (x < width && y < height)
		{
			pixels.at(x + (y * width)) = colour;
		}
	}

	Rgb Canvas::get(unsigned int x, unsigned int y) const
	{
		return pixels.at(x + (y * width));
	}

	Rgb& Canvas::ref(unsigned int x, unsigned int y)
	{
		return pixels.at(x + (y * width));
	}

	const Rgb& Canvas::ref(unsigned int x, unsigned int y) const
	{
		return pixels.at(x + (y * width));
	}

	void Canvas::loadBlackWhiteData(const std::vector<bool>& black_white_data)
	{
		unsigned int i = 0;
		for (const auto& px : black_white_data)
		{
			auto c = (uint8_t)(px * 255);
			pixels.at(i++) = Rgb{ c, c, c };
		}
	}

	void Canvas::addText(unsigned int x, unsigned int y, const std::string& text, const RasterFont& font)
	{
		return addText(x, y, unicode::utf8_to_utf32(text), font);
	}

	void Canvas::addText(unsigned int x, unsigned int y, const std::u32string& text, const RasterFont& font)
	{
		for (const auto& c : text)
		{
			const auto& g = font.get(c);
			addCanvas(x, y + g.y_offset, g.getCanvas());
			x += (g.width + 1);
		}
	}

	void Canvas::addCanvas(unsigned int x_offset, unsigned int y_offset, const Canvas& b)
	{
		for (unsigned int y = 0; y != b.height; ++y)
		{
			for (unsigned int x = 0; x != b.width; ++x)
			{
				set(x + x_offset, y + y_offset, b.get(x, y));
			}
		}
	}

	void Canvas::addRect(unsigned int x_offset, unsigned int y_offset, unsigned int width, unsigned int height, Rgb colour)
	{
		for (unsigned int y = 0; y != height; ++y)
		{
			for (unsigned int x = 0; x != width; ++x)
			{
				set(x + x_offset, y + y_offset, colour);
			}
		}
	}

	void Canvas::resize(unsigned int width, unsigned int height)
	{
		this->width = width;
		this->height = height;
		pixels.resize(width * height);
	}

	void Canvas::resizeWidth(unsigned int new_width)
	{
		std::vector<Rgb> new_pixels{};
		new_pixels.resize(new_width * height);
		for (unsigned int y = 0; y != height; ++y)
		{
			for (unsigned int x = 0; x != width; ++x)
			{
				new_pixels.at(x + (y * new_width)) = pixels.at(x + (y * width));
			}
		}
		width = new_width;
		pixels = std::move(new_pixels);
	}

	void Canvas::ensureWidthAndHeightAreEven()
	{
		auto even_width = ((width & 1) ? (width + 1) : width);
		if (width != even_width)
		{
			resizeWidth(even_width);
		}

		ensureHeightIsEven();
	}

	void Canvas::ensureHeightIsEven()
	{
		auto even_height = ((height & 1) ? (height + 1) : height);
		if (height != even_height)
		{
			pixels.resize(width * even_height);
			height = even_height;
		}
	}

	void Canvas::resizeNearestNeighbour(unsigned int desired_width, unsigned int desired_height)
	{
		Canvas c{ desired_width, desired_height };
		for (unsigned int y = 0; y != c.height; ++y)
		{
			for (unsigned int x = 0; x != c.width; ++x)
			{
				c.set(x, y, get(
					(unsigned int)(((double)x / c.width) * width),
					(unsigned int)(((double)y / c.height) * height)
				));
			}
		}
		*this = std::move(c);
	}

	void Canvas::resizeAveraged(unsigned int desired_width, unsigned int desired_height)
	{
		Canvas c{ desired_width, desired_height };
		const auto area_width = (unsigned int)((double)width / (double)desired_width);
		const auto area_height = (unsigned int)((double)height / (double)desired_height);
		for (unsigned int y = 0; y != c.height; ++y)
		{
			for (unsigned int x = 0; x != c.width; ++x)
			{
				c.set(x, y, getAverageOfArea(
					(unsigned int)(((double)x / c.width) * width),
					(unsigned int)(((double)y / c.height) * height),
					area_width,
					area_height
				));
			}
		}
		*this = std::move(c);
	}

	Rgb Canvas::getAverageOfArea(unsigned int _x, unsigned int _y, unsigned int width, unsigned int height) const
	{
		unsigned long long r = 0;
		unsigned long long g = 0;
		unsigned long long b = 0;
		for (int x = _x; x != _x + width; ++x)
		{
			for (int y = _y; y != _y + height; ++y)
			{
				Rgb colour = get(x, y);
				r += colour.r;
				g += colour.g;
				b += colour.b;
			}
		}
		r /= (width * height);
		g /= (width * height);
		b /= (width * height);
		return Rgb(r, g, b);
	}

	std::string Canvas::toString(bool explicit_nl) const
	{
		std::string str{};
		Rgb prev = pixels.front();
		++prev.r;
		for (unsigned int y = 0; y != height; ++y)
		{
			for (unsigned int x = 0; x != width; ++x)
			{
				const Rgb& colour = ref(x, y);
				if (colour != prev
					|| explicit_nl // bandaid
					)
				{
					prev = colour;
					str.append(console.strSetForegroundColour<std::string>(colour.r, colour.g, colour.b));
					str.append(console.strSetBackgroundColour<std::string>(colour.r, colour.g, colour.b));
				}
				str.push_back('-');
			}
			if (explicit_nl)
			{
				str.push_back('\n');
			}
		}
		return str;
	}

	std::string Canvas::toStringDoublewidth(bool explicit_nl) const
	{
		std::string str{};
		Rgb prev = pixels.front();
		++prev.r;
		for (unsigned int y = 0; y != height; ++y)
		{
			for (unsigned int x = 0; x != width; ++x)
			{
				const Rgb& colour = ref(x, y);
				if (colour != prev
					|| explicit_nl // bandaid
					)
				{
					prev = colour;
					str.append(console.strSetForegroundColour<std::string>(colour.r, colour.g, colour.b));
					str.append(console.strSetBackgroundColour<std::string>(colour.r, colour.g, colour.b));
				}
				str.append("--");
			}
			if (explicit_nl)
			{
				str.append(console.strResetColour<std::string>());
				str.push_back('\n');
			}
		}
		return str;
	}

	std::u16string Canvas::toStringDownsampled(bool explicit_nl, bool reset_on_nl)
	{
		ensureWidthAndHeightAreEven();

		std::u16string str{};
		str.reserve((unsigned int)width * height);
		Rgb bg = pixels.at(0);
		Rgb fg = bg;
		bool commited_bg = false;
		bool commited_fg = false;
		for (unsigned int y = 0; y != height; y += 2)
		{
			for (unsigned int x = 0; x != width; x += 2)
			{
				uint8_t chunkset = 0;
				{
					const Rgb& pxclr = pixels.at(x + (y * width));
					if (pxclr != bg)
					{
						if (pxclr == fg)
						{
							chunkset |= 0b1000;
						}
						else
						{
							chunkset |= 0b1000;
							fg = pxclr;
							commited_fg = false;
						}
					}
				}
				{
					const Rgb& pxclr = pixels.at(x + 1 + (y * width));
					if (pxclr != bg)
					{
						if (pxclr == fg)
						{
							chunkset |= 0b0100;
						}
						else if (commited_fg)
						{
							chunkset |= 0b0100;
							fg = pxclr;
							commited_fg = false;
						}
						else
						{
							bg = pxclr;
							commited_bg = false;
						}
					}
				}
				{
					const Rgb& pxclr = pixels.at(x + ((y + 1) * width));
					if (pxclr != bg)
					{
						if (pxclr == fg)
						{
							chunkset |= 0b0010;
						}
						else if (commited_fg)
						{
							chunkset |= 0b00010;
							fg = pxclr;
							commited_fg = false;
						}
						else
						{
							bg = pxclr;
							commited_bg = false;
						}
					}
				}
				{
					const Rgb& pxclr = pixels.at(x + 1 + ((y + 1) * width));
					if (pxclr != bg)
					{
						if (pxclr == fg)
						{
							chunkset |= 0b0001;
						}
						else if (commited_fg)
						{
							chunkset |= 0b00001;
							fg = pxclr;
							commited_fg = false;
						}
						else
						{
							bg = pxclr;
							commited_bg = false;
						}
					}
				}
				if (!commited_bg)
				{
					commited_bg = true;
					str.append(console.strSetBackgroundColour<std::u16string>(bg.r, bg.g, bg.b));
				}
				if (!commited_fg)
				{
					commited_fg = true;
					str.append(console.strSetForegroundColour<std::u16string>(fg.r, fg.g, fg.b));
				}
				str.push_back(downsampleChunkToChar(chunkset));
			}
			if (explicit_nl)
			{
				if (reset_on_nl)
				{
					commited_fg = false;
					commited_bg = false;
					str.append(console.strResetColour<std::u16string>());
				}
				str.push_back(u'\n');
			}
		}
		return str;
	}

	std::string Canvas::toStringDownsampledUtf8(bool explicit_nl, bool reset_on_nl)
	{
		return unicode::utf16_to_utf8(toStringDownsampled(explicit_nl, reset_on_nl));
	}

	std::u16string Canvas::toStringDownsampledDoublewidth(bool explicit_nl, bool reset_on_nl, std::optional<Rgb> filter)
	{
		ensureHeightIsEven();

		std::u16string str{};
		str.reserve((unsigned int)width * height);
		Rgb bg = filter.has_value() ? filter->invert() : pixels.at(0);
		Rgb fg = filter.has_value() ? *filter : bg;
		bool commited_bg = false;
		bool commited_fg = false;
		for (unsigned int y = 0; y != height; y += 2)
		{
			for (unsigned int x = 0; x != width; ++x)
			{
				uint8_t chunkset = 0;
				{
					const Rgb& pxclr = pixels.at(x + (y * width));
					if (pxclr != bg)
					{
						if (pxclr == fg)
						{
							chunkset |= 0b1100;
						}
						else
						{
							chunkset |= 0b1100;
							if (!filter.has_value())
							{
								fg = pxclr;
							}
							commited_fg = false;
						}
					}
				}
				{
					const Rgb& pxclr = pixels.at(x + ((y + 1) * width));
					if (pxclr != bg)
					{
						if (pxclr == fg)
						{
							chunkset |= 0b0011;
						}
						else if (commited_fg)
						{
							chunkset |= 0b0011;
							if (!filter.has_value())
							{
								fg = pxclr;
							}
							commited_fg = false;
						}
						else
						{
							bg = pxclr;
							commited_bg = false;
						}
					}
				}
				if (!filter.has_value())
				{
					if (!commited_bg)
					{
						commited_bg = true;
						str.append(console.strSetBackgroundColour<std::u16string>(bg.r, bg.g, bg.b));
					}
					if (!commited_fg)
					{
						commited_fg = true;
						str.append(console.strSetForegroundColour<std::u16string>(fg.r, fg.g, fg.b));
					}
				}
				str.push_back(downsampleChunkToChar(chunkset));
			}
			if (explicit_nl)
			{
				if (reset_on_nl)
				{
					commited_fg = false;
					commited_bg = false;
					str.append(console.strResetColour<std::u16string>());
				}
				str.push_back(u'\n');
			}
		}
		return str;
	}

	std::string Canvas::toStringDownsampledDoublewidthUtf8(bool explicit_nl, bool reset_on_nl, std::optional<Rgb> filter)
	{
		return unicode::utf16_to_utf8(toStringDownsampledDoublewidth(explicit_nl, reset_on_nl, filter));
	}

	char16_t Canvas::downsampleChunkToChar(uint8_t chunkset) noexcept
	{
		switch (chunkset)
		{
			// 1 px
		case 0b1000: return u'\u2598'; // top left
		case 0b0100: return u'\u259D'; // top right
		case 0b0010: return u'\u2596'; // bottom left
		case 0b0001: return u'\u2597'; // bottom right
			// 2 px, sides
		case 0b1100: return u'\u2580';
		case 0b0011: return u'\u2584';
		case 0b1010: return u'\u258C';
		case 0b0101: return u'\u2590';
			// 2 px, corners
		case 0b1001: return u'\u259A';
		case 0b0110: return u'\u259E';
			// 3 px
		case 0b0111: return u'\u259F';
		case 0b1011: return u'\u2599';
		case 0b1101: return u'\u259C';
		case 0b1110: return u'\u259B';
			// 4 px
		case 0b1111: return u'\u2588';
		}
		// 0 px
		return ' ';
	}

	Canvas Canvas::fromBmp(Reader& r) SOUP_EXCAL
	{
		Canvas c;

		uint16_t sig;
		SOUP_IF_LIKELY (r.u16_le(sig) && sig == 0x4D42)
		{
			uint32_t data_start, header_size, palette_size;
			int32_t width, height;
			int16_t bits_per_pixel;
			SOUP_IF_LIKELY ((r.seek(0x0A), r.u32_le(data_start))
				&& r.u32_le(header_size)
				&& header_size == 40 // BITMAPINFOHEADER
				&& r.i32_le(width)
				&& r.i32_le(height)
				&& r.skip(2) // planes
				&& r.i16_le(bits_per_pixel)
				&& r.skip(4) // compression method
				&& r.skip(4) // image size
				&& r.skip(4) // horizontal resolution
				&& r.skip(4) // vertical resolution
				&& r.u32_le(palette_size)
				&& r.skip(4) // important colours
				)
			{
				const bool y_inverted = (height >= 0);
				if (!y_inverted)
				{
					height *= -1;
				}
				c.resize(width, height);

				if (bits_per_pixel == 4)
				{
					Rgb palette[/* 1 << 4 */ 0x10];

					for (uint32_t i = 0; i != palette_size; ++i)
					{
						SOUP_IF_UNLIKELY (!r.u8(palette[i].b)
							|| !r.u8(palette[i].g)
							|| !r.u8(palette[i].r)
							|| !r.skip(1)
							)
						{
							break;
						}
						//console.setForegroundColour(palette[i]);
						//console << "Palette colour " << i << "\n";
					}

					r.seek(data_start);
					int32_t pixels_remaining_on_this_line = width;
					for (size_t i = 0; i != c.pixels.size(); )
					{
						uint32_t dw;
						SOUP_IF_UNLIKELY (!r.u32_le(dw))
						{
							break;
						}

						for (uint8_t j = 0; j != 8; ++j)
						{
							c.pixels[i++] = palette[(dw >> ((j ^ 1) * 4)) & 0xf];
							if (--pixels_remaining_on_this_line == 0)
							{
								pixels_remaining_on_this_line = width;
								break;
							}
						}
					}
				}
				else
				{
					r.seek(data_start);
					const auto bytes_per_line = ((width * bits_per_pixel + 31) / 32) * 4;
					const auto pad_bytes = (4 - (bytes_per_line % 4)) % 4;
					int32_t pixels_remaining_on_this_line = width;
					for (auto& p : c.pixels)
					{
						SOUP_IF_UNLIKELY (!r.u8(p.b)
							|| !r.u8(p.g)
							|| !r.u8(p.r)
							)
						{
							break;
						}
						if (--pixels_remaining_on_this_line == 0)
						{
							r.skip(pad_bytes);
							pixels_remaining_on_this_line = width;
						}
					}
				}

				if (y_inverted)
				{
					for (int y = 0; y != height / 2; ++y)
					{
						for (int x = 0; x != width; ++x)
						{
							std::swap(c.ref(x, y), c.ref(x, height - 1 - y));
						}
					}
				}
			}
		}

		return c;
	}

	// To print such a value: std::cout << (char)(val >> 24) << (char)(val >> 16) << (char)(val >> 8) << (char)val;
	#define TEXT2DWORD(str) (((uint32_t)str[0] << 24) | ((uint32_t)str[1] << 16) | ((uint32_t)str[2] << 8) | str[3])

	[[nodiscard]] static uint32_t png_read_chunk(Reader& r, std::string& data) noexcept
	{
		uint32_t length, type_be, crc;
		r.u32_be(length);
		r.raw(&type_be, 4);
		r.str(length, data);
		r.u32_be(crc);
		uint32_t chk = crc32::hash((const uint8_t*)&type_be, 4);
		chk = crc32::hash((const uint8_t*)data.data(), data.size(), chk);
		SOUP_RETHROW_FALSE(chk == crc);
		return Endianness::toBig(type_be); // big endian to native endian
	}

	// Paeth predictor from the PNG spec
	[[nodiscard]] static uint8_t png_paeth(uint8_t a, uint8_t b, uint8_t c) noexcept
	{
		const int p = (int)a + (int)b - (int)c;
		const int pa = std::abs(p - (int)a);
		const int pb = std::abs(p - (int)b);
		const int pc = std::abs(p - (int)c);
		if (pa <= pb && pa <= pc) return a;
		if (pb <= pc) return b;
		return c;
	}

	// Reverses PNG scanline filtering in place. Each line is: [filter byte][line_bytes of data].
	[[nodiscard]] static bool png_unfilter(uint8_t* data, uint32_t height, size_t line_bytes, size_t bpp) SOUP_EXCAL
	{
		const size_t stride = line_bytes + 1;
		const std::vector<uint8_t> zero_row(line_bytes, 0); // "previous row" for y == 0

		for (uint32_t y = 0; y != height; ++y)
		{
			uint8_t* const line = data + static_cast<size_t>(y) * stride;
			const uint8_t type = line[0];
			uint8_t* const cur = line + 1;
			const uint8_t* const prev = (y == 0) ? zero_row.data() : (line - stride + 1);

			switch (type)
			{
			case 0: // None
				break;

			case 1: // Sub
				for (size_t i = bpp; i != line_bytes; ++i)
				{
					cur[i] = static_cast<uint8_t>(cur[i] + cur[i - bpp]);
				}
				break;

			case 2: // Up
				for (size_t i = 0; i != line_bytes; ++i)
				{
					cur[i] = static_cast<uint8_t>(cur[i] + prev[i]);
				}
				break;

			case 3: // Average
				for (size_t i = 0; i != line_bytes; ++i)
				{
					const unsigned a = (i >= bpp) ? cur[i - bpp] : 0;
					const unsigned b = prev[i];
					cur[i] = static_cast<uint8_t>(cur[i] + ((a + b) >> 1));
				}
				break;

			case 4: // Paeth
				for (size_t i = 0; i != line_bytes; ++i)
				{
					const uint8_t a = (i >= bpp) ? cur[i - bpp] : 0;
					const uint8_t b = prev[i];
					const uint8_t c = (i >= bpp) ? prev[i - bpp] : 0;
					cur[i] = static_cast<uint8_t>(cur[i] + png_paeth(a, b, c));
				}
				break;

			default:
				return false;
			}
		}
		return true;
	}

	Canvas Canvas::fromPng(Reader& r) SOUP_EXCAL
	{
		const uint8_t expected_header[] = { 0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A };
		uint8_t header[sizeof(expected_header)];
		SOUP_RETHROW_FALSE(r.raw(header, sizeof(header)));
		SOUP_RETHROW_FALSE(memcmp(header, expected_header, sizeof(header)) == 0);
		std::string ihdr;
		SOUP_RETHROW_FALSE(png_read_chunk(r, ihdr) == TEXT2DWORD("IHDR"));
		uint32_t width, height;
		uint8_t color_type;
		{
			MemoryRefReader r(ihdr);
			r.u32_be(width);
			r.u32_be(height);
			uint8_t tmp;
			SOUP_RETHROW_FALSE(r.u8(tmp) && tmp == 8); // bits per pixel
			r.u8(color_type);
			SOUP_RETHROW_FALSE(r.u8(tmp) && tmp == 0);
			SOUP_RETHROW_FALSE(r.u8(tmp) && tmp == 0);
			SOUP_RETHROW_FALSE(r.u8(tmp) && tmp == 0);
		}
		SOUP_RETHROW_FALSE(color_type == 2 || color_type == 3);
		//std::cout << width << "x" << height << " image\n";
		std::string palette;
		Canvas c(width, height);
		while (r.hasMore())
		{
			std::string data;
			switch (png_read_chunk(r, data))
			{
			case TEXT2DWORD("PLTE"):
				palette = std::move(data);
				break;

			case TEXT2DWORD("IDAT"): {
				const size_t bytes_per_pixel = palette.empty() ? 3 : 1;
				const uint64_t line_size = width * bytes_per_pixel + 1;
				const uint64_t uncompressed_size = line_size * height;
				SOUP_RETHROW_FALSE(uncompressed_size <= static_cast<uint32_t>(INT32_MAX)); // Image too large?
				{
					auto res = deflate::decompress(data, uncompressed_size);
					SOUP_RETHROW_FALSE(res.checksum_state == deflate::CHKSUM_PASS); // checksum must be present with zlib wrapping
					data = std::move(res.decompressed);
				}
				SOUP_RETHROW_FALSE(data.size() == uncompressed_size);
				const size_t line_bytes = static_cast<size_t>(width) * bytes_per_pixel;
				SOUP_RETHROW_FALSE(png_unfilter((uint8_t*)data.data(), height, line_bytes, bytes_per_pixel));
				if (palette.empty())
				{
					for (uint32_t y = 0; y != height; ++y)
					{
						memcpy((uint8_t*)c.pixels.data() + (y * line_bytes), data.data() + 1 + (y * line_size), line_bytes);
					}
				}
				else
				{
					for (uint32_t y = 0; y != height; ++y)
					{
						for (uint32_t x = 0; x != width; ++x)
						{
							const uint_fast16_t idx = static_cast<uint_fast16_t>(static_cast<uint8_t>(data[1 + x + (y * line_size)])) * 3;
							SOUP_RETHROW_FALSE(idx < palette.size());
							memcpy(&c.pixels[(size_t)y * width + x], palette.data() + idx, 3);
						}
					}
				}
				break;
			}

			case TEXT2DWORD("IEND"):
				return c;

			case 0: // Checksum mismatch?
				[[fallthrough]];
			case TEXT2DWORD("IHDR"): // Header again???
				return {};
			}
		}
		return {};
	}

	std::string Canvas::toSvg(unsigned int scale) const
	{
		std::string str = R"(<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width=")";
		str.append(std::to_string(width * scale));
		str.append(R"(" height=")");
		str.append(std::to_string(height * scale));
		str.append(R"(">)");

		std::string rect_suffix = R"(" width=")";
		rect_suffix.append(std::to_string(scale));
		rect_suffix.append(R"(" height=")");
		rect_suffix.append(std::to_string(scale));
		rect_suffix.append("\"/>");
		for (unsigned int y = 0; y != height; ++y)
		{
			for (unsigned int x = 0; x != width; ++x)
			{
				str.append(R"(<rect x=")");
				str.append(std::to_string(x * scale));
				str.append(R"(" y=")");
				str.append(std::to_string(y * scale));
				str.append(R"(" fill="#)");
				str.append(get(x, y).toHex());
				str.append(rect_suffix);
			}
		}
		str.append("</svg>");
		return str;
	}

	std::string Canvas::toPng(uint_fast8_t compression_level) const
	{
		StringWriter sw;
		toPng(sw, compression_level);
		return sw.data;
	}

	// h/t https://www.nayuki.io/page/tiny-png-output
	void Canvas::toPng(Writer& w, uint_fast8_t compression_level) const
	{
		// Write PNG signature and IHDR chunk (33 bytes long)
		uint8_t header[] = {
			// PNG header
			0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A,
			// IHDR chunk
			0x00, 0x00, 0x00, 0x0D, // data length
			'I', 'H', 'D', 'R',
			0, 0, 0, 0,  // 'width' placeholder
			0, 0, 0, 0,  // 'height' placeholder
			0x08, // bit depth (8 bits per palette index)
			0x02, // color type (https://en.wikipedia.org/wiki/PNG#Pixel_format)
			0x00, // compression method (must be 0 for zlib)
			0x00, // filter method(?)
			0x00, // interlace method (0 = no interlace, 1 = Adam7
			0, 0, 0, 0,  // IHDR CRC-32 placeholder
		};
		*reinterpret_cast<uint32_t*>(&header[16]) = Endianness::toBig(width);
		*reinterpret_cast<uint32_t*>(&header[20]) = Endianness::toBig(height);
		*reinterpret_cast<uint32_t*>(&header[29]) = Endianness::toBig(crc32::hash(&header[12], 17)); // CRC32 of the chunk's type + data (but not length)
		w.raw(header, sizeof(header));

		const uint64_t lineSize = static_cast<uint64_t>(width) * 3 + 1;
		const uint64_t uncompSz = lineSize * height;
		SOUP_ASSERT(uncompSz <= static_cast<uint32_t>(INT32_MAX)); // Image too large?

		const size_t lineBytes = static_cast<size_t>(width) * 3;
		std::string compressed;
		{
			std::string raw;
			raw.reserve(static_cast<size_t>(uncompSz));
			for (uint32_t y = 0; y != height; ++y)
			{
				raw.push_back(0); // Filter type 0 (None)
				raw.append(reinterpret_cast<const char*>(pixels.data()) + (y * lineBytes), lineBytes);
			}
			compressed = deflate::compress(raw.data(), raw.size(), compression_level, deflate::WT_ZLIB);
		}

		SOUP_ASSERT(compressed.size() <= static_cast<size_t>(INT32_MAX)); // Compressed image too large for a PNG chunk?

		// IDAT chunk: length, type, data, CRC-32 (over type + data)
		uint8_t idatLen[4];
		*reinterpret_cast<uint32_t*>(&idatLen[0]) = Endianness::toBig(static_cast<uint32_t>(compressed.size()));
		w.raw(idatLen, 4);

		uint8_t idatType[4] = { 'I', 'D', 'A', 'T' };
		w.raw(idatType, 4);

		w.raw(compressed.data(), compressed.size());

		uint32_t crc = crc32::hash(idatType, sizeof(idatType));
		crc = crc32::hash(reinterpret_cast<const uint8_t*>(compressed.data()), compressed.size(), crc);
		uint8_t idatCrc[4];
		*reinterpret_cast<uint32_t*>(&idatCrc[0]) = Endianness::toBig(crc);
		w.raw(idatCrc, 4);

		// IEND chunk
		uint8_t iend[] = {
			0x00, 0x00, 0x00, 0x00, // data length
			'I', 'E', 'N', 'D', // type
			0xAE, 0x42, 0x60, 0x82, // crc
		};
		w.raw(iend, sizeof(iend));
	}

	std::string Canvas::toPpm() const
	{
		std::string res = "P3\n";
		res.append(std::to_string(width));
		res.push_back(' ');
		res.append(std::to_string(height));
		res.append("\n255\n");
		for (const auto& p : pixels)
		{
			res.append(std::to_string(p.r)).push_back(' ');
			res.append(std::to_string(p.g)).push_back(' ');
			res.append(std::to_string(p.b)).push_back('\n');
		}
		return res;
	}

	std::string Canvas::toBmp() const
	{
		StringWriter sw;
		toBmp(sw);
		return sw.data;
	}

	bool Canvas::toBmp(Writer& w) const
	{
		uint16_t s;
		uint32_t i;
		SOUP_IF_UNLIKELY (!(s = 0x4D42, w.u16_le(s))
			|| !(i = static_cast<uint32_t>(40 + (3 * pixels.size())), w.u32_le(i))
			|| !w.skip(4)
			|| !(i = (14 + 40), w.u32_le(i))
			|| !(i = 40, w.u32_le(i))
			|| !(i = width, w.u32_le(i))
			|| !(i = height * -1, w.u32_le(i))
			|| !(s = 1, w.u16_le(s))
			|| !(s = 24, w.u16_le(s))
			|| !(i = 0, w.u32_le(i))
			|| !(i = static_cast<uint32_t>(3 * pixels.size()), w.u32_le(i))
			|| !w.skip(4 + 4 + 4 + 4)
			)
		{
			return false;
		}
		for (const auto& p : pixels)
		{
			SOUP_IF_UNLIKELY (!w.u8(const_cast<uint8_t&>(p.r))
				|| !w.u8(const_cast<uint8_t&>(p.g))
				|| !w.u8(const_cast<uint8_t&>(p.b))
				)
			{
				break;
			}
		}
		return true;
	}
}
