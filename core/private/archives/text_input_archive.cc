//!
//! \file   km/serialization/archives/text_input_archive.h
//! \author KanjiMachine
//! \brief  Output serialization archive that deserializes data from a flat one-line textual format.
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
#include "utils/container_element_frame.h"

namespace km::serialization
{

namespace detail_text_input_archive
{

//! \brief Check if the the buffer contains a NIL code unit (all zeros).
//! \param t_code_unit_buffer The buffer to check; it must be big enough.
//! \return true if it contains a NIL code unit; false otherwise.
template<std::size_t ...Indices>
constexpr bool _is_nil_code_unit(std::byte const* t_code_unit_buffer, std::index_sequence<Indices...>) noexcept
{
	return (t_code_unit_buffer[Indices] | ...) == std::byte{};
}

//! \brief Check if the the buffer contains a NIL code unit (all zeros).
//! \param t_code_unit_buffer The buffer to check; it must be big enough.
//! \return true if it contains a NIL code unit; false otherwise.
template<unicode::encoding Encoding>
constexpr bool is_nil_code_unit(std::byte const* t_code_unit_buffer) noexcept
{
	std::size_t constexpr code_unit_size = unicode::code_unit_size<Encoding>();
	return _is_nil_code_unit(t_code_unit_buffer, std::make_index_sequence<code_unit_size>{});
}

//! \brief ASCII escape table used for input.
//! \details This table maps ASCII code points (used as index) to the character it represents when it's part of an escape sequence (the escape character followed by the escape code point).
//! If the mapped value is an invalid code point, then the escape sequence is considered invalid.
//! \note This table must be the reverse of 'detail_text_output_archive::ascii_output_escape_table'.
static constexpr unicode::code_point ascii_input_escape_table[] = {
	/* 0x00 is not an escape code point */ {},
	/* 0x01 is not an escape code point */ {},
	/* 0x02 is not an escape code point */ {},
	/* 0x03 is not an escape code point */ {},
	/* 0x04 is not an escape code point */ {},
	/* 0x05 is not an escape code point */ {},
	/* 0x06 is not an escape code point */ {},
	/* 0x07 is not an escape code point */ {},
	/* 0x08 is not an escape code point */ {},
	/* 0x09 is not an escape code point */ {},
	/* 0x0A is not an escape code point */ {},
	/* 0x0B is not an escape code point */ {},
	/* 0x0C is not an escape code point */ {},
	/* 0x0D is not an escape code point */ {},
	/* 0x0E is not an escape code point */ {},
	/* 0x0F is not an escape code point */ {},
	/* 0x10 is not an escape code point */ {},
	/* 0x11 is not an escape code point */ {},
	/* 0x12 is not an escape code point */ {},
	/* 0x13 is not an escape code point */ {},
	/* 0x14 is not an escape code point */ {},
	/* 0x15 is not an escape code point */ {},
	/* 0x16 is not an escape code point */ {},
	/* 0x17 is not an escape code point */ {},
	/* 0x18 is not an escape code point */ {},
	/* 0x19 is not an escape code point */ {},
	/* 0x1A is not an escape code point */ {},
	/* 0x1B is not an escape code point */ {},
	/* 0x1C is not an escape code point */ {},
	/* 0x1D is not an escape code point */ {},
	/* 0x1E is not an escape code point */ {},
	/* 0x1F is not an escape code point */ {},
	/* 0x20 is not an escape code point */ {},
	/* 0x21 is not an escape code point */ {},
	/* 0x22 is not an escape code point */ {},
	/* 0x23 is not an escape code point */ {},
	/* 0x24 is not an escape code point */ {},
	/* 0x25 is not an escape code point */ {},
	/* 0x26 is not an escape code point */ {},
	/* 0x27 is not an escape code point */ {},
	/* 0x28 is not an escape code point */ {},
	/* 0x29 is not an escape code point */ {},
	/* 0x2A is \*                       */ 0x002A_uc, // Empty string character.
	/* 0x2B is not an escape code point */ {},
	/* 0x2C is not an escape code point */ {},
	/* 0x2D is not an escape code point */ {},
	/* 0x2E is not an escape code point */ {},
	/* 0x2F is not an escape code point */ {},
	/* 0x30 is \0                       */ 0x0000_uc, // Null character.
	/* 0x31 is not an escape code point */ {},
	/* 0x32 is not an escape code point */ {},
	/* 0x33 is not an escape code point */ {},
	/* 0x34 is not an escape code point */ {},
	/* 0x35 is not an escape code point */ {},
	/* 0x36 is not an escape code point */ {},
	/* 0x37 is not an escape code point */ {},
	/* 0x38 is not an escape code point */ {},
	/* 0x39 is not an escape code point */ {},
	/* 0x3A is not an escape code point */ {},
	/* 0x3B is \;                       */ 0x003B_uc, // Field separator character.
	/* 0x3C is not an escape code point */ {},
	/* 0x3D is not an escape code point */ {},
	/* 0x3E is not an escape code point */ {},
	/* 0x3F is not an escape code point */ {},
	/* 0x40 is not an escape code point */ {},
	/* 0x41 is not an escape code point */ {},
	/* 0x42 is not an escape code point */ {},
	/* 0x43 is not an escape code point */ {},
	/* 0x44 is not an escape code point */ {},
	/* 0x45 is not an escape code point */ {},
	/* 0x46 is not an escape code point */ {},
	/* 0x47 is not an escape code point */ {},
	/* 0x48 is not an escape code point */ {},
	/* 0x49 is not an escape code point */ {},
	/* 0x4A is not an escape code point */ {},
	/* 0x4B is not an escape code point */ {},
	/* 0x4C is not an escape code point */ {},
	/* 0x4D is not an escape code point */ {},
	/* 0x4E is not an escape code point */ {},
	/* 0x4F is not an escape code point */ {},
	/* 0x50 is not an escape code point */ {},
	/* 0x51 is not an escape code point */ {},
	/* 0x52 is not an escape code point */ {},
	/* 0x53 is not an escape code point */ {},
	/* 0x54 is not an escape code point */ {},
	/* 0x55 is not an escape code point */ {},
	/* 0x56 is not an escape code point */ {},
	/* 0x57 is not an escape code point */ {},
	/* 0x58 is not an escape code point */ {},
	/* 0x59 is not an escape code point */ {},
	/* 0x5A is not an escape code point */ {},
	/* 0x5B is \[                       */ 0x005B_uc, // Container open character.
	/* 0x5C is \\                       */ 0x005C_uc, // Escape character.
	/* 0x5D is \]                       */ 0x005D_uc, // Container close character.
	/* 0x5E is not an escape code point */ {},
	/* 0x5F is not an escape code point */ {},
	/* 0x60 is not an escape code point */ {},
	/* 0x61 is \a                       */ 0x0007_uc, // Bell alert character.
	/* 0x62 is \b                       */ 0x0008_uc, // Backspace character.
	/* 0x63 is not an escape code point */ {},
	/* 0x64 is not an escape code point */ {},
	/* 0x65 is not an escape code point */ {},
	/* 0x66 is \f                       */ 0x000C_uc, // Form feed character.
	/* 0x67 is not an escape code point */ {},
	/* 0x68 is not an escape code point */ {},
	/* 0x69 is not an escape code point */ {},
	/* 0x6A is not an escape code point */ {},
	/* 0x6B is not an escape code point */ {},
	/* 0x6C is not an escape code point */ {},
	/* 0x6D is not an escape code point */ {},
	/* 0x6E is \n                       */ 0x000A_uc, // Line feed (new line) character.
	/* 0x6F is not an escape code point */ {},
	/* 0x70 is not an escape code point */ {},
	/* 0x71 is not an escape code point */ {},
	/* 0x72 is \r                       */ 0x000D_uc, // ANSI escape character.
	/* 0x73 is not an escape code point */ {},
	/* 0x74 is \t                       */ 0x0009_uc, // Horizontal tab character.
	/* 0x75 is not an escape code point */ {},
	/* 0x76 is \v                       */ 0x000B_uc, // Vertical tab character.
	/* 0x77 is not an escape code point */ {},
	/* 0x78 is not an escape code point */ {},
	/* 0x79 is not an escape code point */ {},
	/* 0x7A is not an escape code point */ {},
	/* 0x7B is not an escape code point */ {},
	/* 0x7C is \|                       */ 0x007C_uc, // Container element separator character.
	/* 0x7D is not an escape code point */ {},
	/* 0x7E is not an escape code point */ {},
	/* 0x7F is not an escape code point */ {}
};
static_assert(
	array_size(ascii_input_escape_table) == (detail_text_archives::last_ascii_code_point.get_value() + 1),
	"ascii_input_escape_table must contain one entry per ASCII character.");

}

text_input_archive::text_input_archive(text_archive_encoding t_encoding, stream& t_input_stream) :
	text_input_archive{ t_encoding }
{
	if (t_input_stream.is_input())
	{
		switch (t_encoding)
		{
		case text_archive_encoding::utf8:
			_fill_decoding_buffer<unicode::encoding::utf8>(t_input_stream);
			break;
		case text_archive_encoding::utf16le:
			_fill_decoding_buffer<unicode::encoding::utf16le>(t_input_stream);
			break;
		case text_archive_encoding::utf16be:
			_fill_decoding_buffer<unicode::encoding::utf16be>(t_input_stream);
			break;
		case text_archive_encoding::utf32le:
			_fill_decoding_buffer<unicode::encoding::utf32le>(t_input_stream);
			break;
		case text_archive_encoding::utf32be:
			_fill_decoding_buffer<unicode::encoding::utf32be>(t_input_stream);
			break;
		default:
			throw logic_error{ *this, "km::serialization::text_input_archive was supplied with invalid encoding value %d.", static_cast<int>(t_encoding) };
		}
		m_decoding_buffer_begin = m_own_decoding_buffer.data();
		m_decoding_buffer_end = m_decoding_buffer_begin + m_own_decoding_buffer.size();
		m_decoding_buffer_current = m_decoding_buffer_begin;
	}
	else
	{
		throw logic_error{ *this, "km::serialization::text_input_archive requires an input stream." };
	}
}

text_input_archive::text_input_archive(text_archive_encoding t_encoding, span<std::byte const> t_input_buffer) :
	text_input_archive{ t_encoding }
{
	m_decoding_buffer_begin = t_input_buffer.get_data();
	m_decoding_buffer_end = m_decoding_buffer_begin + t_input_buffer.get_size();
	m_decoding_buffer_current = m_decoding_buffer_begin;
	switch (t_encoding)
	{
	case text_archive_encoding::utf8:
		_resize_decoding_buffer<unicode::encoding::utf8>();
		break;
	case text_archive_encoding::utf16le:
		_resize_decoding_buffer<unicode::encoding::utf16le>();
		break;
	case text_archive_encoding::utf16be:
		_resize_decoding_buffer<unicode::encoding::utf16be>();
		break;
	case text_archive_encoding::utf32le:
		_resize_decoding_buffer<unicode::encoding::utf32le>();
		break;
	case text_archive_encoding::utf32be:
		_resize_decoding_buffer<unicode::encoding::utf32be>();
		break;
	default:
		throw logic_error{ *this, "km::serialization::text_input_archive was supplied with invalid encoding value %d.", static_cast<int>(t_encoding) };
	}
}

text_input_archive::text_input_archive(text_archive_encoding t_encoding) :
	archive{ archive_capability::input | archive_capability::stream | archive_capability::flat },
	m_decoding_buffer_current{},
	m_decoding_buffer_begin{},
	m_decoding_buffer_end{},
	m_encoding_read{},
	m_own_decoding_buffer{},
	m_parse_separator{ false }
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

//! \brief Fill the decoding buffer from the input stream.
//! \tparam InputEncoding The character encoding of the input data.
//! \param t_input_stream The input string from which data is read.
template<unicode::encoding InputEncoding>
void text_input_archive::_fill_decoding_buffer(stream& t_input_stream)
{
	std::size_t constexpr code_unit_size = unicode::code_unit_size<InputEncoding>();
	std::byte code_unit_buffer[code_unit_size];
	bool keep_going = true;
	while (keep_going)
	{
		std::size_t const bytes_read = t_input_stream.read(code_unit_buffer);
		switch (bytes_read)
		{
		case code_unit_size:
			if (!detail_text_input_archive::is_nil_code_unit<InputEncoding>(code_unit_buffer))
			{
				m_own_decoding_buffer.resize(m_own_decoding_buffer.size() + code_unit_size);
				std::memcpy(m_own_decoding_buffer.data() + m_own_decoding_buffer.size() - code_unit_size, code_unit_buffer, code_unit_size);
				break;
			}
			[[fallthrough]];
		case 0:
			keep_going = false;
			break;
		default:
			// The stream didn't contain a full code unit.
			if (t_input_stream.is_seekable())
			{
				_throw_incomplete_code_unit(bytes_read, code_unit_size, t_input_stream.tell() - bytes_read);
			}
			else
			{
				_throw_incomplete_code_unit(bytes_read, code_unit_size);
			}
		}
	}
}

//! \brief Resize the decoding buffer to its logical end.
//! \details The buffer will be truncated at the first nil code unit.
//! \tparam InputEncoding The character encoding of the input data.
template<unicode::encoding InputEncoding>
void text_input_archive::_resize_decoding_buffer()
{
	std::size_t constexpr code_unit_size = unicode::code_unit_size<InputEncoding>();
	std::byte const* const buffer_end = m_decoding_buffer_end;
	bool keep_going = true;
	while (keep_going)
	{
		std::size_t const bytes_read = std::min(static_cast<std::size_t>(buffer_end - m_decoding_buffer_end), code_unit_size);
		switch (bytes_read)
		{
		case code_unit_size:
			if (!detail_text_input_archive::is_nil_code_unit<InputEncoding>(m_decoding_buffer_end))
			{
				break;
			}
			[[fallthrough]];
		case 0:
			keep_going = false;
			break;
		default:
			_throw_incomplete_code_unit(bytes_read, code_unit_size, static_cast<std::size_t>(m_decoding_buffer_end - m_decoding_buffer_begin));
		}
		m_decoding_buffer_end += code_unit_size;
	}
}

//! \brief Get the encoding's name from its read function.
//! \param t_encoding_read The encoding read function.
//! \return The encoding's name.
char const* text_input_archive::_get_encoding_name_by_read_function(_encoding_read_function t_encoding_read) noexcept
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

//! \brief Get the encoding's name from its write function.
//! \param t_encoding_write The encoding write function.
//! \return The encoding's name.
char const* text_input_archive::_get_encoding_name_by_write_function(_encoding_write_function t_encoding_write) noexcept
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

bool text_input_archive::process(void* t_object, type_id t_type_id)
{
	if (t_type_id == type_id::of<signed int>())
	{
		return _parse_number(*static_cast<signed int*>(t_object));
	}
	else if (t_type_id == type_id::of<signed char>())
	{
		return _parse_number(*static_cast<signed char*>(t_object));
	}
	else if (t_type_id == type_id::of<signed short int>())
	{
		return _parse_number(*static_cast<signed short int*>(t_object));
	}
	else if (t_type_id == type_id::of<signed long int>())
	{
		return _parse_number(*static_cast<signed long int*>(t_object));
	}
	else if (t_type_id == type_id::of<signed long long int>())
	{
		return _parse_number(*static_cast<signed long long int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned int>())
	{
		return _parse_number(*static_cast<unsigned int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned char>())
	{
		return _parse_number(*static_cast<unsigned char*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned short int>())
	{
		return _parse_number(*static_cast<unsigned short int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned long int>())
	{
		return _parse_number(*static_cast<unsigned long int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned long long int>())
	{
		return _parse_number(*static_cast<unsigned long long int*>(t_object));
	}
	else if (t_type_id == type_id::of<float>())
	{
		return _parse_number(*static_cast<float*>(t_object));
	}
	else if (t_type_id == type_id::of<double>())
	{
		return _parse_number(*static_cast<double*>(t_object));
	}
	else if (t_type_id == type_id::of<long double>())
	{
		return _parse_number(*static_cast<long double*>(t_object));
	}
	else if (t_type_id == type_id::of<bool>())
	{
		_parse_bool(*static_cast<bool*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<char>())
	{
		return _parse_as_number(*static_cast<char*>(t_object));
	}
	else if (t_type_id == type_id::of<wchar_t>())
	{
		return _parse_as_number(*static_cast<wchar_t*>(t_object));
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<char8_t>())
	{
		return _parse_as_number(*static_cast<char8_t*>(t_object));
	}
#endif
	else if (t_type_id == type_id::of<char16_t>())
	{
		return _parse_as_number(*static_cast<char16_t*>(t_object));
	}
	else if (t_type_id == type_id::of<char32_t>())
	{
		return _parse_as_number(*static_cast<char32_t*>(t_object));
	}
	else if (t_type_id == type_id::of<std::byte>())
	{
		return _parse_as_number(*static_cast<std::byte*>(t_object));
	}
	else if (t_type_id == type_id::of<container>())
	{
		_parse_container(*static_cast<container*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<string>())
	{
		_parse_string(*static_cast<string*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<wstring>())
	{
		_parse_string(*static_cast<wstring*>(t_object));
		return true;
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<u8string>())
	{
		_parse_string(*static_cast<u8string*>(t_object));
		return true;
	}
#endif
	else if (t_type_id == type_id::of<u16string>())
	{
		_parse_string(*static_cast<u16string*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<u32string>())
	{
		_parse_string(*static_cast<u32string*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<blob>())
	{
		_parse_blob(*static_cast<blob*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<bit_set>())
	{
		_parse_bit_set(*static_cast<bit_set*>(t_object));
		return true;
	}
	else
	{
		// Value not handled.
		return false;
	}
}

//! \brief Read the next code point as-is, without any special processing.
//! \return The next code point in the decoding buffer.
unicode::code_point text_input_archive::_read_raw_code_point()
{
	unicode::code_point code_point_read;
	m_decoding_buffer_current = m_encoding_read(m_decoding_buffer_current, m_decoding_buffer_end, code_point_read);
	return code_point_read;
}

//! \brief Read the next code point.
//! \details Escape sequences are processed.
//! If a special code point that represents end-of-field is found, then an invalid code point is returned and the position in the decoding buffer is left unchanged.
//! If any other special code point is found, then serialization fails.
//! \return The next code point in the decoding buffer; an invalid code point if end-of-field was reached.
unicode::code_point text_input_archive::_read_code_point()
{
	std::byte const* const decoding_buffer_backup = m_decoding_buffer_current;
	unicode::code_point code_point_read = _read_raw_code_point();
	switch (code_point_read.get_value())
	{
	case detail_text_archives::escape_code_point.get_value():
	{
		// Escape sequence.
		code_point_read = _read_raw_code_point();
		if (code_point_read <= detail_text_archives::last_ascii_code_point)
		{
			unicode::code_point const escaped_code_point = detail_text_input_archive::ascii_input_escape_table[code_point_read.get_value()];
			if (escaped_code_point.is_valid())
			{
				code_point_read = escaped_code_point;
			}
			else
			{
				_throw_invalid_escape_sequence(decoding_buffer_backup, code_point_read);
			}
		}
		else
		{
			_throw_incomplete_escape_sequence(decoding_buffer_backup);
		}
		break;
	}
	case detail_text_archives::container_close_code_point.get_value():
	case detail_text_archives::container_element_separator_code_point.get_value():
	case detail_text_archives::separator_code_point.get_value():
		// End-of-field.
		code_point_read = unicode::invalid_code_point;
		m_decoding_buffer_current = decoding_buffer_backup;
		break;
	case unicode::invalid_code_point.get_value():
		if (decoding_buffer_backup == m_decoding_buffer_current)
		{
			// End-of-input.
			break;
		}
		[[fallthrough]];
	case detail_text_archives::container_open_code_point.get_value():
	case detail_text_archives::empty_string_code_point.get_value():
		_throw_unexpected_character(decoding_buffer_backup, code_point_read);
	default:
		// Non-special code point.
		break;
	}
	return code_point_read;
}

//! \brief Read the content of an entire field.
//! \tparam OutputEncoding The encoding to use when writing data into the output buffer.
//! \param t_output Output buffer where the field's data will be written; if it's not big enough to contain the entire field's content, then serialization fails.
//! \return How many bytes have been written in the output buffer.
template<unicode::encoding OutputEncoding>
std::size_t text_input_archive::_read_field(span<std::byte> t_output)
{
	return _read_field(t_output, &unicode::write_code_point<OutputEncoding>);
}

//! \brief Read the content of an entire field.
//! \param t_output Output buffer where the field's data will be written; if it's not big enough to contain the entire field's content, then serialization fails.
//! \param t_output_encoding_write Encoding write function to use when writing data into the output buffer.
//! \return How many bytes have been written in the output buffer.
std::size_t text_input_archive::_read_field(span<std::byte> t_output, _encoding_write_function t_output_encoding_write)
{
	std::byte* output_current = t_output.get_data();
	std::byte* const output_end = output_current + t_output.get_size();
	bool keep_going = true;
	bool error = false;
	while (keep_going)
	{
		std::byte const* const decoding_buffer_backup = m_decoding_buffer_current;
		unicode::code_point const code_point_read = _read_code_point();
		if (code_point_read.is_valid())
		{
			std::byte* const output_current_backup = output_current;
			output_current = t_output_encoding_write(output_current, output_end, code_point_read, error);
			if (error)
			{
				if (output_current_backup == output_current)
				{
					_throw_output_buffer_too_small(decoding_buffer_backup);
				}
				else
				{
					_throw_code_point_not_encodable(decoding_buffer_backup, code_point_read, t_output_encoding_write);
				}
			}
		}
		else
		{
			keep_going = false;
		}
	}
	return static_cast<std::size_t>(output_current - t_output.get_data());
}

//! \brief Compute the length of the next field as if it's parsed as string.
//! \tparam OutputEncoding The output encoding used by the string.
//! \return The length of the string in code units.
template<unicode::encoding OutputEncoding>
std::size_t text_input_archive::_compute_next_string_length()
{
	return _compute_next_string_length(&detail_text_archives::count_code_units<OutputEncoding>);
}

//! \brief Compute the length of the next field as if it's parsed as string.
//! \param t_output_encoding_size Encoding size function for determining the size of an encoded code point in bytes.
//! \return The length of the string in bytes.
std::size_t text_input_archive::_compute_next_string_length(_encoding_size_function t_output_encoding_size)
{
	std::size_t count = 0;
	std::byte const* const decoding_buffer_backup = m_decoding_buffer_current;
	bool keep_going = true;
	while (keep_going)
	{
		unicode::code_point const code_point_read = _read_code_point();
		if (code_point_read.is_valid())
		{
			count += t_output_encoding_size(code_point_read);
		}
		else
		{
			keep_going = false;
		}
	}
	m_decoding_buffer_current = decoding_buffer_backup;
	return count;
}

//! \brief Parse the separator code point.
//! \details If the next code point in the decoding buffer is not the field separator, then serialization fails.
void text_input_archive::_parse_separator()
{
	if (m_parse_separator)
	{
		_parse_raw_code_point(detail_text_archives::separator_code_point);
	}
	else
	{
		m_parse_separator = true;
	}
}

//! \brief Parse a raw code point.
//! \details If the next code point is not the requested one, then serialization fails.
void text_input_archive::_parse_raw_code_point(unicode::code_point t_code_point)
{
	std::byte const* const decoding_buffer_backup = m_decoding_buffer_current;
	unicode::code_point const code_point_read = _read_raw_code_point();
	if (code_point_read != t_code_point)
	{
		if (!code_point_read.is_valid() && (decoding_buffer_backup == m_decoding_buffer_current))
		{
			_throw_unexpected_end_of_input(decoding_buffer_backup);
		}
		else
		{
			_throw_unexpected_character(decoding_buffer_backup, code_point_read);
		}
	}
}

//! \brief Parse the next field as number.
//! \param t_number The output object with numeric type.
//! \return true if the numeric type is supported for string-to-number conversions; false otherwise.
template<typename T>
bool text_input_archive::_parse_number(T& t_number)
{
	if constexpr (traits::is_number_type_convertible_to_string_v<T>)
	{
		_parse_separator();
		std::byte const* const decoding_buffer_backup = m_decoding_buffer_current;
		std::size_t constexpr buffer_size = get_string_to_number_minimum_string_length<T>();
		char buffer[buffer_size];
		char const* const buffer_end = buffer + _read_field<unicode::encoding::ascii>({ reinterpret_cast<std::byte*>(buffer), buffer_size });
		char const* const end = string_to_number(t_number, buffer, buffer_end);
		if (end == buffer_end)
		{
			return true;
		}
		_throw_invalid_field_value(decoding_buffer_backup, type_id::of<T>().to_string());
	}
	else
	{
		// Numeric type not supported.
		return false;
	}
}

//! \brief Parse the next field as a number.
//! \details This function parses a non-numeric type through its corresponding numeric type.
//! \param t_number The output object with non-numeric type.
//! \return true if the numeric type is supported for string-to-number conversions; false otherwise.
template<typename T>
bool text_input_archive::_parse_as_number(T& t_object)
{
	using numeric_type = detail_text_archives::traits::parse_as_number_type_t<T>;
	if constexpr (traits::is_number_type_convertible_to_string_v<numeric_type>)
	{
		numeric_type value;
		_parse_number(value);
		t_object = static_cast<T>(value);
		return true;
	}
	else
	{
		// Numeric type not supported.
		return false;
	}
}

//! \brief Parse the next field as a boolean value.
//! \param t_number The output object.
void text_input_archive::_parse_bool(bool& t_object)
{
	_parse_separator();
	std::byte const* const decoding_buffer_backup = m_decoding_buffer_current;
	std::size_t constexpr buffer_length = std::max(detail_text_archives::string_true_ascii.get_length(), detail_text_archives::string_false_ascii.get_length());
	char buffer[buffer_length];
	std::size_t const buffer_effective_length = _read_field<unicode::encoding::ascii>({ reinterpret_cast<std::byte*>(buffer), buffer_length });
	const_string_view const buffer_string{ buffer, buffer_effective_length };
	if (detail_text_archives::string_true_ascii == buffer_string)
	{
		t_object = true;
	}
	else if (detail_text_archives::string_false_ascii == buffer_string)
	{
		t_object = false;
	}
	else
	{
		_throw_invalid_field_value(decoding_buffer_backup, "boolean"_sv);
	}
}

//! \brief Parse the next field as a container.
//! \param t_number The output object.
void text_input_archive::_parse_container(container& t_object)
{
	_parse_separator();
	_parse_raw_code_point(detail_text_archives::container_open_code_point);
	// Determine the container's size.
	std::byte const* const decoding_buffer_backup = m_decoding_buffer_current;
	std::size_t size = 0;
	unicode::code_point code_point_read = _read_raw_code_point();
	if (code_point_read != detail_text_archives::container_close_code_point)
	{
		// Non-empty container.
		std::size_t nesting_level = 1;
		size = 1;
		while (nesting_level > 0)
		{
			std::byte const* const previous_decoding_buffer_position = m_decoding_buffer_current;
			code_point_read = _read_raw_code_point();
			switch (code_point_read.get_value())
			{
			case detail_text_archives::escape_code_point.get_value():
				// Escape sequence. Skip the next character, whatever it is (even invalid).
				(void)_read_raw_code_point();
				break;
			case detail_text_archives::container_open_code_point.get_value():
				// Begin of a nested container.
				++nesting_level;
				break;
			case detail_text_archives::container_close_code_point.get_value():
				// End of a (potentially nested) container.
				--nesting_level;
				break;
			case detail_text_archives::container_element_separator_code_point.get_value():
				// Container element separator; increase the size, but only if it doesn't belong to a nested container.
				size += static_cast<std::size_t>(nesting_level == 1);
				break;
			case unicode::invalid_code_point.get_value():
			{
				if (decoding_buffer_backup == m_decoding_buffer_current)
				{
					_throw_unexpected_end_of_input(previous_decoding_buffer_position);
				}
				_throw_unexpected_character(previous_decoding_buffer_position, code_point_read);
			}
			default:
				// We don't care about this character.
				break;
			}
		}
	}
	m_decoding_buffer_current = decoding_buffer_backup;
	if (t_object.get_size() != size)
	{
		t_object.resize(size);
	}
	if (size > 0)
	{
		utils::container_element_frame current_frame{ *this };
		m_parse_separator = false;
		t_object.serialize_next_element(*this);
		for (std::size_t i = 1; i < size; ++i)
		{
			_parse_raw_code_point(detail_text_archives::container_element_separator_code_point);
			m_parse_separator = false;
			current_frame.set_index(i);
			t_object.serialize_next_element(*this);
		}
	}
	_parse_raw_code_point(detail_text_archives::container_close_code_point);
}

//! \brief Parse the next field as a string.
//! \param t_number The output object.
template<typename T, typename Traits>
void text_input_archive::_parse_string(basic_string<T, Traits>& t_object)
{
	_parse_separator();
	unicode::encoding constexpr encoding = detail_text_archives::traits::char_encoding_v<T>;
	std::byte const* const decoding_buffer_backup = m_decoding_buffer_current;
	// Determine the string's size.
	std::size_t size = 0;
	unicode::code_point const first_code_point = _read_raw_code_point();
	if (first_code_point != detail_text_archives::empty_string_code_point)
	{
		m_decoding_buffer_current = decoding_buffer_backup;
		size = _compute_next_string_length<encoding>();
		if (size == 0)
		{
			_throw_invalid_field_value(decoding_buffer_backup, "string"_sv);
		}
	}
	if (t_object.get_size() != size)
	{
		t_object.resize(size);
	}
	// Read the string's content.
	if (size > 0)
	{
		m_decoding_buffer_current = decoding_buffer_backup;
		_read_field<encoding>({ reinterpret_cast<std::byte*>(t_object.get_data()), t_object.get_length() * sizeof(T) });
	}
}

//! \brief Parse the next field as a blob.
//! \param t_number The output object.
void text_input_archive::_parse_blob(blob& t_object)
{
	_parse_separator();
	std::size_t const buffer_length = _compute_next_string_length<unicode::encoding::ascii>();
	if (buffer_length > 0)
	{
		std::byte const* const decoding_buffer_backup = m_decoding_buffer_current;
		auto const buffer = std::make_unique<char[]>(buffer_length);
		_read_field<unicode::encoding::ascii>({ reinterpret_cast<std::byte*>(buffer.get()), buffer_length });
		const_string_view base64_data{ buffer.get(), buffer_length };
		if (base64_data.starts_with(detail_text_archives::base64_prefix_ascii))
		{
			// Get the data as base64-encoded string.
			base64_data = base64_data.substring(detail_text_archives::base64_prefix_ascii.get_length());
			std::size_t const base64_length = base64_decoded_length(base64_data);
			if (base64_length != std::numeric_limits<std::size_t>::max())
			{
				if (t_object.get_size() != base64_length)
				{
					t_object.resize(base64_length);
				}
				if (!from_base64(base64_data, { t_object.get_data(), t_object.get_size() }))
				{
					_throw_invalid_field_value(decoding_buffer_backup, "blob"_sv, "invalid base64 data"_sv);
				}
			}
			else
			{
				_throw_invalid_field_value(decoding_buffer_backup, "blob"_sv, "invalid base64 data"_sv);
			}
		}
		else
		{
			_throw_invalid_field_value(decoding_buffer_backup, "blob"_sv, "unknown format"_sv);
		}
	}
	else
	{
		_throw_invalid_field_value(m_decoding_buffer_current, "blob"_sv, "no data was found"_sv);
	}
}

//! \brief Parse the next field as a bit set.
//! \param t_number The output object.
void text_input_archive::_parse_bit_set(bit_set& t_object)
{
	_parse_separator();
	std::size_t const buffer_length = _compute_next_string_length<unicode::encoding::ascii>();
	if (buffer_length > 0)
	{
		std::byte const* const decoding_buffer_backup = m_decoding_buffer_current;
		auto const buffer = std::make_unique<char[]>(buffer_length);
		_read_field<unicode::encoding::ascii>({ reinterpret_cast<std::byte*>(buffer.get()), buffer_length });
		const_string_view bit_string_data{ buffer.get(), buffer_length };
		if (bit_string_data.starts_with(detail_text_archives::bit_string_prefix_ascii))
		{
			bit_string_data = bit_string_data.substring(detail_text_archives::bit_string_prefix_ascii.get_length());
			std::size_t const bit_string_length = bit_string_data.get_length();
			if (t_object.get_size() != bit_string_length)
			{
				t_object.resize(bit_string_length);
			}
			for (std::size_t i = 0; i < bit_string_length; ++i)
			{
				char const bit = bit_string_data[i];
				switch (bit)
				{
				case '0':
					t_object.set_next_bit(false);
					break;

				case '1':
					t_object.set_next_bit(true);
					break;

				default:
					_throw_invalid_field_value(decoding_buffer_backup, "bit set"_sv, "the bit string contains invalid characters"_sv);
				}
			}
		}
		else
		{
			_throw_invalid_field_value(decoding_buffer_backup, "bit set"_sv, "unknown format"_sv);
		}
	}
	else
	{
		_throw_invalid_field_value(m_decoding_buffer_current, "bit set"_sv, "no data was found"_sv);
	}
}

//! \brief Throw a serialization run-time error informing that a full code unit couldn't be parsed from the non-seekable input stream.
//! \param t_bytes_read How many bytes have been actually read.
[[noreturn]] void text_input_archive::_throw_incomplete_code_unit(std::size_t t_bytes_read, std::size_t t_code_unit_size)
{
	throw runtime_error{
		*this,
		"km::serialization::text_input_archive failed to read a full %s code unit; read %zu out of %zu bytes needed.",
		_get_encoding_name_by_read_function(m_encoding_read),
		t_bytes_read,
		t_code_unit_size
	};
}

//! \brief Throw a serialization run-time error informing that a full code unit couldn't be parsed from the seekable input stream/buffer.
//! \param t_bytes_read How many bytes have been actually read.
//! \param t_offset Input stream/buffer offset where the incomplete code point was found.
[[noreturn]] void text_input_archive::_throw_incomplete_code_unit(std::size_t t_bytes_read, std::size_t t_code_unit_size, std::size_t t_offset)
{
	throw runtime_error{
		*this,
		"km::serialization::text_input_archive failed to read a full %s code unit at offset %zu; read %zu out of %zu bytes needed.",
		_get_encoding_name_by_read_function(m_encoding_read),
		t_offset,
		t_bytes_read,
		t_code_unit_size
	};
}

//! \brief Throw a serialization run-time error informing that an incomplete escape sequence was found in the input data.
//! \param t_where Position in the input buffer where the incomplete escape sequence was found.
//! \param t_offset Decoding buffer offset where the incomplete escape sequence was found.
[[noreturn]] void text_input_archive::_throw_incomplete_escape_sequence(std::byte const* t_where)
{
	auto const offset = static_cast<std::size_t>(m_decoding_buffer_current - t_where);
	throw runtime_error{
		*this,
		"km::serialization::text_input_archive failed to read a character at offset %zu of the %s input data; the escape sequence is incomplete.",
		offset,
		_get_encoding_name_by_read_function(m_encoding_read),
	};
}

namespace detail_text_input_archive
{

//! \brief Convert a code point to an UTF-8 string.
//! \param t_code_point The code point to convert.
//! \param t_conversion_buffer Buffer used for the conversion of the code point to UTF-8.
//! \return A string view pointing to the subset of the conversion buffer that contains the converted code point.
const_string_view _to_utf8(unicode::code_point t_code_point, std::byte* t_conversion_buffer) noexcept
{
	bool error;
	std::byte* const conversion_buffer_end = unicode::write_code_point<unicode::encoding::utf8>(
		t_conversion_buffer,
		t_conversion_buffer + unicode::code_unit_size<unicode::encoding::utf8>(),
		t_code_point,
		error
		);
	if (!error)
	{
		return {
			reinterpret_cast<char const*>(t_conversion_buffer),
			static_cast<std::size_t>(conversion_buffer_end - t_conversion_buffer)
		};
	}
	else
	{
		return {};
	}
}

}

//! \brief Throw a serialization run-time error informing that an invalid escape sequence was found in the input data.
//! \param t_where Position in the input buffer where the invalid escape sequence was found.
//! \param t_escape_code_point The code point found in the escape sequence.
[[noreturn]] void text_input_archive::_throw_invalid_escape_sequence(std::byte const* t_where, unicode::code_point t_escape_code_point)
{
	auto const offset = static_cast<std::size_t>(m_decoding_buffer_current - t_where);
	std::byte buffer[unicode::code_unit_size<unicode::encoding::utf8>()];
	const_string_view const escape_char = detail_text_input_archive::_to_utf8(t_escape_code_point, buffer);
	throw runtime_error{
		*this,
		"km::serialization::text_input_archive failed to read a character at offset %zu of the %s input data; invalid escape sequence '\\" KM_FMT_STRING_VIEW "' (" KM_FMT_CODE_POINT ").",
		offset,
		_get_encoding_name_by_read_function(m_encoding_read),
		KM_FMTARG_STRING_VIEW(escape_char),
		KM_FMTARG_CODE_POINT(t_escape_code_point)
	};
}

//! \brief Throw a serialization run-time error informing that an unexpected character was found in the input data.
//! \param t_where Position in the input buffer where the unexpected character was found.
//! \param t_code_point The code point found.
[[noreturn]] void text_input_archive::_throw_unexpected_character(std::byte const* t_where, unicode::code_point t_code_point)
{
	auto const offset = static_cast<std::size_t>(m_decoding_buffer_current - t_where);
	std::byte buffer[unicode::code_unit_size<unicode::encoding::utf8>()];
	const_string_view const unexpected_char = detail_text_input_archive::_to_utf8(t_code_point, buffer);
	throw runtime_error{
		*this,
		"km::serialization::text_input_archive failed to read a character at offset %zu of the %s input data; found unexpected character '" KM_FMT_STRING_VIEW "' (" KM_FMT_CODE_POINT ").",
		offset,
		_get_encoding_name_by_read_function(m_encoding_read),
		KM_FMTARG_STRING_VIEW(unexpected_char),
		KM_FMTARG_CODE_POINT(t_code_point)
	};
}

//! \brief Throw a serialization run-time error informing that the end of the input data was reached unexpectedly.
//! \param t_where Position in the input buffer before reaching the end-of-data.
[[noreturn]] void text_input_archive::_throw_unexpected_end_of_input(std::byte const* t_where)
{
	auto const offset = static_cast<std::size_t>(m_decoding_buffer_current - t_where);
	throw runtime_error{
		*this,
		"km::serialization::text_input_archive failed to read a character at offset %zu of the %s input data; unexpected end-of-data.",
		offset,
		_get_encoding_name_by_read_function(m_encoding_read)
	};
}

//! \brief Throw a serialization logic error informing that the output buffer allocated for the field is too small.
//! \param t_where Position in the input buffer when the output buffer went out of space.
[[noreturn]] void text_input_archive::_throw_output_buffer_too_small(std::byte const* t_where)
{
	auto const offset = static_cast<std::size_t>(m_decoding_buffer_current - t_where);
	throw logic_error{
		*this,
		"km::serialization::text_input_archive failed to read the field at offset %zu of the %s input text; the internal output buffer is too small.",
		offset,
		_get_encoding_name_by_read_function(m_encoding_read)
	};
}

//! \brief Throw a serialization run-time error informing that the parsed code point cannot be encoded in the target encoding.
//! \param t_where Position in the input buffer where the code point was parsed.
//! \param t_code_point The code point that failed encoding.
//! \param t_output_encoding_write Encoding function for output encoding.
[[noreturn]] void text_input_archive::_throw_code_point_not_encodable(std::byte const* t_where, unicode::code_point t_code_point, _encoding_write_function t_output_encoding_write)
{
	auto const offset = static_cast<std::size_t>(m_decoding_buffer_current - t_where);
	throw runtime_error{
		*this,
		"km::serialization::text_input_archive failed to read the field at offset %zu of the %s input text; the code point " KM_FMT_CODE_POINT " cannot be encoded in %s.",
		offset,
		_get_encoding_name_by_read_function(m_encoding_read),
		KM_FMTARG_CODE_POINT(t_code_point),
		_get_encoding_name_by_write_function(t_output_encoding_write)
	};
}

//! \brief Throw a serialization run-time error informing that the field didn't contain a valid value.
//! \param t_where Position in the input buffer where the value was parsed.
//! \param t_field_type_name Name of the field type being parsed.
//! \param t_reason Optional reason string to append at the end of the error message.
[[noreturn]] void text_input_archive::_throw_invalid_field_value(std::byte const* t_where, const_string_view t_field_type_name, const_string_view t_reason)
{
	auto const offset = static_cast<std::size_t>(m_decoding_buffer_current - t_where);
	throw runtime_error{
		*this,
		"km::serialization::text_input_archive failed to read the field at offset %zu of the %s input text; the field doesn't contain a valid " KM_FMT_STRING_VIEW " value%s" KM_FMT_STRING_VIEW ".",
		offset,
		_get_encoding_name_by_read_function(m_encoding_read),
		KM_FMTARG_STRING_VIEW(t_field_type_name),
		t_reason.is_empty() ? "" : ", ",
		KM_FMTARG_STRING_VIEW(t_reason)
	};
}

}
