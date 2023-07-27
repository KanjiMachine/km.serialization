//!
//! @file   archives/binary_output_archive.cc
//! @author KanjiMachine
//! @brief  Output serialization archive that serializes data in a binary format.
//!

#include "archives/binary_output_archive.h"

// C++
#include <cstddef>

// km.common
#include <km/format_string.h>

#include "error.h"
#include "interfaces/string.h"
#include "interfaces/blob.h"
#include "stream.h"

namespace km::serialization
{

namespace detail_binary_output_archive
{

static void write(stream& t_stream, km::span<std::byte const> t_data)
{
	std::size_t const data_size = t_data.get_size();
	std::size_t const data_written = t_stream.write(t_data);
	if (data_written < data_size)
	{
		throw runtime_error{
			format_string(
				"km::serialization::binary_output_archive attempted to write %zu bytes of data, but managed to write only %zu.",
				data_size,
				data_written
			)
		};
	}
}

}

binary_output_archive::binary_output_archive(stream& t_output_stream) :
	archive{ archive_capability::output | archive_capability::stream | archive_capability::raw },
	m_output_stream{ &t_output_stream }
{
	if (!t_output_stream.is_output())
	{
		throw logic_error{ "km::serialization::binary_output_archive requires an output stream." };
	}
}

binary_output_archive::binary_output_archive(binary_output_archive&& t_other) noexcept :
	archive{ archive_capability::output | archive_capability::stream | archive_capability::raw },
	m_output_stream{ std::exchange(t_other.m_output_stream, nullptr) }
{
}

binary_output_archive::~binary_output_archive()
{
}

bool binary_output_archive::process(void* t_object, type_id t_type_id)
{
	if (m_output_stream == nullptr)
	{
		throw logic_error{ "km::serialization::binary_output_archive internal state is corrupted." };
	}

	std::byte const* data = reinterpret_cast<std::byte const*>(t_object);
	std::size_t data_size = 0;

	if (t_type_id == type_id::of<signed int>())
	{
		data_size = sizeof(signed int);
	}
	else if (t_type_id == type_id::of<signed char>())
	{
		data_size = sizeof(signed char);
	}
	else if (t_type_id == type_id::of<signed short int>())
	{
		data_size = sizeof(signed short int);
	}
	else if (t_type_id == type_id::of<signed long int>())
	{
		data_size = sizeof(signed long int);
	}
	else if (t_type_id == type_id::of<signed long long int>())
	{
		data_size = sizeof(signed long long int);
	}
	else if (t_type_id == type_id::of<unsigned int>())
	{
		data_size = sizeof(unsigned int);
	}
	else if (t_type_id == type_id::of<unsigned char>())
	{
		data_size = sizeof(unsigned char);
	}
	else if (t_type_id == type_id::of<unsigned short int>())
	{
		data_size = sizeof(unsigned short int);
	}
	else if (t_type_id == type_id::of<unsigned long int>())
	{
		data_size = sizeof(unsigned long int);
	}
	else if (t_type_id == type_id::of<unsigned long long int>())
	{
		data_size = sizeof(unsigned long long int);
	}
	else if (t_type_id == type_id::of<float>())
	{
		data_size = sizeof(float);
	}
	else if (t_type_id == type_id::of<double>())
	{
		data_size = sizeof(double);
	}
	else if (t_type_id == type_id::of<long double>())
	{
		data_size = sizeof(long double);
	}
	else if (t_type_id == type_id::of<bool>())
	{
		data_size = sizeof(bool);
	}
	else if (t_type_id == type_id::of<char>())
	{
		data_size = sizeof(char);
	}
	else if (t_type_id == type_id::of<wchar_t>())
	{
		data_size = sizeof(wchar_t);
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<char8_t>())
	{
		data_size = sizeof(char8_t);
	}
#endif
	else if (t_type_id == type_id::of<char16_t>())
	{
		data_size = sizeof(char16_t);
	}
	else if (t_type_id == type_id::of<char32_t>())
	{
		data_size = sizeof(char32_t);
	}
	else if (t_type_id == type_id::of<std::byte>())
	{
		data_size = sizeof(std::byte);
	}
	else if (t_type_id == type_id::of<string>())
	{
		string const& string_object = *reinterpret_cast<string const*>(t_object);

		std::size_t const string_length = string_object.get_length();
		if (string_object.include_size())
		{
			// Write string length.
			detail_binary_output_archive::write(*m_output_stream, { reinterpret_cast<std::byte const*>(&string_length), sizeof(std::size_t) });
		}

		data = reinterpret_cast<std::byte const*>(string_object.get_const_data());
		data_size = string_length * sizeof(string::char_type);
	}
	else if (t_type_id == type_id::of<wstring>())
	{
		wstring const& string_object = *reinterpret_cast<wstring const*>(t_object);

		std::size_t const string_length = string_object.get_length();
		if (string_object.include_size())
		{
			// Write string length.
			detail_binary_output_archive::write(*m_output_stream, { reinterpret_cast<std::byte const*>(&string_length), sizeof(std::size_t) });
		}

		data = reinterpret_cast<std::byte const*>(string_object.get_const_data());
		data_size = string_length * sizeof(wstring::char_type);
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<u8string>())
	{
		u8string const& string_object = *reinterpret_cast<u8string const*>(t_object);

		std::size_t const string_length = string_object.get_length();
		if (string_object.include_size())
		{
			// Write string length.
			detail_binary_output_archive::write(*m_output_stream, { reinterpret_cast<std::byte const*>(&string_length), sizeof(std::size_t) });
		}

		data = reinterpret_cast<std::byte const*>(string_object.get_const_data());
		data_size = string_length * sizeof(u8string::char_type);
	}
#endif
	else if (t_type_id == type_id::of<u16string>())
	{
		u16string const& string_object = *reinterpret_cast<u16string const*>(t_object);

		std::size_t const string_length = string_object.get_length();
		if (string_object.include_size())
		{
			// Write string length.
			detail_binary_output_archive::write(*m_output_stream, { reinterpret_cast<std::byte const*>(&string_length), sizeof(std::size_t) });
		}

		data = reinterpret_cast<std::byte const*>(string_object.get_const_data());
		data_size = string_length * sizeof(u16string::char_type);
	}
	else if (t_type_id == type_id::of<u32string>())
	{
		u32string const& string_object = *reinterpret_cast<u32string const*>(t_object);

		std::size_t const string_length = string_object.get_length();
		if (string_object.include_size())
		{
			// Write string length.
			detail_binary_output_archive::write(*m_output_stream, { reinterpret_cast<std::byte const*>(&string_length), sizeof(std::size_t) });
		}

		data = reinterpret_cast<std::byte const*>(string_object.get_const_data());
		data_size = string_length * sizeof(u32string::char_type);
	}
	else if (t_type_id == type_id::of<blob>())
	{
		blob const& blob_object = *reinterpret_cast<blob const*>(t_object);

		std::size_t const blob_size = blob_object.get_size();
		if (blob_object.include_size())
		{
			// Write blob length.
			detail_binary_output_archive::write(*m_output_stream, { reinterpret_cast<std::byte const*>(&blob_size), sizeof(std::size_t) });
		}

		data = blob_object.get_const_data();
		data_size = blob_size;
	}
	else
	{
		// Value not handled.
		return false;
	}

	detail_binary_output_archive::write(*m_output_stream, { data, data_size });

	// Value handled.
	return true;
}

}
