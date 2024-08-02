//!
//! \file   utils/common.cc
//! \author KanjiMachine
//! \brief  Common utilities for unit tests.
//!

#include "common.h"

// C++
#include <climits>
#include <cuchar>
#include <cwchar>
#include <cstring>
#include <fstream>
#include <iomanip>

// km.common
#include <km/math_utils.h>

// km.serialization
#include <km/serialization/archive.h>

namespace km::serialization::unit_tests
{

bool are_byte_buffers_equal(span<std::byte const> t_left, span<std::byte const> t_right) noexcept
{
	return
		(t_left.get_size() == t_right.get_size()) &&
		(t_left.is_empty() || (std::memcmp(t_left.get_data(), t_right.get_data(), t_left.get_size()) == 0));
}

const_string_view buffer_to_string_view(span<std::byte const> t_buffer) noexcept
{
	return {
		reinterpret_cast<char const*>(t_buffer.get_data()),
		t_buffer.get_size()
	};
}

span<std::byte const> string_to_buffer_view(const_string_view t_string) noexcept
{
	return {
		reinterpret_cast<std::byte const*>(t_string.get_data()),
		t_string.get_size()
	};
}

bool touch_file(std::string const& t_file_path)
{
	std::fstream const stream{ t_file_path, std::ios::out };
	return stream.good();
}

std::vector<std::byte> read_file(std::string const& t_file_path)
{
	std::ifstream file{ t_file_path, std::ios::binary };
	file.seekg(0, std::ios::end);
	std::size_t const file_size = file.tellg();
	file.seekg(0, std::ios::beg);
	std::vector<std::byte> buffer;
	buffer.resize(file_size);
	file.read(reinterpret_cast<char*>(buffer.data()), file_size);
	return buffer;
}

bool write_file(std::string const& t_file_path, std::vector<std::byte> const& t_data)
{
	std::ofstream file{ t_file_path, std::ios::binary | std::ios::trunc };
	file.write(reinterpret_cast<char const*>(t_data.data()), t_data.size());
	file.flush();
	return file.good();
}

random_byte_generator::random_byte_generator() :
	m_internal_rng{ std::random_device{}() },
	m_last_generated_value{},
	m_shift_counter{ sizeof(std::uint64_t) - 1 }
{
}

std::byte random_byte_generator::operator()()
{
	++m_shift_counter;
	if (m_shift_counter < sizeof(std::uint64_t))
	{
		m_last_generated_value = rotl(m_last_generated_value, CHAR_BIT);
	}
	else
	{
		m_shift_counter = 0;
		m_last_generated_value = m_internal_rng();
	}
	std::uint64_t constexpr mask = std::numeric_limits<std::underlying_type_t<std::byte>>::max();
	return static_cast<std::byte>(m_last_generated_value & mask);
}

void section_test::serialize(archive& t_archive)
{
	t_archive(int_section_value, "int_section");
	t_archive(bool_section_value, "bool_section");
	{
		section const nested_section(t_archive, "nested_section");
		t_archive(float_section_value, "float_section");
	}
}

bool operator==(section_test const& t_left, section_test const& t_right) noexcept
{
	return
		(t_left.int_section_value == t_right.int_section_value) &&
		(t_left.bool_section_value == t_right.bool_section_value) &&
		(t_left.float_section_value == t_right.float_section_value);
}

bool operator!=(section_test const& t_left, section_test const& t_right) noexcept
{
	return !(t_left == t_right);
}

std::ostream& operator<<(std::ostream& t_stream, section_test const& t_object)
{
	std::ios_base::fmtflags const backup_flags = t_stream.flags();
	t_stream << std::boolalpha <<
		"{ " <<
		t_object.int_section_value << ", " <<
		t_object.bool_section_value << ", " <<
		t_object.float_section_value <<
		" }";
	t_stream.flags(backup_flags);
	return t_stream;
}

//! \brief Call the correct multi-byte conversion function, according to the char type.
//! \param t_output Narrow char buffer where to write the output of the conversion.
//! \param t_char The char to convert.
//! \param t_mbstate Pointer to a multi-byte conversion state object.
//! \return How many narrow characters have been written into t_output (at most MB_CUR_MAX).
template<typename CharType>
std::size_t to_multi_byte(char* t_output, CharType t_char, std::mbstate_t* t_mbstate)
{
	if constexpr (std::is_same_v<CharType, wchar_t>)
	{
		return std::wcrtomb(t_output, t_char, t_mbstate);
	}
#if KM_HAS_CHAR8
	else if constexpr (std::is_same_v<CharType, char8_t>)
	{
		return std::c8rtomb(t_output, t_char, t_mbstate);
	}
#endif
	else if constexpr (std::is_same_v<CharType, char16_t>)
	{
		return std::c16rtomb(t_output, t_char, t_mbstate);
	}
	else if constexpr (std::is_same_v<CharType, char32_t>)
	{
		return std::c32rtomb(t_output, t_char, t_mbstate);
	}
	else
	{
		static_assert(traits::static_error_v<CharType>, "to_multi_byte() not implemented for this CharType.");
	}
}

//! \brief Convert a non-narrow character string to a narrow character string (std::string).
//! \param t_string The string to convert.
//! \return t_string as a narrow character string.
template<typename CharType, typename CharTraits, typename Allocator>
std::string to_string(std::basic_string<CharType, CharTraits, Allocator> const& t_string)
{
	std::size_t length = 0;
	{
		std::mbstate_t mbstate{};
		char tmpbuf[MB_LEN_MAX];
		for (CharType c : t_string)
		{
			length += to_multi_byte(tmpbuf, c, &mbstate);
		}
	}
	std::string string(length, '\0');
	{
		length = 0;
		std::mbstate_t mbstate{};
		for (CharType c : t_string)
		{
			length += to_multi_byte(&string[length], c, &mbstate);
		}
	}
	return string;
}

std::ostream& operator<<(std::ostream& t_stream, print_wstring const& t_object)
{
	return t_stream << to_string(t_object.value);
}

#if KM_HAS_CHAR8
std::ostream& operator<<(std::ostream& t_stream, print_u8string const& t_object)
{
	return t_stream << to_string(t_object.value);
}
#endif

std::ostream& operator<<(std::ostream& t_stream, print_u16string const& t_object)
{
	return t_stream << to_string(t_object.value);
}

std::ostream& operator<<(std::ostream& t_stream, print_u32string const& t_object)
{
	return t_stream << to_string(t_object.value);
}

std::ostream& operator<<(std::ostream& t_stream, print_byte const& t_object)
{
	std::ios_base::fmtflags const backup_flags = t_stream.flags();
	char const backup_fill = t_stream.fill();
	t_stream << std::hex << std::uppercase << std::setfill('0') << std::setw(2) << std::to_integer<std::uintmax_t>(t_object.value) << std::setfill(backup_fill);
	t_stream.flags(backup_flags);
	return t_stream;
}

std::ostream& operator<<(std::ostream& t_stream, print_byte_buffer const& t_object)
{
	std::size_t const size = t_object.value.get_size();
	t_stream << "[" << size << "]{";
	if (size > 0)
	{
		if ((t_object.limit == 0) || (size <= t_object.limit))
		{
			std::ios_base::fmtflags const backup_flags = t_stream.flags();
			char const backup_fill = t_stream.fill();
			t_stream << std::hex << std::uppercase << std::setfill('0');
			for (std::byte b : t_object.value)
			{
				t_stream << " " << std::setw(2) << std::to_integer<std::uintmax_t>(b);
			}
			t_stream << " " << std::setfill(backup_fill);
			t_stream.flags(backup_flags);
		}
		else // Buffer too big.
		{
			t_stream << " ... ";
		}
	}
	return t_stream << "}";
}

std::ostream& operator<<(std::ostream& t_stream, print_text_archive_encoding const& t_object)
{
	switch (t_object.value)
	{
	case text_archive_encoding::utf8:
		return t_stream << "UTF-8";
	case text_archive_encoding::utf16le:
		return t_stream << "UTF-16LE";
	case text_archive_encoding::utf16be:
		return t_stream << "UTF-16BE";
	case text_archive_encoding::utf32le:
		return t_stream << "UTF-32LE";
	case text_archive_encoding::utf32be:
		return t_stream << "UTF-32BE";
	default:
		return t_stream << "<UNKNOWN>";
	}
}

}
