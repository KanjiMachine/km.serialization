//!
//! \file   archives/binary_input_archive.cc
//! \author KanjiMachine
//! \brief  Input serialization archive that deserializes data encoded in a flat binary format.
//!

#include "archives/binary_input_archive.h"

// C++
#include <cstring>

// km.common
#include <km/math_utils.h>

#include "error.h"
#include "interfaces/blob.h"
#include "interfaces/string.h"
#include "stream.h"

namespace km::serialization
{

binary_input_archive::binary_input_archive(stream& t_input_stream) :
	archive{ archive_capability::input | archive_capability::stream | archive_capability::flat | archive_capability::binary },
	m_input_stream{ &t_input_stream },
	m_input_buffer{},
	m_input_buffer_offset{},
	m_read_function{ &binary_input_archive::_read_stream }
{
	if (!t_input_stream.is_input())
	{
		throw logic_error{ *this, "km::serialization::binary_input_archive requires an input stream." };
	}
}

binary_input_archive::binary_input_archive(span<std::byte const> t_input_buffer) :
	archive{ archive_capability::input | archive_capability::stream | archive_capability::flat | archive_capability::binary },
	m_input_stream{},
	m_input_buffer{ t_input_buffer },
	m_input_buffer_offset{},
	m_read_function{ &binary_input_archive::_read_mmio }
{
}

binary_input_archive::~binary_input_archive()
{
}

bool binary_input_archive::process(void* t_object, type_id t_type_id)
{
	std::byte* data = reinterpret_cast<std::byte*>(t_object);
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
		auto& string_object = *reinterpret_cast<string*>(t_object);

		std::size_t string_length = string_object.get_length();
		if (string_object.include_size())
		{
			// Read string length.
			std::size_t new_string_length{};
			read({ reinterpret_cast<std::byte*>(&new_string_length), sizeof(std::size_t) });
			if (new_string_length != string_length)
			{
				string_object.resize(new_string_length);
				string_length = new_string_length;
			}
		}

		data = reinterpret_cast<std::byte*>(string_object.get_data());
		data_size = string_length * sizeof(string::char_type);
	}
	else if (t_type_id == type_id::of<wstring>())
	{
		auto& string_object = *reinterpret_cast<wstring*>(t_object);

		std::size_t string_length = string_object.get_length();
		if (string_object.include_size())
		{
			// Read string length.
			std::size_t new_string_length{};
			read({ reinterpret_cast<std::byte*>(&new_string_length), sizeof(std::size_t) });
			if (new_string_length != string_length)
			{
				string_object.resize(new_string_length);
				string_length = new_string_length;
			}
		}

		data = reinterpret_cast<std::byte*>(string_object.get_data());
		data_size = string_length * sizeof(wstring::char_type);
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<u8string>())
	{
		auto& string_object = *reinterpret_cast<u8string*>(t_object);

		std::size_t string_length = string_object.get_length();
		if (string_object.include_size())
		{
			// Read string length.
			std::size_t new_string_length{};
			read({ reinterpret_cast<std::byte*>(&new_string_length), sizeof(std::size_t) });
			if (new_string_length != string_length)
			{
				string_object.resize(new_string_length);
				string_length = new_string_length;
			}
		}

		data = reinterpret_cast<std::byte*>(string_object.get_data());
		data_size = string_length * sizeof(u8string::char_type);
	}
#endif
	else if (t_type_id == type_id::of<u16string>())
	{
		auto& string_object = *reinterpret_cast<u16string*>(t_object);

		std::size_t string_length = string_object.get_length();
		if (string_object.include_size())
		{
			// Read string length.
			std::size_t new_string_length{};
			read({ reinterpret_cast<std::byte*>(&new_string_length), sizeof(std::size_t) });
			if (new_string_length != string_length)
			{
				string_object.resize(new_string_length);
				string_length = new_string_length;
			}
		}

		data = reinterpret_cast<std::byte*>(string_object.get_data());
		data_size = string_length * sizeof(u16string::char_type);
	}
	else if (t_type_id == type_id::of<u32string>())
	{
		auto& string_object = *reinterpret_cast<u32string*>(t_object);

		std::size_t string_length = string_object.get_length();
		if (string_object.include_size())
		{
			// Read string length.
			std::size_t new_string_length{};
			read({ reinterpret_cast<std::byte*>(&new_string_length), sizeof(std::size_t) });
			if (new_string_length != string_length)
			{
				string_object.resize(new_string_length);
				string_length = new_string_length;
			}
		}

		data = reinterpret_cast<std::byte*>(string_object.get_data());
		data_size = string_length * sizeof(u32string::char_type);
	}
	else if (t_type_id == type_id::of<blob>())
	{
		auto& blob_object = *reinterpret_cast<blob*>(t_object);

		std::size_t blob_length = blob_object.get_size();
		if (blob_object.include_size())
		{
			// Read blob length.
			std::size_t new_blob_length{};
			read({ reinterpret_cast<std::byte*>(&new_blob_length), sizeof(std::size_t) });
			if (new_blob_length != blob_length)
			{
				blob_object.resize(new_blob_length);
				blob_length = new_blob_length;
			}
		}

		data = blob_object.get_data();
		data_size = blob_length;
	}
	else
	{
		// Value not handled.
		return false;
	}

	read({ data, data_size });

	// Value handled.
	return true;
}

void binary_input_archive::read(span<std::byte> t_data)
{
	(this->*m_read_function)(t_data);
}

void binary_input_archive::_read_stream(span<std::byte> t_read_buffer)
{
	std::size_t const data_size = t_read_buffer.get_size();
	std::size_t const data_read = m_input_stream->read(t_read_buffer);
	if (data_read < data_size)
	{
		// Didn't read enough data.
		if (m_input_stream->is_seekable())
		{
			// Embed the offset in the error message.
			std::size_t const offset = m_input_stream->tell() - data_read;
			throw runtime_error{
				*this,
				"km::serialization::binary_input_archive attempted to read %zu bytes of data at offset %zu, but managed to read only %zu.",
				data_size,
				offset,
				data_read
			};
		}
		else
		{
			throw runtime_error{
				*this,
				"km::serialization::binary_input_archive attempted to read %zu bytes of data, but managed to read only %zu.",
				data_size,
				data_read
			};
		}
	}
	// Read successful.
}

void binary_input_archive::_read_mmio(span<std::byte> t_read_buffer)
{
	std::size_t const data_size = t_read_buffer.get_size();
	std::size_t const new_offset = std::min(sum_no_overflow(m_input_buffer_offset, t_read_buffer.get_size()), m_input_buffer.get_size());
	std::size_t const data_read = new_offset - m_input_buffer_offset;
	if (data_read > 0)
	{
		std::memcpy(t_read_buffer.get_data(), m_input_buffer.get_data() + m_input_buffer_offset, data_read);
		m_input_buffer_offset = new_offset;
	}
	if (data_read < data_size)
	{
		// Didn't read enough data.
		std::size_t const offset = m_input_buffer_offset - data_read;
		throw runtime_error{
			*this,
			"km::serialization::binary_input_archive attempted to read %zu bytes of data at offset %zu, but managed to read only %zu.",
			data_size,
			offset,
			data_read
		};
	}
	// Read successful.
}

}
