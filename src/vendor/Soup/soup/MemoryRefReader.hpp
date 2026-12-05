#pragma once

#include "Reader.hpp"

#include <cstring> // memcpy

#include "type_traits.hpp"

NAMESPACE_SOUP
{
	class MemoryRefReader : public Reader
	{
	public:
		const uint8_t* data;
		size_t size;
		size_t offset = 0;

		explicit MemoryRefReader() noexcept
			: MemoryRefReader(nullptr, 0)
		{
		}

		MemoryRefReader(const void* data, size_t size) noexcept
			: Reader(), data(reinterpret_cast<const uint8_t*>(data)), size(size)
		{
		}

		template <typename T, SOUP_RESTRICT(!std::is_pointer_v<T>)>
		MemoryRefReader(const T& t) noexcept
			: MemoryRefReader(t.data(), t.size())
		{
		}

		void setData(const void* data, size_t size) noexcept
		{
			this->data = reinterpret_cast<const uint8_t*>(data);
			this->size = size;
			this->offset = 0;
		}

		template <typename T, SOUP_RESTRICT(!std::is_pointer_v<T>)>
		MemoryRefReader& operator =(const T& t) noexcept
		{
			setData(t.data(), t.size());
			return *this;
		}

		bool hasMore() noexcept final
		{
			return offset != size;
		}

		bool raw(void* data, size_t size) noexcept final
		{
			SOUP_RETHROW_FALSE(this->offset + size <= this->size);
			memcpy(reinterpret_cast<char*>(data), this->data + this->offset, size);
			this->offset += size;
			return true;
		}

		[[nodiscard]] std::streamoff getPosition() noexcept final
		{
			return offset;
		}

		void seek(std::streamoff pos) noexcept final
		{
			offset = pos;
		}

		void seekEnd() noexcept final
		{
			offset = size;
		}

		[[nodiscard]] const void* getMemoryView(size_t size) const noexcept final
		{
			SOUP_IF_LIKELY (this->offset + size <= this->size)
			{
				return this->data + this->offset;
			}
			return nullptr;
		}

		bool getLine(std::string& line) SOUP_EXCAL final
		{
			size_t next = std::string_view((const char*)data, size).find('\n', offset);
			SOUP_IF_LIKELY (next != std::string_view::npos)
			{
				line = std::string((const char*)data + offset, next - offset);
				offset = next + 1;
			_remove_cr_and_return_true:
				if (line.back() == '\r')
				{
					line.pop_back();
				}
				return true;
			}
			// We're on the last line
			if (offset != size) // Not the last byte?
			{
				line = std::string((const char*)data + offset, size - offset);
				offset = size;
				goto _remove_cr_and_return_true;
			}
			return false;
		}

		// Forcefully devirtualize and inline some primitives

		bool u8(uint8_t& v) noexcept
		{
			return primitive<uint8_t, true>(v);
		}

		bool u16_be(uint16_t& v) noexcept
		{
			return primitive<uint16_t, ENDIAN_NATIVE == ENDIAN_BIG>(v);
		}

		bool u16_le(uint16_t& v) noexcept
		{
			return primitive<uint16_t, ENDIAN_NATIVE == ENDIAN_LITTLE>(v);
		}

		bool u32_be(uint32_t& v) noexcept
		{
			return primitive<uint32_t, ENDIAN_NATIVE == ENDIAN_BIG>(v);
		}

		bool u32_le(uint32_t& v) noexcept
		{
			return primitive<uint32_t, ENDIAN_NATIVE == ENDIAN_LITTLE>(v);
		}

		bool u64_be(uint64_t& v) noexcept
		{
			return primitive<uint64_t, ENDIAN_NATIVE == ENDIAN_BIG>(v);
		}

		bool u64_le(uint64_t& v) noexcept
		{
			return primitive<uint64_t, ENDIAN_NATIVE == ENDIAN_LITTLE>(v);
		}

	private:
		template <typename T, bool native_endianness>
		[[nodiscard]] bool primitive(T& v) noexcept
		{
			SOUP_RETHROW_FALSE(this->offset + sizeof(T) <= this->size);
			v = *reinterpret_cast<const T*>(this->data + this->offset);
			this->offset += sizeof(T);
			if constexpr (!native_endianness)
			{
				v = Endianness::invert(v);
			}
			return true;
		}
	};
}
