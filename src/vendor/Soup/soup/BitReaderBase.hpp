#pragma once

#include "base.hpp"

#include <cstdint>

NAMESPACE_SOUP
{
	template <typename Impl>
	struct BitReaderBase
	{
		uint32_t buffer_data = 0;
		uint_fast8_t buffer_size = 0;

		bool b(bool& out) noexcept
		{
			if (buffer_size == 0)
			{
				SOUP_RETHROW_FALSE(static_cast<Impl*>(this)->_refill());
			}
			out = buffer_data & 1;
			buffer_data >>= 1;
			buffer_size -= 1;
			return true;
		}

		bool u8(uint_fast8_t bits, uint8_t& out) noexcept
		{
			SOUP_ASSUME(bits <= 8);
			if (buffer_size < bits)
			{
				SOUP_RETHROW_FALSE(static_cast<Impl*>(this)->_refill());
			}
			out = buffer_data & ((1 << bits) - 1);
			buffer_data >>= bits;
			buffer_size -= bits;
			return true;
		}

		template <typename T>
		bool t(uint_fast8_t bits, T& out) noexcept
		{
			uint_fast8_t i = 0;
			out = 0;
			uint8_t tmp;
			while (bits > 8)
			{
				SOUP_RETHROW_FALSE(this->u8(8, tmp));
				out |= (tmp << i);
				i += 8;
				bits -= 8;
			}
			SOUP_RETHROW_FALSE(this->u8(bits, tmp));
			out |= (tmp << i);
			return true;
		}

		[[nodiscard]] uint16_t peek16() noexcept
		{
			while (buffer_size < 16 && static_cast<Impl*>(this)->_refill());
			return buffer_data & 0xffff;
		}

		void discardPeeked(uint_fast8_t bits) noexcept
		{
			SOUP_ASSUME(bits >= buffer_size);
			buffer_data >>= bits;
			buffer_size -= bits;
		}
	};
}
