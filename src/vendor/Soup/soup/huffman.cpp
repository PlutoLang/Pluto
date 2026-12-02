#include "huffman.hpp"

#include "bitutil.hpp"

NAMESPACE_SOUP
{
	void huffman::codes(uint16_t codes[], const uint8_t lengths[], uint_fast16_t num_symbols) noexcept
	{
		constexpr uint_fast16_t MAX_LENGTH = 15;

		uint_fast16_t bl_count[MAX_LENGTH + 1] = {};
		uint16_t next_code[MAX_LENGTH + 2] = {};

		// Step 1: count the number of codes for each code length.
		for (uint_fast16_t i = 0; i != num_symbols; ++i)
		{
			const uint8_t len = lengths[i];
			if (len <= MAX_LENGTH)
			{
				bl_count[len]++;
			}
		}
		bl_count[0] = 0;

		// Step 2: find the numerical value of the smallest code for each length.
		{
			uint16_t code = 0;
			for (uint_fast16_t length = 1; length <= MAX_LENGTH; length++)
			{
				code = (code + bl_count[length - 1]) << 1;
				next_code[length] = code;
			}
		}

		// Step 3: assign consecutive values to all symbols of the same length, in symbol order.
		for (uint_fast16_t i = 0; i != num_symbols; ++i)
		{
			const uint8_t len = lengths[i];
			if (len != 0 && len <= MAX_LENGTH)
			{
				codes[i] = bitutil::reverse(next_code[len]++, len);
			}
			else
			{
				codes[i] = 0;
			}
		}
	}

	bool huffman::Decoder::prepareTable(unsigned int* rev_symbol_table, const int read_symbols, const int symbols, const uint8_t code_length[]) noexcept
	{
		int num_symbols_per_len[16];
		int i;

		if (read_symbols < 0 || read_symbols > kMaxSymbols || symbols < 0 || symbols > kMaxSymbols || read_symbols > symbols)
		{
			return false;
		}
		this->symbols_ = symbols;


		for (i = 0; i < 16; ++i)
			num_symbols_per_len[i] = 0;

		for (i = 0; i < read_symbols; ++i)
		{
			if (code_length[i] >= 16)
			{
				return false;
			}
			num_symbols_per_len[code_length[i]]++;
		}

		this->starting_pos_[0] = 0;
		this->num_sorted_ = 0;
		for (i = 1; i != 16; ++i)
		{
			this->starting_pos_[i] = this->num_sorted_;
			this->num_sorted_ += num_symbols_per_len[i];
		}

		for (i = 0; i < symbols; ++i)
			rev_symbol_table[i] = -1;

		for (i = 0; i < read_symbols; ++i)
		{
			if (code_length[i])
				rev_symbol_table[this->starting_pos_[code_length[i]]++] = i;
		}

		return true;
	}

	bool huffman::Decoder::finaliseTable(unsigned int* rev_symbol_table) noexcept
	{
		const int symbols = this->symbols_;
		unsigned int canonical_code_word = 0;
		unsigned int* rev_code_length_table = rev_symbol_table + symbols;
		int canonical_length = 1;
		int i;

		for (i = 0; i != (1 << kFastSymbolBits); ++i)
		{
			this->fast_symbol_[i] = 0;
		}
		for (i = 0; i != 16; ++i)
		{
			this->start_index_[i] = 0;
		}

		i = 0;
		while (i < this->num_sorted_)
		{
			if (canonical_length >= 16)
			{
				return false;
			}
			this->start_index_[canonical_length] = i - canonical_code_word;

			while (i < this->starting_pos_[canonical_length])
			{
				if (i >= symbols)
				{
					return false;
				}
				rev_code_length_table[i] = canonical_length;

				if (canonical_code_word >= (1U << canonical_length))
				{
					return false;
				}

				if (canonical_length <= kFastSymbolBits)
				{
					unsigned int rev_word;

					/* Get upside down codeword (branchless method by Eric Biggers) */
					rev_word = ((canonical_code_word & 0x5555) << 1) | ((canonical_code_word & 0xaaaa) >> 1);
					rev_word = ((rev_word & 0x3333) << 2) | ((rev_word & 0xcccc) >> 2);
					rev_word = ((rev_word & 0x0f0f) << 4) | ((rev_word & 0xf0f0) >> 4);
					rev_word = ((rev_word & 0x00ff) << 8) | ((rev_word & 0xff00) >> 8);
					rev_word = rev_word >> (16 - canonical_length);

					int slots = 1 << (kFastSymbolBits - canonical_length);
					while (slots)
					{
						this->fast_symbol_[rev_word] = (rev_symbol_table[i] & 0xffffff) | (canonical_length << 24);
						rev_word += (1 << canonical_length);
						slots--;
					}
				}

				i++;
				canonical_code_word++;
			}
			canonical_length++;
			canonical_code_word <<= 1;
		}

		while (i < symbols)
		{
			rev_symbol_table[i] = -1;
			rev_code_length_table[i++] = 0;
		}

		return true;
	}
	
	bool huffman::Decoder::readLength(const unsigned int* tables_rev_symbol_table, const int read_symbols, const int symbols, unsigned char* code_length, MemoryBitReader& bit_reader) noexcept
	{
		int i;
		if (read_symbols < 0 || symbols < 0 || read_symbols > symbols)
			return false;

		i = 0;
		unsigned int previous_length = 0;

		while (i < read_symbols)
		{
			unsigned int length = this->readValue(tables_rev_symbol_table, bit_reader);
			if (length == -1)
				return false;

			if (length < 16)
			{
				previous_length = length;
				code_length[i++] = previous_length;
			}
			else
			{
				unsigned int run_length = 0;

				if (length == 16)
				{
					uint8_t extra_run_length;
					SOUP_RETHROW_FALSE(bit_reader.u8(2, extra_run_length));
					run_length = 3 + static_cast<unsigned int>(extra_run_length);
				}
				else if (length == 17)
				{
					uint8_t extra_run_length;
					SOUP_RETHROW_FALSE(bit_reader.u8(3, extra_run_length));
					previous_length = 0;
					run_length = 3 + static_cast<unsigned int>(extra_run_length);
				}
				else if (length == 18)
				{
					uint8_t extra_run_length;
					SOUP_RETHROW_FALSE(bit_reader.u8(7, extra_run_length));
					previous_length = 0;
					run_length = 11 + static_cast<unsigned int>(extra_run_length);
				}

				while (run_length && i < read_symbols)
				{
					code_length[i++] = previous_length;
					run_length--;
				}
			}
		}

		while (i < symbols)
			code_length[i++] = 0;
		return true;
	}
}
