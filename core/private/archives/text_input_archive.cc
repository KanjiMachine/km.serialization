//!
//! @file   km/serialization/archives/text_input_archive.h
//! @author KanjiMachine
//! @brief  Output serialization archive that deserializes data from a flat one-line textual format.
//!

#include "archives/text_input_archive.h"

// C++
#include <cstring>
#include <memory>

// km.common
#include <km/base64.h>
#include <km/constexpr_utils.h>
#include <km/number_utils.h>

#include "interfaces/bit_set.h"
#include "interfaces/blob.h"
#include "interfaces/container.h"
#include "interfaces/string.h"
#include "stream.h"
#include "text_archives.h"

namespace km::serialization
{

namespace detail_text_input_archive
{

//! @brief Map from an archive encoding to the corresponding Unicode encoding value.
//! A value of type text_archive_encoding must be used as index of this map.
static constexpr unicode::encoding encoding_by_archive_encoding[] = {
	unicode::encoding::utf8,
	unicode::encoding::utf16le,
	unicode::encoding::utf16be,
	unicode::encoding::utf32le,
	unicode::encoding::utf32be
};

//! @brief Map from an archive encoding to its name.
//! The name will be embedded in error messages.
//! A value of type text_archive_encoding must be used as index of this map.
static constexpr char const* encoding_name_by_archive_encoding[] = {
	detail_text_archives::traits::encoding_name_v<unicode::encoding::utf8>,
	detail_text_archives::traits::encoding_name_v<unicode::encoding::utf16le>,
	detail_text_archives::traits::encoding_name_v<unicode::encoding::utf16be>,
	detail_text_archives::traits::encoding_name_v<unicode::encoding::utf32le>,
	detail_text_archives::traits::encoding_name_v<unicode::encoding::utf32be>
};

//! @brief Fill the decoding buffer from the input stream.
//! This function reads data from the stream until a code unit with value 0 is found or the end of the stream is reached.
//! @tparam Encoding The encoding.
//! @param t_decoding_buffer The decoding buffer.
//! @param t_input_stream The input stream.
//! @param t_archive The text input archive.
template<text_archive_encoding Encoding>
static void _fill_decoding_buffer(std::vector<std::byte>& t_decoding_buffer, stream& t_input_stream, text_input_archive& t_archive)
{
	static_assert(static_cast<std::size_t>(Encoding) < array_size(encoding_by_archive_encoding), "fill_decoding_buffer: Unexpected encoding value.");
	static_assert(static_cast<std::size_t>(Encoding) < array_size(encoding_name_by_archive_encoding), "fill_decoding_buffer: Unexpected encoding value.");

	constexpr unicode::encoding encoding = encoding_by_archive_encoding[static_cast<std::size_t>(Encoding)];
	constexpr std::size_t code_unit_size = unicode::code_unit_size<encoding>();
	std::byte code_unit_buffer[code_unit_size];
	bool keep_going = true;
	while (keep_going)
	{
		std::size_t const bytes_read = t_input_stream.read(code_unit_buffer);
		if (bytes_read == code_unit_size)
		{
			// Read a full code unit.
			std::byte check = code_unit_buffer[0];
			for (std::size_t i = 1; i < code_unit_size; ++i)
			{
				check |= code_unit_buffer[i];
			}

			if (check != std::byte{})
			{
				// The code unit is not the code point 0.
				// Push it into the decoding buffer.
				for (std::byte code_unit_byte : code_unit_buffer)
				{
					t_decoding_buffer.emplace_back(code_unit_byte);
				}
			}
			else
			{
				// The code unit is the code point 0.
				// Stop here.
				keep_going = false;
			}
		}
		else
		{
			// Failed to read a full code unit.
			if (bytes_read == 0)
			{
				// End of stream.
				keep_going = false;
			}
			else
			{
				// The stream didn't contain a full code unit.
				if (t_input_stream.is_seekable())
				{
					std::size_t const offset = t_input_stream.tell() - bytes_read;
					throw runtime_error{
						t_archive,
						"km::serialization::text_input_archive failed to read a full %s code unit at offset %zu; read %zu out of %zu bytes needed.",
						encoding_name_by_archive_encoding[static_cast<std::size_t>(Encoding)],
						offset,
						bytes_read,
						code_unit_size
					};
				}
				else
				{
					throw runtime_error{
						t_archive,
						"km::serialization::text_input_archive failed to read a full %s code unit; read %zu out of %zu bytes needed.",
						encoding_name_by_archive_encoding[static_cast<std::size_t>(Encoding)],
						bytes_read,
						code_unit_size
					};
				}
			}
		}
	}
}

//! @brief Find the end of the decoding buffer.
//! The end of the decoding buffer is the offset of the first code unit with value 0 if one is found; otherwise, it will be the end of the span itself.
//! @tparam Encoding The encoding.
//! @param t_decoding_buffer The decoding buffer.
//! @param t_archive The text input archive.
template<text_archive_encoding Encoding>
static std::size_t _find_end_of_decoding_buffer(span<std::byte const> t_decoding_buffer, text_input_archive& t_archive)
{
	static_assert(static_cast<std::size_t>(Encoding) < array_size(encoding_by_archive_encoding), "find_end_of_decoding_buffer: Unexpected encoding value.");
	static_assert(static_cast<std::size_t>(Encoding) < array_size(encoding_name_by_archive_encoding), "find_end_of_decoding_buffer: Unexpected encoding value.");

	constexpr unicode::encoding encoding = encoding_by_archive_encoding[static_cast<std::size_t>(Encoding)];
	constexpr std::size_t code_unit_size = unicode::code_unit_size<encoding>();
	std::size_t buffer_size = t_decoding_buffer.get_size();
	std::size_t offset = 0;
	bool keep_going = true;
	while (keep_going)
	{
		if (buffer_size >= code_unit_size)
		{
			// Read a full code unit.
			std::byte check = t_decoding_buffer[offset];
			for (std::size_t i = 1; i < code_unit_size; ++i)
			{
				check |= t_decoding_buffer[offset + i];
			}

			if (check != std::byte{})
			{
				// The code unit is not the code point 0.
				// Check the next code unit.
				offset += code_unit_size;
				buffer_size -= code_unit_size;
			}
			else
			{
				// The code unit is the code point 0.
				// Stop here.
				keep_going = false;
			}
		}
		else
		{
			// A full code unit is not available.
			if (buffer_size == 0)
			{
				// End of buffer.
				keep_going = false;
			}
			else
			{
				// The buffer didn't contain a full code unit.
				std::size_t const offset = t_decoding_buffer.get_size() - buffer_size;
				throw runtime_error{
					t_archive,
					"km::serialization::text_input_archive didn't find a full %s code unit at offset %zu; there's only %zu bytes available out of %zu bytes needed.",
					encoding_name_by_archive_encoding[static_cast<std::size_t>(Encoding)],
					offset,
					buffer_size,
					code_unit_size
				};
			}
		}
	}

	return offset;
}

//! @brief Signature of the function fill_decoding_buffer().
using fill_decoding_buffer_t = void(*)(std::vector<std::byte>&, stream&, text_input_archive&);

//! @brief Signature of the function find_end_of_decoding_buffer().
using find_end_of_decoding_buffer_t = std::size_t(*)(span<std::byte const>, text_input_archive&);

//! @brief Struct holding encoding-related functions.
struct encoding_functions
{
	fill_decoding_buffer_t fill_decoding_buffer;
	find_end_of_decoding_buffer_t find_end_of_decoding_buffer;

	template<text_archive_encoding Encoding>
	static constexpr encoding_functions by_encoding() noexcept
	{
		return {
			&_fill_decoding_buffer<Encoding>,
			&_find_end_of_decoding_buffer<Encoding>,
		};
	}
};

//! @brief Map between an archive encoding and a set of encoding-related functions.
//! A value of type text_archive_encoding must be used as index of this map.
static constexpr encoding_functions functions_by_encoding[] = {
	encoding_functions::by_encoding<text_archive_encoding::utf8>(),
	encoding_functions::by_encoding<text_archive_encoding::utf16le>(),
	encoding_functions::by_encoding<text_archive_encoding::utf16be>(),
	encoding_functions::by_encoding<text_archive_encoding::utf32le>(),
	encoding_functions::by_encoding<text_archive_encoding::utf32be>()
};

//! @brief ASCII escape table used for input.
//! This table maps ASCII code points (used as index) to the character it represents when it's part of an escape sequence (the escape character followed by the escape code point).
//! If the mapped value is an invalid code point, then the escape sequence is considered invalid.
//! @note This table must be the reverse of 'detail_text_output_archive::ascii_output_escape_table'.
static constexpr unicode::code_point ascii_input_escape_table[] = {
	/* 0x00 is not an escape code point */ unicode::code_point{},
	/* 0x01 is not an escape code point */ unicode::code_point{},
	/* 0x02 is not an escape code point */ unicode::code_point{},
	/* 0x03 is not an escape code point */ unicode::code_point{},
	/* 0x04 is not an escape code point */ unicode::code_point{},
	/* 0x05 is not an escape code point */ unicode::code_point{},
	/* 0x06 is not an escape code point */ unicode::code_point{},
	/* 0x07 is not an escape code point */ unicode::code_point{},
	/* 0x08 is not an escape code point */ unicode::code_point{},
	/* 0x09 is not an escape code point */ unicode::code_point{},
	/* 0x0A is not an escape code point */ unicode::code_point{},
	/* 0x0B is not an escape code point */ unicode::code_point{},
	/* 0x0C is not an escape code point */ unicode::code_point{},
	/* 0x0D is not an escape code point */ unicode::code_point{},
	/* 0x0E is not an escape code point */ unicode::code_point{},
	/* 0x0F is not an escape code point */ unicode::code_point{},
	/* 0x10 is not an escape code point */ unicode::code_point{},
	/* 0x11 is not an escape code point */ unicode::code_point{},
	/* 0x12 is not an escape code point */ unicode::code_point{},
	/* 0x13 is not an escape code point */ unicode::code_point{},
	/* 0x14 is not an escape code point */ unicode::code_point{},
	/* 0x15 is not an escape code point */ unicode::code_point{},
	/* 0x16 is not an escape code point */ unicode::code_point{},
	/* 0x17 is not an escape code point */ unicode::code_point{},
	/* 0x18 is not an escape code point */ unicode::code_point{},
	/* 0x19 is not an escape code point */ unicode::code_point{},
	/* 0x1A is not an escape code point */ unicode::code_point{},
	/* 0x1B is not an escape code point */ unicode::code_point{},
	/* 0x1C is not an escape code point */ unicode::code_point{},
	/* 0x1D is not an escape code point */ unicode::code_point{},
	/* 0x1E is not an escape code point */ unicode::code_point{},
	/* 0x1F is not an escape code point */ unicode::code_point{},
	/* 0x20 is not an escape code point */ unicode::code_point{},
	/* 0x21 is not an escape code point */ unicode::code_point{},
	/* 0x22 is not an escape code point */ unicode::code_point{},
	/* 0x23 is not an escape code point */ unicode::code_point{},
	/* 0x24 is not an escape code point */ unicode::code_point{},
	/* 0x25 is not an escape code point */ unicode::code_point{},
	/* 0x26 is not an escape code point */ unicode::code_point{},
	/* 0x27 is not an escape code point */ unicode::code_point{},
	/* 0x28 is not an escape code point */ unicode::code_point{},
	/* 0x29 is not an escape code point */ unicode::code_point{},
	/* 0x2A is \*                       */ unicode::code_point{ 0x002Au }, // Empty string.
	/* 0x2B is not an escape code point */ unicode::code_point{},
	/* 0x2C is not an escape code point */ unicode::code_point{},
	/* 0x2D is not an escape code point */ unicode::code_point{},
	/* 0x2E is not an escape code point */ unicode::code_point{},
	/* 0x2F is not an escape code point */ unicode::code_point{},
	/* 0x30 is \0                       */ unicode::code_point{ 0x0000u }, // Null character.
	/* 0x31 is not an escape code point */ unicode::code_point{},
	/* 0x32 is not an escape code point */ unicode::code_point{},
	/* 0x33 is not an escape code point */ unicode::code_point{},
	/* 0x34 is not an escape code point */ unicode::code_point{},
	/* 0x35 is not an escape code point */ unicode::code_point{},
	/* 0x36 is not an escape code point */ unicode::code_point{},
	/* 0x37 is not an escape code point */ unicode::code_point{},
	/* 0x38 is not an escape code point */ unicode::code_point{},
	/* 0x39 is not an escape code point */ unicode::code_point{},
	/* 0x3A is not an escape code point */ unicode::code_point{},
	/* 0x3B is \;                       */ unicode::code_point{ 0x003Bu }, // Field separator character.
	/* 0x3C is not an escape code point */ unicode::code_point{},
	/* 0x3D is not an escape code point */ unicode::code_point{},
	/* 0x3E is not an escape code point */ unicode::code_point{},
	/* 0x3F is not an escape code point */ unicode::code_point{},
	/* 0x40 is not an escape code point */ unicode::code_point{},
	/* 0x41 is not an escape code point */ unicode::code_point{},
	/* 0x42 is not an escape code point */ unicode::code_point{},
	/* 0x43 is not an escape code point */ unicode::code_point{},
	/* 0x44 is not an escape code point */ unicode::code_point{},
	/* 0x45 is not an escape code point */ unicode::code_point{},
	/* 0x46 is not an escape code point */ unicode::code_point{},
	/* 0x47 is not an escape code point */ unicode::code_point{},
	/* 0x48 is not an escape code point */ unicode::code_point{},
	/* 0x49 is not an escape code point */ unicode::code_point{},
	/* 0x4A is not an escape code point */ unicode::code_point{},
	/* 0x4B is not an escape code point */ unicode::code_point{},
	/* 0x4C is not an escape code point */ unicode::code_point{},
	/* 0x4D is not an escape code point */ unicode::code_point{},
	/* 0x4E is not an escape code point */ unicode::code_point{},
	/* 0x4F is not an escape code point */ unicode::code_point{},
	/* 0x50 is not an escape code point */ unicode::code_point{},
	/* 0x51 is not an escape code point */ unicode::code_point{},
	/* 0x52 is not an escape code point */ unicode::code_point{},
	/* 0x53 is not an escape code point */ unicode::code_point{},
	/* 0x54 is not an escape code point */ unicode::code_point{},
	/* 0x55 is not an escape code point */ unicode::code_point{},
	/* 0x56 is not an escape code point */ unicode::code_point{},
	/* 0x57 is not an escape code point */ unicode::code_point{},
	/* 0x58 is not an escape code point */ unicode::code_point{},
	/* 0x59 is not an escape code point */ unicode::code_point{},
	/* 0x5A is not an escape code point */ unicode::code_point{},
	/* 0x5B is \[                       */ unicode::code_point{ 0x005Bu }, // Container open character.
	/* 0x5C is \\                       */ unicode::code_point{ 0x005Cu }, // Escape character.
	/* 0x5D is \]                       */ unicode::code_point{ 0x005Du }, // Container close character.
	/* 0x5E is not an escape code point */ unicode::code_point{},
	/* 0x5F is not an escape code point */ unicode::code_point{},
	/* 0x60 is not an escape code point */ unicode::code_point{},
	/* 0x61 is \a                       */ unicode::code_point{ 0x0007u }, // Bell alert character.
	/* 0x62 is \b                       */ unicode::code_point{ 0x0008u }, // Backspace character.
	/* 0x63 is not an escape code point */ unicode::code_point{},
	/* 0x64 is not an escape code point */ unicode::code_point{},
	/* 0x65 is not an escape code point */ unicode::code_point{},
	/* 0x66 is \f                       */ unicode::code_point{ 0x000Cu }, // Form feed character.
	/* 0x67 is not an escape code point */ unicode::code_point{},
	/* 0x68 is not an escape code point */ unicode::code_point{},
	/* 0x69 is not an escape code point */ unicode::code_point{},
	/* 0x6A is not an escape code point */ unicode::code_point{},
	/* 0x6B is not an escape code point */ unicode::code_point{},
	/* 0x6C is not an escape code point */ unicode::code_point{},
	/* 0x6D is not an escape code point */ unicode::code_point{},
	/* 0x6E is \n                       */ unicode::code_point{ 0x000Au }, // Line feed (new line) character.
	/* 0x6F is not an escape code point */ unicode::code_point{},
	/* 0x70 is not an escape code point */ unicode::code_point{},
	/* 0x71 is not an escape code point */ unicode::code_point{},
	/* 0x72 is \r                       */ unicode::code_point{ 0x000Du }, // ANSI escape character.
	/* 0x73 is not an escape code point */ unicode::code_point{},
	/* 0x74 is \t                       */ unicode::code_point{ 0x0009u }, // Horizontal tab character.
	/* 0x75 is not an escape code point */ unicode::code_point{},
	/* 0x76 is \v                       */ unicode::code_point{ 0x000Bu }, // Vertical tab character.
	/* 0x77 is not an escape code point */ unicode::code_point{},
	/* 0x78 is not an escape code point */ unicode::code_point{},
	/* 0x79 is not an escape code point */ unicode::code_point{},
	/* 0x7A is not an escape code point */ unicode::code_point{},
	/* 0x7B is not an escape code point */ unicode::code_point{},
	/* 0x7C is not an escape code point */ unicode::code_point{},
	/* 0x7D is not an escape code point */ unicode::code_point{},
	/* 0x7E is not an escape code point */ unicode::code_point{},
	/* 0x7F is not an escape code point */ unicode::code_point{}
};
static_assert(
	array_size(ascii_input_escape_table) == (detail_text_archives::last_ascii_code_point.get_value() + 1),
	"ascii_input_escape_table must contain one entry per ASCII character.");

}

text_input_archive::text_input_archive(text_archive_encoding t_encoding, stream& t_input_stream) :
	text_input_archive{ t_encoding }
{
	if (!t_input_stream.is_input())
	{
		throw logic_error{ *this, "km::serialization::text_input_archive requires an input stream." };
	}

	// Validity of t_encoding is guaranteed by the delegating constructor.
	detail_text_input_archive::functions_by_encoding[static_cast<int>(t_encoding)].fill_decoding_buffer(m_own_decoding_buffer, t_input_stream, *this);
	m_decoding_buffer_begin = m_own_decoding_buffer.data();
	m_decoding_buffer_end = m_decoding_buffer_begin + m_own_decoding_buffer.size();
	m_decoding_buffer_current = m_decoding_buffer_begin;
}

text_input_archive::text_input_archive(text_archive_encoding t_encoding, span<std::byte const> t_input_buffer) :
	text_input_archive{ t_encoding }
{
	// Validity of t_encoding is guaranteed by the delegating constructor.
	std::size_t const decoding_buffer_end = detail_text_input_archive::functions_by_encoding[static_cast<int>(t_encoding)].find_end_of_decoding_buffer(t_input_buffer, *this);
	m_decoding_buffer_begin = t_input_buffer.get_data();
	m_decoding_buffer_end = m_decoding_buffer_begin + decoding_buffer_end;
	m_decoding_buffer_current = m_decoding_buffer_begin;
}

text_input_archive::text_input_archive(text_archive_encoding t_encoding) :
	archive{ archive_capability::input | archive_capability::stream | archive_capability::flat },
	m_decoding_buffer_current{},
	m_decoding_buffer_begin{},
	m_decoding_buffer_end{},
	m_encoding_read{},
	m_own_decoding_buffer{},
	m_inside_container{}
{
	switch (t_encoding)
	{
	case text_archive_encoding::utf8:
		m_encoding_read = &unicode::read_code_point<unicode::encoding::utf8>;
		break;

	case text_archive_encoding::utf16le:
		m_encoding_read = &unicode::read_code_point<unicode::encoding::utf16le>;
		break;

	case text_archive_encoding::utf16be:
		m_encoding_read = &unicode::read_code_point<unicode::encoding::utf16be>;
		break;

	case text_archive_encoding::utf32le:
		m_encoding_read = &unicode::read_code_point<unicode::encoding::utf32le>;
		break;

	case text_archive_encoding::utf32be:
		m_encoding_read = &unicode::read_code_point<unicode::encoding::utf32be>;
		break;

	default:
		throw logic_error{ *this, "km::serialization::text_input_archive was supplied with invalid encoding value %d.", static_cast<int>(t_encoding) };
	}
}

text_input_archive::~text_input_archive()
{
}

bool text_input_archive::process(void* t_object, type_id t_type_id)
{
	if (t_type_id == type_id::of<signed int>())
	{
		return read_number(*static_cast<signed int*>(t_object));
	}
	else if (t_type_id == type_id::of<signed char>())
	{
		return read_number(*static_cast<signed char*>(t_object));
	}
	else if (t_type_id == type_id::of<signed short int>())
	{
		return read_number(*static_cast<signed short int*>(t_object));
	}
	else if (t_type_id == type_id::of<signed long int>())
	{
		return read_number(*static_cast<signed long int*>(t_object));
	}
	else if (t_type_id == type_id::of<signed long long int>())
	{
		return read_number(*static_cast<signed long long int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned int>())
	{
		return read_number(*static_cast<unsigned int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned char>())
	{
		return read_number(*static_cast<unsigned char*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned short int>())
	{
		return read_number(*static_cast<unsigned short int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned long int>())
	{
		return read_number(*static_cast<unsigned long int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned long long int>())
	{
		return read_number(*static_cast<unsigned long long int*>(t_object));
	}
	else if (t_type_id == type_id::of<float>())
	{
		return read_number(*static_cast<float*>(t_object));
	}
	else if (t_type_id == type_id::of<double>())
	{
		return read_number(*static_cast<double*>(t_object));
	}
	else if (t_type_id == type_id::of<long double>())
	{
		return read_number(*static_cast<long double*>(t_object));
	}
	else if (t_type_id == type_id::of<bool>())
	{
		read_bool(*static_cast<bool*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<char>())
	{
		return read_as_number(*static_cast<char*>(t_object));
	}
	else if (t_type_id == type_id::of<wchar_t>())
	{
		return read_as_number(*static_cast<wchar_t*>(t_object));
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<char8_t>())
	{
		return read_as_number(*static_cast<char8_t*>(t_object));
	}
#endif
	else if (t_type_id == type_id::of<char16_t>())
	{
		return read_as_number(*static_cast<char16_t*>(t_object));
	}
	else if (t_type_id == type_id::of<char32_t>())
	{
		return read_as_number(*static_cast<char32_t*>(t_object));
	}
	else if (t_type_id == type_id::of<std::byte>())
	{
		return read_as_number(*static_cast<std::byte*>(t_object));
	}
	else if (t_type_id == type_id::of<container>())
	{
		read_container(*static_cast<container*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<string>())
	{
		read_string(*static_cast<string*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<wstring>())
	{
		read_string(*static_cast<wstring*>(t_object));
		return true;
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<u8string>())
	{
		read_string(*static_cast<u8string*>(t_object));
		return true;
	}
#endif
	else if (t_type_id == type_id::of<u16string>())
	{
		read_string(*static_cast<u16string*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<u32string>())
	{
		read_string(*static_cast<u32string*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<blob>())
	{
		read_blob(*static_cast<blob*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<bit_set>())
	{
		read_bit_set(*static_cast<bit_set*>(t_object));
		return true;
	}
	else
	{
		// Value not handled.
		return false;
	}
}

unicode::code_point text_input_archive::read_char()
{
	std::byte const* const previous_position = m_decoding_buffer_current;
	unicode::code_point code_point_read;
	m_decoding_buffer_current = m_encoding_read(m_decoding_buffer_current, m_decoding_buffer_end, code_point_read);
	switch (code_point_read.get_value())
	{
	case detail_text_archives::escape_code_point.get_value():
	{
		// Beginning of an escape sequence.
		std::byte const* const previous_position_before_escape = m_decoding_buffer_current;
		unicode::code_point escape_code_point;
		m_decoding_buffer_current = m_encoding_read(m_decoding_buffer_current, m_decoding_buffer_end, escape_code_point);
		// Map escape sequence to the corresponding code point.
		if (escape_code_point <= detail_text_archives::last_ascii_code_point)
		{
			code_point_read = detail_text_input_archive::ascii_input_escape_table[escape_code_point.get_value()];
			if (code_point_read.is_valid())
			{
				return code_point_read;
			}
		}

		// Invalid escape sequence. Determine the reason.
		auto const offset = static_cast<std::size_t>(previous_position - m_decoding_buffer_begin);

		if (escape_code_point.is_valid())
		{
			// Invalid escape sequence.
			throw runtime_error{
				*this,
				"km::serialization::text_input_archive failed to read a character at offset %zu of the %s input text; the escape sequence with " KM_FMT_CODE_POINT " is invalid.",
				offset,
				get_encoding_name_by_read_function(m_encoding_read),
				KM_FMTARG_CODE_POINT(escape_code_point)
			};
		}

		if (previous_position_before_escape == m_decoding_buffer_current)
		{
			// Incomplete escape sequence.
			throw runtime_error{
				*this,
				"km::serialization::text_input_archive failed to read a character at offset %zu of the %s input text; the escape sequence is incomplete.",
				offset,
				get_encoding_name_by_read_function(m_encoding_read),
			};
		}

		// Invalid character after escape.
		throw runtime_error{
			*this,
			"km::serialization::text_input_archive failed to read a character at offset %zu of the %s input text; found an invalid code point after the escape character.",
			offset,
			get_encoding_name_by_read_function(m_encoding_read),
		};
	}

	case detail_text_archives::separator_code_point.get_value():
		// Separator character is end-of-field; it's not consumed.
		m_decoding_buffer_current = previous_position;
		return unicode::invalid_code_point;

	case detail_text_archives::container_close_code_point.get_value():
	{
		// Container close character is end-of-field and not consumed, but only if we are inside a container.
		if (m_inside_container)
		{
			m_decoding_buffer_current = previous_position;
			return unicode::invalid_code_point;
		}

		auto const offset = static_cast<std::size_t>(previous_position - m_decoding_buffer_begin);
		throw runtime_error{
			*this,
			"km::serialization::text_input_archive failed to read a character at offset %zu of the %s input text; found the container close character, which is unexpected.",
			offset,
			get_encoding_name_by_read_function(m_encoding_read),
		};
	}

	case detail_text_archives::container_open_code_point.get_value():
	{
		// Container open character is unexpected.
		auto const offset = static_cast<std::size_t>(previous_position - m_decoding_buffer_begin);
		throw runtime_error{
			*this,
			"km::serialization::text_input_archive failed to read a character at offset %zu of the %s input text; found the container open character, which is unexpected.",
			offset,
			get_encoding_name_by_read_function(m_encoding_read),
		};
	}

	case detail_text_archives::empty_string_code_point.get_value():
	{
		// Empty string character is unexpected.
		auto const offset = static_cast<std::size_t>(previous_position - m_decoding_buffer_begin);
		throw runtime_error{
			*this,
			"km::serialization::text_input_archive failed to read a character at offset %zu of the %s input text; found the empty string character, which is unexpected.",
			offset,
			get_encoding_name_by_read_function(m_encoding_read),
		};
	}

	case unicode::invalid_code_point.get_value():
	{
		// Read error.
		if (previous_position == m_decoding_buffer_current)
		{
			// End-of-buffer is end-of-field, but only if we are outside a container.
			if (!m_inside_container)
			{
				return unicode::invalid_code_point;
			}

			auto const offset = static_cast<std::size_t>(previous_position - m_decoding_buffer_begin);
			throw runtime_error{
				*this,
				"km::serialization::text_input_archive failed to read a character at offset %zu of the %s input text; reached the end of the input text, which is unexpected.",
				offset,
				get_encoding_name_by_read_function(m_encoding_read),
			};
		}

		// Invalid code point.
		auto const offset = static_cast<std::size_t>(previous_position - m_decoding_buffer_begin);
		throw runtime_error{
			*this,
			"km::serialization::text_input_archive failed to read a character at offset %zu of the %s input text; found an invalid code point.",
			offset,
			get_encoding_name_by_read_function(m_encoding_read),
		};
	}

	default:
		// Non-special code point.
		return code_point_read;
	}
}

unicode::code_point text_input_archive::read_raw_char()
{
	unicode::code_point code_point_read;
	m_decoding_buffer_current = m_encoding_read(m_decoding_buffer_current, m_decoding_buffer_end, code_point_read);
	return code_point_read;
}

void text_input_archive::read_separator()
{
	std::byte const* const previous_position = m_decoding_buffer_current;
	unicode::code_point const code_point_read = read_raw_char();
	if (code_point_read != detail_text_archives::separator_code_point)
	{
		// Didn't find the expected code point.
		if (m_inside_container && code_point_read == detail_text_archives::container_close_code_point)
		{
			// Container close character is a separator, but only if we're inside a container.
			// The code point is not consumed.
			m_decoding_buffer_current = previous_position;
		}
		else if (code_point_read.is_valid())
		{
			// Found an unexpected code point.
			auto const offset = static_cast<std::size_t>(previous_position - m_decoding_buffer_begin);
			throw runtime_error{
				*this,
				"km::serialization::text_input_archive failed to read the separator character at offset %zu of the %s input text; found a different character (" KM_FMT_CODE_POINT ").",
				offset,
				get_encoding_name_by_read_function(m_encoding_read),
				KM_FMTARG_CODE_POINT(code_point_read)
			};
		}
		else if (previous_position != m_decoding_buffer_current)
		{
			// Invalid code point.
			auto const offset = static_cast<std::size_t>(previous_position - m_decoding_buffer_begin);
			throw runtime_error{
				*this,
				"km::serialization::text_input_archive failed to read the separator character at offset %zu of the %s input text; found an invalid code point.",
				offset,
				get_encoding_name_by_read_function(m_encoding_read)
			};
		}

		// End-of-buffer is an implicit separator.
	}
}

void text_input_archive::read_special_char(unicode::code_point t_code_point)
{
	std::byte const* const previous_position = m_decoding_buffer_current;
	unicode::code_point const code_point_read = read_raw_char();
	if (code_point_read != t_code_point)
	{
		// Mismatching character. Prepare an informative error message.
		auto const offset = static_cast<std::size_t>(previous_position - m_decoding_buffer_begin);
		char const* code_point_name;
		switch (t_code_point.get_value())
		{
		case detail_text_archives::container_open_code_point.get_value():
			code_point_name = "container open";
			break;

		case detail_text_archives::container_close_code_point.get_value():
			code_point_name = "container close";
			break;

		case detail_text_archives::empty_string_code_point.get_value():
			code_point_name = "empty string";
			break;

		default:
			code_point_name = "<?>";
			break;
		}

		if (code_point_read.is_valid())
		{
			// Unexpected code point.
			throw runtime_error{
				*this,
				"km::serialization::text_input_archive failed to read the field at offset %zu of the %s input text; the %s character was expected, but a different character was found (" KM_FMT_CODE_POINT ").",
				offset,
				get_encoding_name_by_read_function(m_encoding_read),
				code_point_name,
				KM_FMTARG_CODE_POINT(code_point_read)
			};
		}
		else if (previous_position == m_decoding_buffer_current)
		{
			// End-of-buffer.
			throw runtime_error{
				*this,
				"km::serialization::text_input_archive failed to read the field at offset %zu of the %s input text; the %s character was expected, but the end of the input string was reached.",
				offset,
				get_encoding_name_by_read_function(m_encoding_read),
				code_point_name
			};
		}
		else
		{
			// Invalid code point.
			throw runtime_error{
				*this,
				"km::serialization::text_input_archive failed to read the field at offset %zu of the %s input text; the %s character was expected, but an invalid code point was found.",
				offset,
				get_encoding_name_by_read_function(m_encoding_read),
				code_point_name
			};
		}
	}
}

template<unicode::encoding Encoding>
std::size_t text_input_archive::read_field(span<std::byte> t_field_content)
{
	return _read_field(t_field_content, &unicode::write_code_point<Encoding>);
}

std::size_t text_input_archive::_read_field(span<std::byte> t_field_content, encoding_write_function t_encoding_write)
{
	std::byte const* const field_begin = m_decoding_buffer_current;
	std::byte* output_current = t_field_content.get_data();
	std::byte* const output_end = output_current + t_field_content.get_size();
	bool keep_going = true;
	bool error = false;
	while (keep_going)
	{
		std::byte const* const input_current = m_decoding_buffer_current;
		unicode::code_point const code_point_read = read_char();
		if (code_point_read.is_valid())
		{
			// Write the code point into the output buffer.
			std::byte* const previous_output = output_current;
			output_current = t_encoding_write(output_current, output_end, code_point_read, error);
			if (error)
			{
				auto const field_offset = static_cast<std::size_t>(field_begin - m_decoding_buffer_begin);
				auto const offset = static_cast<std::size_t>(input_current - m_decoding_buffer_begin);
				if (previous_output == output_current)
				{
					// The field is too long.
					throw runtime_error{
						*this,
						"km::serialization::text_input_archive failed to read the field at offset %zu of the %s input text; the field is too long.",
						field_offset,
						get_encoding_name_by_read_function(m_encoding_read)
					};
				}
				else
				{
					// Failed to encode the code point.
					throw runtime_error{
						*this,
						"km::serialization::text_input_archive failed to read the field at offset %zu of the %s input text; the code point " KM_FMT_CODE_POINT " at offset %zu cannot be encoded in %s.",
						field_offset,
						get_encoding_name_by_read_function(m_encoding_read),
						KM_FMTARG_CODE_POINT(code_point_read),
						offset,
						get_encoding_name_by_write_function(t_encoding_write)
					};
				}
			}
		}
		else
		{
			// End-of-field.
			keep_going = false;
		}
	}

	read_separator();
	return static_cast<std::size_t>(output_current - t_field_content.get_data());
}

template<unicode::encoding Encoding>
std::size_t text_input_archive::compute_field_length()
{
	return _compute_field_length(&detail_text_archives::count_bytes<Encoding>);
}

std::size_t text_input_archive::_compute_field_length(encoding_size_function t_encoding_size)
{
	std::size_t count = 0;
	std::byte const* const field_begin = m_decoding_buffer_current;
	bool keep_going = true;
	while (keep_going)
	{
		unicode::code_point const code_point_read = read_char();
		if (code_point_read.is_valid())
		{
			count += t_encoding_size(code_point_read);
		}
		else
		{
			// End-of-field.
			keep_going = false;
		}
	}

	m_decoding_buffer_current = field_begin;
	return count;
}

template<typename T>
bool text_input_archive::read_number(T& t_number)
{
	if constexpr (traits::is_number_type_convertible_to_string_v<T>)
	{
		std::byte const* const field_begin = m_decoding_buffer_current;
		char number_buffer[100]; // @todo Better estimate.
		char const* const number_buffer_end = number_buffer + read_field<unicode::encoding::ascii>({ reinterpret_cast<std::byte*>(number_buffer), sizeof(number_buffer) });
		char const* const end = string_to_number(t_number, number_buffer, number_buffer_end);
		if (end != number_buffer_end)
		{
			// Conversion failed.
			auto const field_offset = static_cast<std::size_t>(field_begin - m_decoding_buffer_begin);
			const_string_view const type_name = type_id::of<T>().to_string();
			throw runtime_error{
				*this,
				"km::serialization::text_input_archive failed to read the field at offset %zu of the %s input text; invalid number of type '" KM_FMT_STRING_VIEW "'.",
				field_offset,
				get_encoding_name_by_read_function(m_encoding_read),
				KM_FMTARG_STRING_VIEW(type_name)
			};
		}

		return true;
	}
	else
	{
		// Numeric type not supported.
		return false;
	}
}

template<typename T>
bool text_input_archive::read_as_number(T& t_object)
{
	using number_type = detail_text_archives::traits::parse_as_number_type_t<T>;
	if constexpr (traits::is_number_type_convertible_to_string_v<number_type>)
	{
		number_type value;
		read_number(value);
		t_object = static_cast<T>(value);
		return true;
	}
	else
	{
		// Numeric type not supported.
		return false;
	}
}

void text_input_archive::read_bool(bool& t_object)
{
	constexpr std::size_t bool_string_max_length = std::max(detail_text_archives::string_true_ascii.get_length(), detail_text_archives::string_false_ascii.get_length());
	char bool_string[bool_string_max_length];

	std::byte const* const previous_position = m_decoding_buffer_current;
	std::size_t const bool_string_length = read_field<unicode::encoding::ascii>({ reinterpret_cast<std::byte*>(bool_string), array_size(bool_string) });
	const_string_view const bool_string_view{ bool_string, bool_string_length };

	if (detail_text_archives::string_true_ascii == bool_string_view)
	{
		t_object = true;
	}
	else if (detail_text_archives::string_false_ascii == bool_string_view)
	{
		t_object = false;
	}
	else
	{
		// Invalid boolean.
		auto const offset = static_cast<std::size_t>(previous_position - m_decoding_buffer_begin);
		throw runtime_error{
			*this,
			"km::serialization::text_output_archive failed to read the field at offset %zu of the %s input text; invalid boolean value.",
			offset,
			get_encoding_name_by_read_function(m_encoding_read)
		};
	}
}

void text_input_archive::read_container(container& t_object)
{
	std::byte const* const field_begin = m_decoding_buffer_current;

	read_special_char(detail_text_archives::container_open_code_point);
	bool const was_inside_container = exchange(m_inside_container, true);

	// Determine the container's size.
	std::size_t size = t_object.get_size();
	if (t_object.include_size())
	{
		std::byte const* const container_content_begin = m_decoding_buffer_current;
		std::size_t const old_size = size;

		// Detect if it's an empty container or not.
		unicode::code_point code_point_read = read_raw_char();
		if (code_point_read != detail_text_archives::container_close_code_point)
		{
			// Non-empty container.
			std::size_t nesting_level = 1;
			size = 1;
			m_decoding_buffer_current = container_content_begin;
			while (nesting_level > 0)
			{
				std::byte const* const previous_begin = m_decoding_buffer_current;
				code_point_read = read_raw_char();
				switch (code_point_read.get_value())
				{
				case detail_text_archives::escape_code_point.get_value():
					// Escape sequence. Skip the next character, whatever it is (even invalid).
					(void)read_raw_char();
					break;

				case detail_text_archives::container_open_code_point.get_value():
					// Begin of a nested container.
					++nesting_level;
					break;

				case detail_text_archives::container_close_code_point.get_value():
					// End of a (potentially nested) container.
					--nesting_level;
					break;

				case detail_text_archives::separator_code_point.get_value():
					// Field separator; increase the size, but only if it doesn't belong to a nested container.
					size += static_cast<std::size_t>(nesting_level == 1);
					break;

				case unicode::invalid_code_point.get_value():
				{
					// Invalid code point.
					auto const field_offset = static_cast<std::size_t>(field_begin - m_decoding_buffer_begin);
					auto const offset = static_cast<std::size_t>(previous_begin - m_decoding_buffer_begin);
					throw runtime_error{
						*this,
						"km::serialization::text_input_archive failed to determine the size of the container field at offset %zu of the %s input text; found an invalid code point at offset %zu.",
						field_offset,
						get_encoding_name_by_read_function(m_encoding_read),
						offset
					};
				}

				default:
					// We don't care about this character.
					break;
				}
			}
		}
		else
		{
			// Empty container.
			size = 0;
		}

		m_decoding_buffer_current = container_content_begin;

		if (old_size != size)
		{
			t_object.resize(size);
		}
	}

	detail_text_archives::container_element_frame current_frame{ *this };
	for (std::size_t i = 0; i < size; ++i)
	{
		current_frame.set_index(i);
		t_object.serialize_next_element(*this);
	}

	read_special_char(detail_text_archives::container_close_code_point);
	std::exchange(m_inside_container, was_inside_container);
	read_separator();
}

template<typename T, typename Traits>
void text_input_archive::read_string(basic_string<T, Traits>& t_object)
{
	constexpr unicode::encoding encoding = detail_text_archives::traits::char_encoding_v<T>;
	std::byte const* const field_begin = m_decoding_buffer_current;

	// Determine the string's size.
	// @todo Make it its own function. We need it for blob and bitset.
	std::size_t size = t_object.get_size();
	if (t_object.include_size())
	{
		std::size_t const old_size = size;
		// Peek the first character.
		unicode::code_point const first_char = read_raw_char();
		m_decoding_buffer_current = field_begin;
		if (first_char != detail_text_archives::empty_string_code_point)
		{
			// Non-empty string.
			// Determine the length in bytes.
			size = compute_field_length<encoding>();
			if (size == 0)
			{
				// The empty string was encoded incorrectly.
				auto const field_offset = static_cast<std::size_t>(field_begin - m_decoding_buffer_begin);
				throw runtime_error{
					*this,
					"km::serialization::text_output_archive failed to read the field at offset %zu of the %s input text; invalid string.",
					field_offset,
					get_encoding_name_by_read_function(m_encoding_read)
				};
			}
		}

		if (old_size != size)
		{
			t_object.resize(size);
		}
	}

	// Read the string's content.
	if (size > 0)
	{
		// Non-empty string.
		std::size_t const real_size = read_field<encoding>({ reinterpret_cast<std::byte*>(t_object.get_data()), t_object.get_length() * sizeof(T) });
		if (real_size != size)
		{
			// We did something wrong.
			auto const field_offset = static_cast<std::size_t>(field_begin - m_decoding_buffer_begin);
			throw logic_error{
				*this,
				"km::serialization::text_output_archive failed to read the field at offset %zu of the %s input text; the archive computed the size of the string's receiving buffer incorrectly.",
				field_offset,
				get_encoding_name_by_read_function(m_encoding_read)
			};
		}
	}
	else
	{
		// Empty string.
		read_special_char(detail_text_archives::empty_string_code_point);
		read_separator();
	}
}

void text_input_archive::read_blob(blob& t_object)
{
	// Get the data as base64-encoded string.
	std::size_t const base64_data_length = compute_field_length<unicode::encoding::ascii>();
	if (base64_data_length == 0)
	{
		// Invalid base64 data.
		throw runtime_error{ *this, "" };
	}

	auto const base64_data = std::make_unique<char[]>(base64_data_length);
	std::size_t const effective_base64_data_length = read_field<unicode::encoding::ascii>({ reinterpret_cast<std::byte*>(base64_data.get()), base64_data_length });
	if (effective_base64_data_length != base64_data_length)
	{
		// Something went wrong.
		throw logic_error{ *this, "" };
	}

	const_string_view base64_data_view{ base64_data.get(), base64_data_length };
	if (!base64_data_view.starts_with(detail_text_archives::base64_prefix_ascii))
	{
		throw runtime_error{ *this, "km::serialization::text_input_archive failed to decode blob data; unknown format." };
	}
	base64_data_view = base64_data_view.substring(detail_text_archives::base64_prefix_ascii.get_length());

	// Handle the size.
	std::size_t const decoded_length = base64_decoded_length(base64_data_view);
	if (decoded_length == std::numeric_limits<std::size_t>::max())
	{
		throw runtime_error{ *this, "km::serialization::text_input_archive failed to decode blob data; cannot compute the length of the base64 data." };
	}
	if (t_object.get_size() != decoded_length)
	{
		t_object.resize(decoded_length);
	}

	// Decode the data.
	if (!from_base64(base64_data_view, { t_object.get_data(), t_object.get_size() }))
	{
		throw runtime_error{ *this, "km::serialization::text_input_archive failed to decode blob data; invalid base64 data." };
	}
}

void text_input_archive::read_bit_set(bit_set& t_object)
{
	std::size_t const bit_string_data_length = compute_field_length<unicode::encoding::ascii>();
	if (bit_string_data_length == 0)
	{
		// Invalid bitstring data.
		throw runtime_error{ *this, "" };
	}

	auto const bit_string_data = std::make_unique<char[]>(bit_string_data_length);
	std::size_t const effective_bit_string_data_length = read_field<unicode::encoding::ascii>({ reinterpret_cast<std::byte*>(bit_string_data.get()), bit_string_data_length });
	if (effective_bit_string_data_length != bit_string_data_length)
	{
		// Something went wrong.
		throw logic_error{ *this, "" };
	}

	const_string_view bit_string_data_view{ bit_string_data.get(), bit_string_data_length };
	if (!bit_string_data_view.starts_with(detail_text_archives::bit_string_prefix_ascii))
	{
		throw runtime_error{ *this, "km::serialization::text_input_archive failed to parse bit set data; unknown format." };
	}
	bit_string_data_view = bit_string_data_view.substring(detail_text_archives::bit_string_prefix_ascii.get_length());

	// Handle the size.
	std::size_t const bit_string_length = bit_string_data_view.get_length();
	if (t_object.get_size() != bit_string_length)
	{
		t_object.resize(bit_string_length);
	}

	// Parse the data.
	for (std::size_t i = 0; i < bit_string_length; ++i)
	{
		char8 const bit = static_cast<char8>(bit_string_data_view[i]);
		switch (bit)
		{
		case u8'0':
			t_object.set_next_bit(false);
			break;

		case u8'1':
			t_object.set_next_bit(true);
			break;

		default:
			throw runtime_error{
				*this,
				"km::serialization::text_input_archive failed to parse bit set data; found invalid character " KM_FMT_CODE_POINT " in bit string.",
				KM_FMTARG_CODE_POINT(unicode::code_point{ static_cast<unicode::code_point::value_type>(bit) })
			};
		}
	}
}

char const* text_input_archive::get_encoding_name_by_read_function(encoding_read_function t_encoding_read) noexcept
{
	// One entry per input encoding (text_archive_encoding).
	if (t_encoding_read == &unicode::read_code_point<unicode::encoding::utf8>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::utf8>;
	}
	else if (t_encoding_read == &unicode::read_code_point<unicode::encoding::utf16le>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::utf16le>;
	}
	else if (t_encoding_read == &unicode::read_code_point<unicode::encoding::utf16be>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::utf16be>;
	}
	else if (t_encoding_read == &unicode::read_code_point<unicode::encoding::utf32le>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::utf32le>;
	}
	else if (t_encoding_read == &unicode::read_code_point<unicode::encoding::utf32be>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::utf32be>;
	}
	else
	{
		return detail_text_archives::traits::unknown_encoding_name;
	}
}

char const* text_input_archive::get_encoding_name_by_write_function(encoding_write_function t_encoding_write) noexcept
{
	// One entry per supported encoding in native byte order.
	if (t_encoding_write == &unicode::write_code_point<unicode::encoding::ascii>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::ascii>;
	}
	else if (t_encoding_write == &unicode::write_code_point<unicode::encoding::utf8>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::utf8>;
	}
	else if (t_encoding_write == &unicode::write_code_point<unicode::encoding::utf16>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::utf16>;
	}
	else if (t_encoding_write == &unicode::write_code_point<unicode::encoding::utf32>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::utf32>;
	}
	else if (t_encoding_write == &unicode::write_code_point<unicode::encoding::ucs2>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::ucs2>;
	}
	else
	{
		return detail_text_archives::traits::unknown_encoding_name;
	}
}

}
