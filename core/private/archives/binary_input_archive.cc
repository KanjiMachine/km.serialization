//!
//! @file   archives/binary_input_archive.cc
//! @author KanjiMachine
//! @brief  Input serialization archive that deserializes data encoded in a binary format.
//!

#include "archives/binary_input_archive.h"

// C++
#include <cstddef>

// km.common
#include <km/format_string.h>

#include "error.h"
#include "interfaces/block.h"
#include "interfaces/string.h"
#include "stream.h"

namespace km::serialization
{

namespace detail_binary_input_archive
{

static void read(stream& t_stream, km::span<std::byte> t_data)
{
	std::size_t const data_size = t_data.get_size();
	std::size_t const data_read = t_stream.read(t_data);
	if (data_read < data_size)
	{
		throw runtime_error{
			format_string(
				"km::serialization::binary_input_archive attempted to read %zu bytes of data, but managed to read only %zu.",
				data_size,
				data_read
			)
		};
	}
}

}

binary_input_archive::binary_input_archive(stream& t_input_stream) :
	archive{ archive_capability::input | archive_capability::stream | archive_capability::raw },
	m_input_stream{ &t_input_stream }
{
	if (!t_input_stream.is_input())
	{
		throw logic_error{ "km::serialization::binary_input_archive requires an input stream." };
	}
}

binary_input_archive::binary_input_archive(binary_input_archive&& t_other) noexcept :
	archive{ archive_capability::input | archive_capability::stream | archive_capability::raw },
	m_input_stream{ std::exchange(t_other.m_input_stream, nullptr) }
{
}

binary_input_archive::~binary_input_archive()
{
}

bool binary_input_archive::process(void* t_object, type_id t_type_id)
{
	if (m_input_stream == nullptr)
	{
		throw logic_error{ "km::serialization::binary_input_archive internal state is corrupted." };
	}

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
			detail_binary_input_archive::read(*m_input_stream, { reinterpret_cast<std::byte*>(&new_string_length), sizeof(std::size_t) });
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
			detail_binary_input_archive::read(*m_input_stream, { reinterpret_cast<std::byte*>(&new_string_length), sizeof(std::size_t) });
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
			detail_binary_input_archive::read(*m_input_stream, { reinterpret_cast<std::byte*>(&new_string_length), sizeof(std::size_t) });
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
			detail_binary_input_archive::read(*m_input_stream, { reinterpret_cast<std::byte*>(&new_string_length), sizeof(std::size_t) });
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
			detail_binary_input_archive::read(*m_input_stream, { reinterpret_cast<std::byte*>(&new_string_length), sizeof(std::size_t) });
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

		if (blob_object.include_size())
		{
			// Read blob length.
			std::size_t blob_length{};
			detail_binary_input_archive::read(*m_input_stream, { reinterpret_cast<std::byte*>(&blob_length), sizeof(std::size_t) });
			blob_object.resize(blob_length);
		}
		std::size_t blob_length = blob_object.get_size();
		if (blob_object.include_size())
		{
			// Read blob length.
			std::size_t new_blob_length{};
			detail_binary_input_archive::read(*m_input_stream, { reinterpret_cast<std::byte*>(&new_blob_length), sizeof(std::size_t) });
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

	detail_binary_input_archive::read(*m_input_stream, { data, data_size });

	// Value handled.
	return true;
}

}
