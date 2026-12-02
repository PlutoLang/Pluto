#pragma once

#include <cstddef>

#include "BitReaderBase.hpp"
#include "type_traits.hpp"

NAMESPACE_SOUP
{
	class MemoryBitReader : public BitReaderBase<MemoryBitReader>
	{
	public:
		const uint8_t* data;
		size_t size;
		size_t offset = 0;

		MemoryBitReader(const void* _data, size_t size) noexcept
			: data(reinterpret_cast<const uint8_t*>(_data)), size(size)
		{
		}

		template <typename T, SOUP_RESTRICT(!std::is_pointer_v<T>)>
		MemoryBitReader(const T& t) noexcept
			: MemoryBitReader(t.data(), t.size())
		{
		}

		[[nodiscard]] size_t getBitPosition() const noexcept
		{
			return offset * 8 - buffer_size;
		}

		void finishByte() noexcept
		{
			const auto buffered_bytes = buffer_size / 8;
			buffer_data = 0;
			buffer_size = 0;
			offset -= buffered_bytes;
		}

		bool _refill() noexcept
		{
			SOUP_RETHROW_FALSE(offset < size);
			buffer_data |= (static_cast<uint32_t>(data[offset++]) << buffer_size);
			buffer_size += 8;
			return true;
		}
	};
}
