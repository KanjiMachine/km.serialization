//!
//! \file   archives/text_output_archive.cc
//! \author KanjiMachine
//! \brief  Output serialization archive that serializes data to a flat one-line textual format.
//!

#include "archives/text_output_archive.h"

// km.common
#include <km/base64.h>
#include <km/constexpr_utils.h>
#include <km/number_utils.h>
#include <km/unicode.h>

#include "error.h"
#include "interfaces/bit_set.h"
#include "interfaces/blob.h"
#include "interfaces/container.h"
#include "interfaces/string.h"
#include "stream.h"
#include "text_archives.h"
#include "utils/container_element_frame.h"

namespace km::serialization
{

namespace detail_text_output_archive
{

//! \brief ASCII escape table used for output.
//! \details This table maps ASCII code points (used as index) to the escape code point that will be part of the escape sequence (the escape character followed by the escape code point).
//! If the mapped value is an invalid code point, then the code point won't be escaped.
constexpr unicode::code_point ascii_output_escape_table[] = {
	/* 0x00 is \0          */ 0x0030_uc, // Null character.
	/* 0x01 is not escaped */ {},
	/* 0x02 is not escaped */ {},
	/* 0x03 is not escaped */ {},
	/* 0x04 is not escaped */ {},
	/* 0x05 is not escaped */ {},
	/* 0x06 is not escaped */ {},
	/* 0x07 is \a          */ 0x0061_uc, // Bell alert character.
	/* 0x08 is \b          */ 0x0062_uc, // Backspace character.
	/* 0x09 is \t          */ 0x0074_uc, // Horizontal tab character.
	/* 0x0A is \n          */ 0x006E_uc, // Line feed (new line) character.
	/* 0x0B is \v          */ 0x0076_uc, // Vertical tab character.
	/* 0x0C is \f          */ 0x0066_uc, // Form feed character.
	/* 0x0D is \r          */ 0x0072_uc, // Carriage return character.
	/* 0x0E is not escaped */ {},
	/* 0x0F is not escaped */ {},
	/* 0x10 is not escaped */ {},
	/* 0x11 is not escaped */ {},
	/* 0x12 is not escaped */ {},
	/* 0x13 is not escaped */ {},
	/* 0x14 is not escaped */ {},
	/* 0x15 is not escaped */ {},
	/* 0x16 is not escaped */ {},
	/* 0x17 is not escaped */ {},
	/* 0x18 is not escaped */ {},
	/* 0x19 is not escaped */ {},
	/* 0x1A is not escaped */ {},
	/* 0x1B is \e          */ 0x0065_uc, // ANSI escape character.
	/* 0x1C is not escaped */ {},
	/* 0x1D is not escaped */ {},
	/* 0x1E is not escaped */ {},
	/* 0x1F is not escaped */ {},
	/* 0x20 is not escaped */ {},
	/* 0x21 is not escaped */ {},
	/* 0x22 is not escaped */ {},
	/* 0x23 is not escaped */ {},
	/* 0x24 is not escaped */ {},
	/* 0x25 is not escaped */ {},
	/* 0x26 is not escaped */ {},
	/* 0x27 is not escaped */ {},
	/* 0x28 is not escaped */ {},
	/* 0x29 is not escaped */ {},
	/* 0x2A is \*          */ 0x002A_uc, // Empty string character.
	/* 0x2B is not escaped */ {},
	/* 0x2C is not escaped */ {},
	/* 0x2D is not escaped */ {},
	/* 0x2E is not escaped */ {},
	/* 0x2F is not escaped */ {},
	/* 0x30 is not escaped */ {},
	/* 0x31 is not escaped */ {},
	/* 0x32 is not escaped */ {},
	/* 0x33 is not escaped */ {},
	/* 0x34 is not escaped */ {},
	/* 0x35 is not escaped */ {},
	/* 0x36 is not escaped */ {},
	/* 0x37 is not escaped */ {},
	/* 0x38 is not escaped */ {},
	/* 0x39 is not escaped */ {},
	/* 0x3A is not escaped */ {},
	/* 0x3B is \;          */ 0x003B_uc, // Field separator character.
	/* 0x3C is not escaped */ {},
	/* 0x3D is not escaped */ {},
	/* 0x3E is not escaped */ {},
	/* 0x3F is not escaped */ {},
	/* 0x40 is not escaped */ {},
	/* 0x41 is not escaped */ {},
	/* 0x42 is not escaped */ {},
	/* 0x43 is not escaped */ {},
	/* 0x44 is not escaped */ {},
	/* 0x45 is not escaped */ {},
	/* 0x46 is not escaped */ {},
	/* 0x47 is not escaped */ {},
	/* 0x48 is not escaped */ {},
	/* 0x49 is not escaped */ {},
	/* 0x4A is not escaped */ {},
	/* 0x4B is not escaped */ {},
	/* 0x4C is not escaped */ {},
	/* 0x4D is not escaped */ {},
	/* 0x4E is not escaped */ {},
	/* 0x4F is not escaped */ {},
	/* 0x50 is not escaped */ {},
	/* 0x51 is not escaped */ {},
	/* 0x52 is not escaped */ {},
	/* 0x53 is not escaped */ {},
	/* 0x54 is not escaped */ {},
	/* 0x55 is not escaped */ {},
	/* 0x56 is not escaped */ {},
	/* 0x57 is not escaped */ {},
	/* 0x58 is not escaped */ {},
	/* 0x59 is not escaped */ {},
	/* 0x5A is not escaped */ {},
	/* 0x5B is \[          */ 0x005B_uc, // Container open character.
	/* 0x5C is \\          */ 0x005C_uc, // Escape character.
	/* 0x5D is \]          */ 0x005D_uc, // Container close character.
	/* 0x5E is not escaped */ {},
	/* 0x5F is not escaped */ {},
	/* 0x60 is not escaped */ {},
	/* 0x61 is not escaped */ {},
	/* 0x62 is not escaped */ {},
	/* 0x63 is not escaped */ {},
	/* 0x64 is not escaped */ {},
	/* 0x65 is not escaped */ {},
	/* 0x66 is not escaped */ {},
	/* 0x67 is not escaped */ {},
	/* 0x68 is not escaped */ {},
	/* 0x69 is not escaped */ {},
	/* 0x6A is not escaped */ {},
	/* 0x6B is not escaped */ {},
	/* 0x6C is not escaped */ {},
	/* 0x6D is not escaped */ {},
	/* 0x6E is not escaped */ {},
	/* 0x6F is not escaped */ {},
	/* 0x70 is not escaped */ {},
	/* 0x71 is not escaped */ {},
	/* 0x72 is not escaped */ {},
	/* 0x73 is not escaped */ {},
	/* 0x74 is not escaped */ {},
	/* 0x75 is not escaped */ {},
	/* 0x76 is not escaped */ {},
	/* 0x77 is not escaped */ {},
	/* 0x78 is not escaped */ {},
	/* 0x79 is not escaped */ {},
	/* 0x7A is not escaped */ {},
	/* 0x7B is not escaped */ {},
	/* 0x7C is \|          */ 0x007C_uc, // Container element separator character.
	/* 0x7D is not escaped */ {},
	/* 0x7E is not escaped */ {},
	/* 0x7F is not escaped */ {}
};
static_assert(
	array_size(ascii_output_escape_table) == (detail_text_archives::last_ascii_code_point.get_value() + 1),
	"ascii_output_escape_table must contain one entry per ASCII character.");

}

text_output_archive::text_output_archive(text_archive_encoding t_encoding, stream& t_output_stream, span<std::byte> t_encoding_buffer) :
	archive{ archive_capability::output | archive_capability::stream | archive_capability::flat },
	m_output_stream{ t_output_stream },
	m_encoding_write{},
	m_encoding_size{},
	m_encoding_buffer{ t_encoding_buffer },
	m_own_encoding_buffer{},
	m_write_separator{ false }
{
	if (!t_output_stream.is_output())
	{
		throw logic_error{ *this, "km::serialization::text_output_archive requires an output stream." };
	}

	switch (t_encoding)
	{
	case text_archive_encoding::utf8:
		m_encoding_write = &unicode::write_code_point<unicode::encoding::utf8>;
		m_encoding_size = &detail_text_archives::count_bytes<unicode::encoding::utf8>;
		break;

	case text_archive_encoding::utf16le:
		m_encoding_write = &unicode::write_code_point<unicode::encoding::utf16le>;
		m_encoding_size = &detail_text_archives::count_bytes<unicode::encoding::utf16le>;
		break;

	case text_archive_encoding::utf16be:
		m_encoding_write = &unicode::write_code_point<unicode::encoding::utf16be>;
		m_encoding_size = &detail_text_archives::count_bytes<unicode::encoding::utf16be>;
		break;

	case text_archive_encoding::utf32le:
		m_encoding_write = &unicode::write_code_point<unicode::encoding::utf32le>;
		m_encoding_size = &detail_text_archives::count_bytes<unicode::encoding::utf32le>;
		break;

	case text_archive_encoding::utf32be:
		m_encoding_write = &unicode::write_code_point<unicode::encoding::utf32be>;
		m_encoding_size = &detail_text_archives::count_bytes<unicode::encoding::utf32be>;
		break;

	default:
		throw logic_error{ *this, "km::serialization::text_output_archive was supplied with invalid encoding value %d.", static_cast<int>(t_encoding) };
	}

	// Allocate an encoding buffer if the user-provided one isn't big enough.
	if (m_encoding_buffer.get_size() < minimum_encoding_buffer_size)
	{
		std::size_t const buffer_size = default_encoding_buffer_size();
		m_own_encoding_buffer = std::make_unique<std::byte[]>(buffer_size);
		m_encoding_buffer = { m_own_encoding_buffer.get(), buffer_size };
	}
}

text_output_archive::~text_output_archive()
{
}

std::size_t text_output_archive::default_encoding_buffer_size() noexcept
{
	return 512u;
}

bool text_output_archive::process(void* t_object, type_id t_type_id)
{
	if (t_type_id == type_id::of<signed int>())
	{
		return _write_number(*static_cast<signed int const*>(t_object));
	}
	else if (t_type_id == type_id::of<signed char>())
	{
		return _write_number(*static_cast<signed char const*>(t_object));
	}
	else if (t_type_id == type_id::of<signed short int>())
	{
		return _write_number(*static_cast<signed short int const*>(t_object));
	}
	else if (t_type_id == type_id::of<signed long int>())
	{
		return _write_number(*static_cast<signed long int const*>(t_object));
	}
	else if (t_type_id == type_id::of<signed long long int>())
	{
		return _write_number(*static_cast<signed long long int const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned int>())
	{
		return _write_number(*static_cast<unsigned int const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned char>())
	{
		return _write_number(*static_cast<unsigned char const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned short int>())
	{
		return _write_number(*static_cast<unsigned short int const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned long int>())
	{
		return _write_number(*static_cast<unsigned long int const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned long long int>())
	{
		return _write_number(*static_cast<unsigned long long int const*>(t_object));
	}
	else if (t_type_id == type_id::of<float>())
	{
		return _write_number(*static_cast<float const*>(t_object));
	}
	else if (t_type_id == type_id::of<double>())
	{
		return _write_number(*static_cast<double const*>(t_object));
	}
	else if (t_type_id == type_id::of<long double>())
	{
		return _write_number(*static_cast<long double const*>(t_object));
	}
	else if (t_type_id == type_id::of<bool>())
	{
		_write_bool(*static_cast<bool const*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<char>())
	{
		return _write_as_number(*static_cast<char const*>(t_object));
	}
	else if (t_type_id == type_id::of<wchar_t>())
	{
		return _write_as_number(*static_cast<wchar_t const*>(t_object));
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<char8_t>())
	{
		return _write_as_number(*static_cast<char8_t const*>(t_object));
	}
#endif
	else if (t_type_id == type_id::of<char16_t>())
	{
		return _write_as_number(*static_cast<char16_t const*>(t_object));
	}
	else if (t_type_id == type_id::of<char32_t>())
	{
		return _write_as_number(*static_cast<char32_t const*>(t_object));
	}
	else if (t_type_id == type_id::of<std::byte>())
	{
		return _write_as_number(*static_cast<std::byte const*>(t_object));
	}
	else if (t_type_id == type_id::of<container>())
	{
		_write_container(*reinterpret_cast<container*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<string>())
	{
		_write_string(*reinterpret_cast<string const*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<wstring>())
	{
		_write_string(*reinterpret_cast<wstring const*>(t_object));
		return true;
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<u8string>())
	{
		_write_string(*reinterpret_cast<u8string const*>(t_object));
		return true;
	}
#endif
	else if (t_type_id == type_id::of<u16string>())
	{
		_write_string(*reinterpret_cast<u16string const*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<u32string>())
	{
		_write_string(*reinterpret_cast<u32string const*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<blob>())
	{
		_write_blob(*reinterpret_cast<blob const*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<bit_set>())
	{
		_write_bit_set(*reinterpret_cast<bit_set*>(t_object));
		return true;
	}
	else
	{
		// Value not handled.
		return false;
	}
}

//! \brief Write raw data to the output stream.
//! \param t_data The data to write, encoded in the output format.
void text_output_archive::_write(span<std::byte const> t_data)
{
	std::size_t const data_written = m_output_stream.write(t_data);
	if (data_written < t_data.get_size())
	{
		if (m_output_stream.is_seekable())
		{
			// Embed the offset in the error message.
			std::size_t const offset = m_output_stream.tell() - data_written;
			throw runtime_error{
				*this,
				"km::serialization::text_output_archive attempted to write %zu bytes of data at offset %zu, but managed to write only %zu.",
				t_data.get_size(),
				offset,
				data_written
			};
		}
		else
		{
			throw runtime_error{
				*this,
				"km::serialization::text_output_archive attempted to write %zu bytes of data, but managed to write only %zu.",
				t_data.get_size(),
				data_written
			};
		}
	}
}

//! \brief Write a single character.
//! \details The character will be encoded to the destination format. No escaping is performed.
void text_output_archive::_write_raw_char(unicode::code_point t_char)
{
	bool error;
	std::byte* const begin = m_encoding_buffer.get_data();
	std::byte* const end = m_encoding_write(begin, begin + m_encoding_buffer.get_size(), t_char, error);
	if (end == begin)
	{
		if (error)
		{
			throw logic_error{
				*this,
				"km::serialization::text_output_archive failed to encode the special character " KM_FMT_CODE_POINT " in %s; the character cannot be encoded in %s.",
				KM_FMTARG_CODE_POINT(t_char),
				_get_encoding_name_by_write_function(m_encoding_write),
				_get_encoding_name_by_write_function(m_encoding_write)
			};
		}
		else
		{
			throw logic_error{
				*this,
				"km::serialization::text_output_archive failed to encode the special character " KM_FMT_CODE_POINT " in %s; the encoding buffer is too small.",
				KM_FMTARG_CODE_POINT(t_char),
				_get_encoding_name_by_write_function(m_encoding_write)
			};
		}
	}

	_write({ begin, static_cast<std::size_t>(end - begin) });
}

//! \brief Write the separator character.
//! \details The separator won't be written the first time this function is called, since there's no separator before the first field.
void text_output_archive::_write_separator()
{
	if (m_write_separator)
	{
		_write_raw_char(detail_text_archives::separator_code_point);
	}
	else
	{
		// The next time we'll need it.
		m_write_separator = true;
	}
}

//! \brief Write a field.
//! \details The field's text content will be encoded to the destination format, and certain characters will be escaped.
//! \tparam Encoding The encoding of t_field_content.
//! \param t_field_content The field's text content, as a sequence of bytes; don't use the encoding buffer as source, as this function will overwrite it.
template<unicode::encoding InputEncoding>
void text_output_archive::_write_field(span<std::byte const> t_field_content)
{
	_encoding_read_function constexpr encoding_read = &unicode::read_code_point<InputEncoding>;
	_write_field(t_field_content, encoding_read);
}

//! \brief Write a field.
//! \details The field's text content will be encoded to the destination format, and certain characters will be escaped.
//! \param t_field_content The field's text content, as a sequence of bytes; don't use the encoding buffer as source, as this function will overwrite it.
//! \param t_encoding_read Encoding read function used to read code points from the field content buffer.
void text_output_archive::_write_field(span<std::byte const> t_field_content, _encoding_read_function t_encoding_read)
{
	_write_separator();

	std::byte const* input_begin = t_field_content.get_data();
	std::byte const* const input_end = input_begin + t_field_content.get_size();
	std::byte* output_begin = m_encoding_buffer.get_data();
	std::byte* const output_end = output_begin + m_encoding_buffer.get_size();
	while (input_begin < input_end)
	{
		// Convert as many characters as possible, escaping unsafe chars in the process.
		bool keep_going = true;
		bool error = false;
		std::byte const* last_input_begin;
		std::byte const* last_output_begin;
		unicode::code_point code_point;
		while (keep_going)
		{
			last_input_begin = input_begin;
			last_output_begin = output_begin;

			input_begin = t_encoding_read(input_begin, input_end, code_point);
			if (code_point.is_valid())
			{
				// Determine the escape code point.
				unicode::code_point escaped_code_point;
				if (code_point.get_value() <= detail_text_archives::last_ascii_code_point.get_value())
				{
					// ASCII characters might require escaping.
					escaped_code_point = detail_text_output_archive::ascii_output_escape_table[code_point.get_value()];
				}

				if (!escaped_code_point.is_valid())
				{
					// No escape code point. Write the code point itself.
					output_begin = m_encoding_write(output_begin, output_end, code_point, keep_going);
					// If we didn't write the code point because there's not enough space in the output buffer, then stop here.
					keep_going = !error && (output_begin != last_output_begin);
				}
				else
				{
					// Write an escape sequence using the escape code point.
					std::size_t const output_size = m_encoding_size(detail_text_archives::escape_code_point) + m_encoding_size(escaped_code_point);
					if (output_begin + output_size < output_end)
					{
						// There's enough space to write the escaped sequence.
						output_begin = m_encoding_write(output_begin, output_end, detail_text_archives::escape_code_point, error);
						output_begin = m_encoding_write(output_begin, output_end, escaped_code_point, error);
						keep_going = !error;
					}
					else
					{
						// Not enough space. Stop here.
						keep_going = false;
					}
				}
			}
			else
			{
				// An invalid code point was read.
				// If we didn't reach the end of the buffer, then an error occurred.
				error = (input_begin != input_end);
				keep_going = false;
			}
		}

		if (!error)
		{
			// No errors during conversion.
			// Write the converted string (the portion that has been processed so far).
			std::size_t const output_size = output_begin - m_encoding_buffer.get_data();
			output_begin = m_encoding_buffer.get_data();
			_write({ output_begin, output_size });
		}
		else
		{
			// An error occurred during the conversion.
			if (input_begin == nullptr)
			{
				// The input string contained invalid characters.
				throw runtime_error{
					*this,
					"km::serialization::text_output_archive failed to convert string to %s; sequence starting at offset %zu does not represent a valid code point in %s.",
					_get_encoding_name_by_write_function(m_encoding_write),
					static_cast<std::size_t>(last_input_begin - t_field_content.get_data()),
					_get_encoding_name_by_read_function(t_encoding_read)
				};
			}
			else
			{
				// Some code points could not be written in the output string.
				throw runtime_error{
					*this,
					"km::serialization::text_output_archive failed to convert string to %s; code point " KM_FMT_CODE_POINT " parsed at offset %zu cannot be encoded in %s.",
					_get_encoding_name_by_write_function(m_encoding_write),
					KM_FMTARG_CODE_POINT(code_point),
					static_cast<std::size_t>(last_input_begin - t_field_content.get_data()),
					_get_encoding_name_by_write_function(m_encoding_write)
				};
			}
		}
	}
}

//! \brief Write a number.
//! \param t_number The value to write.
//! \return true if the numeric type is supported; false otherwise.
template<typename T>
bool text_output_archive::_write_number(T const& t_number)
{
	if constexpr (traits::is_number_type_convertible_to_string_v<T>)
	{
		std::size_t constexpr number_buffer_size = get_number_to_string_minimum_string_length<T, number_to_string_format::decimal>();
		char number_buffer[number_buffer_size];
		char* const end = number_to_string<number_to_string_format::decimal>(t_number, number_buffer, number_buffer + array_size(number_buffer));
		if (end == nullptr)
		{
			// Conversion failed.
			const_string_view const type_name = type_id::of<T>().to_string();
			if constexpr (std::is_floating_point_v<T>)
			{
				throw runtime_error{
					*this,
					"km::serialization::text_output_archive failed to convert value %Lg of type '" KM_FMT_STRING_VIEW "' to text.",
					static_cast<long double>(t_number),
					KM_FMTARG_STRING_VIEW(type_name)
				};
			}
			else if constexpr (std::is_signed_v<T>)
			{
				throw runtime_error{
					*this,
					"km::serialization::text_output_archive failed to convert value %jd of type '" KM_FMT_STRING_VIEW "' to text.",
					static_cast<std::intmax_t>(t_number),
					KM_FMTARG_STRING_VIEW(type_name)
				};
			}
			else
			{
				throw runtime_error{
					*this,
					"km::serialization::text_output_archive failed to convert value %ju of type '" KM_FMT_STRING_VIEW "' to text.",
					static_cast<std::uintmax_t>(t_number),
					KM_FMTARG_STRING_VIEW(type_name)
				};
			}
		}

		_write_field<unicode::encoding::ascii>({ reinterpret_cast<std::byte const*>(number_buffer), static_cast<std::size_t>(end - number_buffer) });
		return true;
	}
	else
	{
		// Numeric type not supported.
		return false;
	}
}

//! \brief Write an object as a number.
//! \param t_object The object to write.
//! \return true if the corresponding numeric type is supported; false otherwise.
template<typename T>
bool text_output_archive::_write_as_number(T const& t_object)
{
	using numeric_type = detail_text_archives::traits::parse_as_number_type_t<T>;
	if constexpr (traits::is_number_type_convertible_to_string_v<numeric_type>)
	{
		_write_number(static_cast<numeric_type>(t_object));
		return true;
	}
	else
	{
		// Numeric type not supported.
		return false;
	}
}

//! \brief Write a boolean.
//! \param t_object The boolean to write.
void text_output_archive::_write_bool(bool t_object)
{
	span<std::byte const> const bool_value_span =
		t_object ?
		span{ reinterpret_cast<std::byte const*>(detail_text_archives::string_true_ascii.get_data()), detail_text_archives::string_true_ascii.get_length() } :
		span{ reinterpret_cast<std::byte const*>(detail_text_archives::string_false_ascii.get_data()), detail_text_archives::string_false_ascii.get_length() };
	_write_field<unicode::encoding::ascii>(bool_value_span);
}

//! \brief Write a container.
//! \param t_object The container to write.
void text_output_archive::_write_container(container& t_object)
{
	_write_separator();
	_write_raw_char(detail_text_archives::container_open_code_point);
	std::size_t const container_size = t_object.get_size();
	if (container_size > 0)
	{
		utils::container_element_frame current_frame{ *this };
		m_write_separator = false;
		t_object.serialize_next_element(*this);
		for (std::size_t i = 1; i < container_size; ++i)
		{
			_write_raw_char(detail_text_archives::container_element_separator_code_point);
			current_frame.set_index(i);
			m_write_separator = false;
			t_object.serialize_next_element(*this);
		}
	}
	_write_raw_char(detail_text_archives::container_close_code_point);
}

//! \brief Write a string.
//! \param t_object The string to write.
template<typename T, typename Traits>
void text_output_archive::_write_string(basic_string<T, Traits> const& t_object)
{
	std::size_t const string_length = t_object.get_length();
	if (string_length > 0)
	{
		constexpr unicode::encoding string_encoding = detail_text_archives::traits::char_encoding_v<T>;
		_write_field<string_encoding>({ reinterpret_cast<std::byte const*>(t_object.get_data()), t_object.get_length() * sizeof(T) });
	}
	else
	{
		// Write the empty string special character.
		_write_separator();
		_write_raw_char(detail_text_archives::empty_string_code_point);
	}
}

//! \brief Write a blob.
//! \param t_object The blob to write.
void text_output_archive::_write_blob(blob const& t_object)
{
	span<std::byte const> const blob_span{ t_object.get_const_data(), t_object.get_size() };

	std::size_t const encoded_length = base64_encoded_length(blob_span);
	std::size_t const base64_data_length = detail_text_archives::base64_prefix_ascii.get_length() + encoded_length;
	auto const base64_data = std::make_unique<char[]>(base64_data_length);
	std::memcpy(base64_data.get(), detail_text_archives::base64_prefix_ascii.get_data(), detail_text_archives::base64_prefix_ascii.get_length());
	if (!to_base64(blob_span, { base64_data.get() + detail_text_archives::base64_prefix_ascii.get_length(), encoded_length }))
	{
		throw runtime_error{ *this, "km::serialization::text_output_archive failed base64 encoding of data." };
	}

	_write_field<unicode::encoding::ascii>({ reinterpret_cast<std::byte const*>(base64_data.get()), base64_data_length });
}

//! \brief Write a bit set.
//! \param t_object The bit set to write.
void text_output_archive::_write_bit_set(bit_set& t_object)
{
	std::size_t const bit_string_length = t_object.get_size();
	std::size_t const bit_string_data_length = detail_text_archives::bit_string_prefix_ascii.get_length() + bit_string_length;
	auto const bit_string_data = std::make_unique<char[]>(bit_string_data_length);
	std::memcpy(bit_string_data.get(), detail_text_archives::bit_string_prefix_ascii.get_data(), detail_text_archives::bit_string_prefix_ascii.get_length());

	string_view const bit_string_data_view{ bit_string_data.get() + detail_text_archives::bit_string_prefix_ascii.get_length(), bit_string_length };
	for (std::size_t i = 0; i < bit_string_length; ++i)
	{
		bit_string_data_view[i] = static_cast<char>(t_object.get_next_bit() ? u8'1' : u8'0');
	}

	_write_field<unicode::encoding::ascii>({ reinterpret_cast<std::byte const*>(bit_string_data.get()), bit_string_data_length });
}

//! \brief Get the encoding's name from its read function.
//! \param t_encoding_read The encoding read function.
//! \return The encoding's name.
char const* text_output_archive::_get_encoding_name_by_read_function(_encoding_read_function t_encoding_read) noexcept
{
	// One entry per supported encoding in native byte order.
	if (t_encoding_read == &unicode::read_code_point<unicode::encoding::ascii>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::ascii>;
	}
	else if (t_encoding_read == &unicode::read_code_point<unicode::encoding::utf8>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::utf8>;
	}
	else if (t_encoding_read == &unicode::read_code_point<unicode::encoding::utf16>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::utf16>;
	}
	else if (t_encoding_read == &unicode::read_code_point<unicode::encoding::utf32>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::utf32>;
	}
	else if (t_encoding_read == &unicode::read_code_point<unicode::encoding::ucs2>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::ucs2>;
	}
	else
	{
		return detail_text_archives::traits::unknown_encoding_name;
	}
}

//! \brief Get the encoding's name from its write function.
//! \param t_encoding_write The encoding write function.
//! \return The encoding's name.
char const* text_output_archive::_get_encoding_name_by_write_function(_encoding_write_function t_encoding_write) noexcept
{
	// One entry per output encoding (text_archive_encoding).
	if (t_encoding_write == &unicode::write_code_point<unicode::encoding::utf8>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::utf8>;
	}
	else if (t_encoding_write == &unicode::write_code_point<unicode::encoding::utf16le>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::utf16le>;
	}
	else if (t_encoding_write == &unicode::write_code_point<unicode::encoding::utf16be>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::utf16be>;
	}
	else if (t_encoding_write == &unicode::write_code_point<unicode::encoding::utf32le>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::utf32le>;
	}
	else if (t_encoding_write == &unicode::write_code_point<unicode::encoding::utf32be>)
	{
		return detail_text_archives::traits::encoding_name_v<unicode::encoding::utf32be>;
	}
	else
	{
		return detail_text_archives::traits::unknown_encoding_name;
	}
}

}
