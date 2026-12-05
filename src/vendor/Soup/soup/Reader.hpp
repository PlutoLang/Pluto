#pragma once

#include <cstring> // memset

#include "ioBase.hpp"

#include "fwd.hpp"

#include "bitutil.hpp"

NAMESPACE_SOUP
{
	class Reader : public ioBase<true>
	{
	public:
		using ioBase::ioBase;

		[[nodiscard]] virtual bool hasMore() noexcept = 0;
		virtual void seek(std::streamoff pos) = 0;
		void seekBegin() { seek(0); }
		virtual void seekEnd() = 0;

		[[nodiscard]] size_t getRemainingBytes()
		{
			const size_t pos = getPosition();
			seekEnd();
			const size_t remaining = (getPosition() - pos);
			seek(pos);
			return remaining;
		}

		bool skip(size_t len)
		{
			seek(getPosition() + len);
			return true;
		}

		[[nodiscard]] virtual const void* getMemoryView(size_t size) const noexcept { return nullptr; }

		// Variable-length 64-bit integer codings that take at most 9 bytes. (https://github.com/calamity-inc/u64_dyn)
		bool u64_dyn(uint64_t& v) noexcept;
		bool u64_dyn_b(uint64_t& v) noexcept;
		bool u64_dyn_p(uint64_t& v) noexcept;
		bool u64_dyn_bp(uint64_t& v) noexcept;
		bool i64_dyn_a(int64_t& v) noexcept;
		bool i64_dyn_b(int64_t& v) noexcept;
		bool i64_dyn_p(int64_t& v) noexcept;
		bool i64_dyn_bp(int64_t& v) noexcept;
		[[deprecated("Renamed to i64_dyn_a")]] bool i64_dyn(int64_t& v) noexcept { return i64_dyn_a(v); }
		[[deprecated("Renamed to u64_dyn_b")]] bool u64_dyn_v2(uint64_t& v) noexcept { return u64_dyn_b(v); }
		[[deprecated("Renamed to i64_dyn_b")]] bool i64_dyn_v2(int64_t& v) noexcept { return i64_dyn_b(v); }

		template <typename Int>
		[[deprecated("Renamed to omb")]] bool om(Int& v) noexcept { return omb(v); }

		// An integer where every byte's most significant bit is used to indicate if another byte follows, most significant byte first.
		template <typename Int>
		bool omb(Int& v) noexcept
		{
			v = {};
			uint8_t byte;
			while (u8(byte))
			{
				v <<= 7;
				v |= (byte & 0x7F);
				if (!(byte & 0x80))
				{
					return true;
				}
			}
			return false;
		}

		// An integer where every byte's most significant bit is used to indicate if another byte follows, least significant byte first. This is compatible with unsigned LEB128.
		template <typename Int, bool reject_overlong = false, bool reject_overflow = false>
		bool oml(Int& v) noexcept
		{
			v = {};
			uint8_t byte;
			uint8_t shift = 0;
			while (u8(byte))
			{
				v |= (static_cast<Int>(byte & 0x7F) << shift);
				if (!(byte & 0x80))
				{
					if constexpr (reject_overflow)
					{
						//if (shift >= (sizeof(Int) * 8))
						{
							SOUP_IF_UNLIKELY (((static_cast<std::make_unsigned_t<Int>>(byte) << shift) >> shift) != byte)
							{
								return false;
							}
						}
					}
					return true;
				}
				shift += 7;
				if constexpr (reject_overlong)
				{
					SOUP_IF_UNLIKELY (shift >= sizeof(Int) * 8)
					{
						return false;
					}
				}
			}
			return false;
		}
#if SOUP_X86 && SOUP_BITS == 64
		// OFB = Optimised for big numbers. Prefer the above function if you don't wanna do benchmarking.
		bool oml_ofb(uint32_t& v) noexcept;
		bool oml_ofb(uint64_t& v) noexcept;
	protected:
		bool oml_bmi2(uint32_t& v) noexcept;
		bool oml_bmi2_sse41(uint64_t& v) noexcept;
	public:
#endif

		// Signed LEB128.
		template <typename Int, bool reject_overlong = false, bool reject_overflow = false>
		bool soml(Int& v) noexcept
		{
			v = {};
			uint8_t byte;
			uint8_t shift = 0;
			while (u8(byte))
			{
				v |= (static_cast<Int>(byte & 0x7F) << shift);
				shift += 7;
				if (!(byte & 0x80))
				{
					if constexpr (reject_overflow)
					{
						if (shift >= sizeof(Int) * 8)
						{
							const uint8_t used_bits = 8 - ((shift - 7) % 8);
							const uint8_t mask = (0x7F << used_bits) & 0x7F;
							const bool sign = v < 0;
							const uint8_t expected = sign ? mask : 0;
							SOUP_IF_UNLIKELY((byte & mask) != expected)
							{
								return false;
							}
						}
					}
					if (shift < (sizeof(Int) * 8) && (byte & 0x40))
					{
						v |= (~0 << shift);
					}
					return true;
				}
				if constexpr (reject_overlong)
				{
					SOUP_IF_UNLIKELY (shift >= sizeof(Int) * 8)
					{
						return false;
					}
				}
			}
			return false;
		}

		bool mysql_lenenc(uint64_t& v) noexcept
		{
			uint8_t first;
			if (u8(first))
			{
				if (first < 0xFB)
				{
					v = first;
					return true;
				}
				// 0xFB = NULL
				if (first == 0xFC)
				{
					uint16_t val;
					if (u16_le(val))
					{
						v = val;
						return true;
					}
				}
				if (first == 0xFD)
				{
					uint32_t val;
					if (u24_le(val))
					{
						v = val;
						return true;
					}
				}
				if (first == 0xFE)
				{
					uint64_t val;
					if (u64_le(val))
					{
						v = val;
						return true;
					}
				}
				// 0xFF = undocumented
			}
			return false;
		}

		// Null-terminated string.
		bool str_nt(std::string& v) SOUP_EXCAL
		{
			v.clear();
			while (true)
			{
				char c;
				SOUP_RETHROW_FALSE(ioBase::c(c));
				if (c == 0)
				{
					break;
				}
				v.push_back(c);
			}
			return true;
		}

		// Length-prefixed string.
		template <typename T>
		bool str_lp(std::string& v, const T max_len = -1) SOUP_EXCAL
		{
			T len;
			return ser<T>(len) && len <= max_len && str(static_cast<size_t>(len), v);
		}

		// Length-prefixed string, using u64_dyn for the length prefix.
		bool str_lp_u64_dyn(std::string& v) SOUP_EXCAL
		{
			uint64_t len;
			return u64_dyn(len) && str((size_t)len, v);
		}

		// Length-prefixed string, using u64_dyn_b for the length prefix.
		bool str_lp_u64_dyn_b(std::string& v) SOUP_EXCAL
		{
			uint64_t len;
			return u64_dyn_b(len) && str((size_t)len, v);
		}

		// Length-prefixed string, using u64_dyn_bp for the length prefix.
		bool str_lp_u64_dyn_bp(std::string& v) SOUP_EXCAL
		{
			uint64_t len;
			return u64_dyn_bp(len) && str((size_t)len, v);
		}

		// Length-prefixed string, using mysql_lenenc for the length prefix.
		bool str_lp_mysql(std::string& v)
		{
			uint64_t len;
			return mysql_lenenc(len) && str((size_t)len, v);
		}

		// String with known length.
		bool str(size_t len, std::string& v) SOUP_EXCAL
		{
			v = std::string(len, '\0');
			return raw(v.data(), len);
		}

		// String with known length.
		bool str(size_t len, char* v) SOUP_EXCAL
		{
			memset(v, 0, len);
			return raw(v, len);
		}

		// std::vector<uint8_t> with u8 size prefix.
		bool vec_u8_u8(std::vector<uint8_t>& v) SOUP_EXCAL
		{
			uint8_t len;
			SOUP_RETHROW_FALSE(u8(len));
			v.clear();
			v.reserve(len);
			while (len--)
			{
				uint8_t entry;
				SOUP_RETHROW_FALSE(u8(entry));
				v.emplace_back(std::move(entry));
			}
			return true;
		}

		// vector of u16 with u16 byte length prefix, using big endian over-the-wire.
		bool vec_u16_bl_u16_be(std::vector<uint16_t>& v) SOUP_EXCAL
		{
			uint16_t len;
			SOUP_RETHROW_FALSE(ioBase::u16_be(len));
			v.clear();
			v.reserve(len / 2);
			for (; len >= sizeof(uint16_t); len -= sizeof(uint16_t))
			{
				uint16_t entry;
				SOUP_RETHROW_FALSE(ioBase::u16_be(entry));
				v.emplace_back(entry);
			}
			return true;
		}

		// vector of str_nt with u64_dyn length prefix.
		bool vec_str_nt_u64_dyn(std::vector<std::string>& v) SOUP_EXCAL
		{
			uint64_t len;
			SOUP_RETHROW_FALSE(u64_dyn(len));
			v.clear();
			v.reserve((size_t)len);
			for (; len != 0; --len)
			{
				std::string entry;
				SOUP_RETHROW_FALSE(str_nt(entry));
				v.emplace_back(std::move(entry));
			}
			return true;
		}

		// vector of str_lp<u24_be_t> with u24_be byte length prefix.
		bool vec_str_lp_u24_bl_u24_be(std::vector<std::string>& v) SOUP_EXCAL
		{
			uint32_t len;
			SOUP_RETHROW_FALSE(ioBase::u24_be(len));
			v.clear();
			while (len >= 3)
			{
				std::string entry;
				SOUP_RETHROW_FALSE(str_lp<u24_be_t>(entry));
				len -= ((uint32_t)entry.size() + 3);
				v.emplace_back(std::move(entry));
			}
			return true;
		}

		// vector of str_lp<u8_t> with u16_be byte length prefix.
		bool vec_str_lp_u8_bl_u16_be(std::vector<std::string>& v) SOUP_EXCAL
		{
			uint16_t len;
			SOUP_RETHROW_FALSE(ioBase::u16_be(len));
			v.clear();
			while (len >= 1)
			{
				std::string entry;
				SOUP_RETHROW_FALSE(str_lp<u8_t>(entry));
				len -= ((uint16_t)entry.size() + 1);
				v.emplace_back(std::move(entry));
			}
			return true;
		}

		// Null-terminated vector of str_lp<u8_t>.
		bool vec_nt_str_lp_u8(std::vector<std::string>& v) SOUP_EXCAL
		{
			v.clear();
			while (true)
			{
				std::string entry;
				SOUP_RETHROW_FALSE(str_lp<u8_t>(entry));
				if (entry.empty())
				{
					break;
				}
				v.emplace_back(std::move(entry));
			}
			return true;
		}

		// Reader-specific. Lines are outputted without their ending markers.
		virtual bool getLine(std::string& line) SOUP_EXCAL
		{
			line.clear();
			char c;
			while (ioBase::c(c))
			{
				if (c == '\n')
				{
				_remove_cr_and_return_true:
					if (line.back() == '\r')
					{
						line.pop_back();
					}
					return true;
				}
				line.push_back(c);
			}
			SOUP_RETHROW_FALSE(!line.empty());
			goto _remove_cr_and_return_true;
		}
	};
}
