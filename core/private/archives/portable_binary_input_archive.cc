//!
//! @file   archives/portable_binary_input_archive.cc
//! @author KanjiMachine
//! @brief  Input serialization archive that deserializes data encoded in a portable binary format.
//!

#include "archives/portable_binary_input_archive.h"

// C++
#include <cstddef>
#include <memory>

// km.common
#include <km/format_string.h>
#include <km/number_utils.h>
#include <km/traits.h>

#include "error.h"
#include "interfaces/bit_set.h"
#include "interfaces/blob.h"
#include "interfaces/container.h"
#include "interfaces/string.h"
#include "narrow_cast.h"
#include "portable_binary_archives_common.h"
#include "stream.h"

namespace km::serialization
{

namespace detail_portable_binary_input_archive
{

using namespace detail_portable_binary_archives;

//! @brief Create an error object denoting that a bytes -> number conversion failed.
//! @param t_archive The archive.
//! @param t_stream The input stream.
//! @param t_offset Location of the read data from the current stream position (backward).
//! @return A run-time error object to throw.
template<typename T>
static runtime_error _conversion_failed(portable_binary_input_archive& t_archive, stream& t_stream, std::size_t t_offset)
{
	const_string_view const type_name = type_id::of<T>().to_string();
	if (t_stream.is_seekable())
	{
		std::size_t const offset = t_stream.tell() - t_offset;
		throw runtime_error{
			t_archive,
			"km::serialization::portable_binary_input_archive failed to convert binary data at offset %zu to value of type '" KM_FMT_STRING_VIEW "'.",
			offset,
			KM_FMTARG_STRING_VIEW(type_name)
		};
	}
	else
	{
		throw runtime_error{
			t_archive,
			"km::serialization::portable_binary_input_archive failed to convert binary data to value of type '" KM_FMT_STRING_VIEW "'.",
			KM_FMTARG_STRING_VIEW(type_name)
		};
	}
}

//! @brief Read raw data from an input stream.
//! @param t_archive The archive.
//! @param t_stream The input stream.
//! @param t_data Span for the data that will be read.
static bool read(portable_binary_input_archive& t_archive, stream& t_stream, km::span<std::byte> t_data)
{
	std::size_t const data_size = t_data.get_size();
	std::size_t const data_read = t_stream.read(t_data);
	if (data_read < data_size)
	{
		if (t_stream.is_seekable())
		{
			// Embed the offset in the error message.
			std::size_t const offset = t_stream.tell() - data_read;
			throw runtime_error{
				t_archive,
				"km::serialization::portable_binary_input_archive attempted to read %zu bytes of data at offset %zu, but managed to read only %zu.",
				data_size,
				offset,
				data_read
			};
		}
		else
		{
			throw runtime_error{
				t_archive,
				"km::serialization::portable_binary_input_archive attempted to read %zu bytes of data, but managed to read only %zu.",
				data_size,
				data_read
			};
		}
	}

	return true;
}

//! @brief Read a number from an input stream.
//! @param t_archive The archive.
//! @param t_stream The input stream.
//! @param t_number The number to read.
template<typename T>
static bool read_number(portable_binary_input_archive& t_archive, stream& t_stream, T& t_number)
{
	if constexpr (traits::is_number_type_convertible_to_bytes_v<T>)
	{
		std::byte buffer[sizeof(T)];
		read(t_archive, t_stream, { buffer, sizeof(buffer) });

		if (bytes_to_number<multibyte_endian>(t_number, buffer, buffer + sizeof(buffer)) == nullptr)
		{
			throw _conversion_failed<T>(t_archive, t_stream, sizeof(buffer));
		}

		return true;
	}
	else
	{
		// Number type not supported.
		return false;
	}
}

//! @brief Read a bool from an input stream.
//! @param t_archive The archive.
//! @param t_stream The input stream.
//! @param t_bool The bool to read.
static bool read_bool(portable_binary_input_archive& t_archive, stream& t_stream, bool& t_bool)
{
	std::byte bool_byte;
	read(t_archive, t_stream, { &bool_byte, 1 });
	t_bool = (static_cast<int>(bool_byte) & 0x01);
	return true;
}

//! @brief Read a char from an input stream.
//! @param t_archive The archive.
//! @param t_stream The input stream.
//! @param t_char The char to read.
template<typename T>
static bool read_char(portable_binary_input_archive& t_archive, stream& t_stream, T& t_char)
{
	using fixed_size_char = char_fixed_size_type_t<T>;
	fixed_size_char value;
	read_number(t_archive, t_stream, value);
	t_char = static_cast<T>(value);
	return true;
}

//! @brief Read a container from an output stream.
//! @param t_archive The archive.
//! @param t_stream The output stream.
//! @param t_container The container to read.
static bool read_container(portable_binary_input_archive& t_archive, stream& t_stream, container& t_container)
{
	size_t container_size = narrow_cast<size_t>(t_container.get_size(), t_archive);
	if (t_container.include_size())
	{
		size_t const current_container_size = container_size;
		read_number(t_archive, t_stream, container_size);
		if (current_container_size != container_size)
		{
			t_container.resize(narrow_cast<std::size_t>(container_size, t_archive));
		}
	}

	container_element_frame frame{ t_archive };
	for (size_t i = 0; i < container_size; ++i)
	{
		frame.set_index(i);
		t_container.serialize_next_element(t_archive);
	}
	return true;
}

//! @brief Read a string from an input stream.
//! @param t_archive The archive.
//! @param t_stream The input stream.
//! @param t_string The string to read.
template<typename T>
static bool read_string(portable_binary_input_archive& t_archive, stream& t_stream, basic_string<T>& t_string)
{
	using fixed_size_char = char_fixed_size_type_t<T>;

	size_t string_length = narrow_cast<size_t>(t_string.get_length(), t_archive);
	if (t_string.include_size())
	{
		size_t const current_string_length = string_length;
		read_number(t_archive, t_stream, string_length);
		if (current_string_length != string_length)
		{
			t_string.resize(narrow_cast<std::size_t>(string_length, t_archive));
		}
	}

	std::size_t const buffer_size = static_cast<std::size_t>(string_length) * sizeof(fixed_size_char);
	if constexpr ((sizeof(T) == sizeof(fixed_size_char)) && ((sizeof(T) == 1) || (multibyte_endian == endian::native)))
	{
		// The native char format is the same as the portable one.
		return read(t_archive, t_stream, { reinterpret_cast<std::byte*>(t_string.get_data()), buffer_size });
	}
	else
	{
		// The native char format doesn't match the portable one, so we use a temporary buffer for the conversion.
		auto const buffer = std::make_unique<std::byte[]>(buffer_size);
		std::byte* buffer_data = buffer.get();
		read(t_archive, t_stream, { buffer_data, buffer_size });

		std::byte const* const buffer_data_end = buffer_data + buffer_size;
		T* string_data = t_string.get_data();
		T* const string_data_end = string_data + string_length;
		fixed_size_char value;
		for (; string_data < string_data_end; ++string_data)
		{
			std::byte const* const new_buffer_data = bytes_to_number<multibyte_endian>(value, buffer_data, buffer_data_end);
			if (new_buffer_data == nullptr)
			{
				throw _conversion_failed<fixed_size_char>(t_archive, t_stream, static_cast<std::size_t>(buffer_data_end - buffer_data));
			}

			buffer_data = new_buffer_data;
			*string_data = static_cast<T>(value);
		}

		return true;
	}
}

//! @brief Read a blob from an input stream.
//! @param t_archive The archive.
//! @param t_stream The input stream.
//! @param t_blob The blob to read.
static bool read_blob(portable_binary_input_archive& t_archive, stream& t_stream, blob& t_blob)
{
	// Read the blob as-is.
	size_t blob_size = narrow_cast<size_t>(t_blob.get_size(), t_archive);
	if (t_blob.include_size())
	{
		size_t const current_blob_size = blob_size;
		read_number(t_archive, t_stream, blob_size);
		if (current_blob_size != blob_size)
		{
			t_blob.resize(narrow_cast<std::size_t>(blob_size, t_archive));
		}
	}

	return read(t_archive, t_stream, { t_blob.get_data(), static_cast<std::size_t>(blob_size) });
}

//! @brief Read a bit set from an input stream.
//! @param t_archive The archive.
//! @param t_stream The input stream.
//! @param t_bit_set The bit set to read.
static bool read_bit_set(portable_binary_input_archive& t_archive, stream& t_stream, bit_set& t_bit_set)
{
	// Serialize as a compact bit set.
	size_t bit_set_size = narrow_cast<size_t>(t_bit_set.get_size(), t_archive);
	if (t_bit_set.include_size())
	{
		size_t const current_bit_set_size = bit_set_size;
		read_number(t_archive, t_stream, bit_set_size);
		if (current_bit_set_size != bit_set_size)
		{
			t_bit_set.resize(narrow_cast<std::size_t>(bit_set_size, t_archive));
		}
	}

	std::size_t const block_size = (static_cast<std::size_t>(bit_set_size) + CHAR_BIT - 1) / CHAR_BIT;
	auto const block = std::make_unique<std::byte[]>(block_size);
	read(t_archive, t_stream, { block.get(), block_size });

	std::byte const* current_byte = block.get();
	std::size_t bit_index = 0;
	for (size_t i = 0; i < bit_set_size; ++i)
	{
		if (bit_index == CHAR_BIT)
		{
			++current_byte;
			bit_index = 0;
		}

		t_bit_set.set_next_bit(static_cast<bool>(static_cast<int>(*current_byte) & (1 << bit_index)));
		++bit_index;
	}

	return true;
}

}

portable_binary_input_archive::portable_binary_input_archive(stream& t_input_stream) :
	archive{ archive_capability::input | archive_capability::stream | archive_capability::flat | archive_capability::binary },
	m_input_stream{ t_input_stream }
{
	if (!m_input_stream.is_input())
	{
		throw logic_error{ *this, "km::serialization::portable_binary_input_archive requires an input stream." };
	}
}

portable_binary_input_archive::~portable_binary_input_archive()
{
}

bool portable_binary_input_archive::process(void* t_object, type_id t_type_id)
{
	if (t_type_id == type_id::of<signed int>())
	{
		return detail_portable_binary_input_archive::read_number(*this, m_input_stream, *static_cast<signed int*>(t_object));
	}
	else if (t_type_id == type_id::of<signed char>())
	{
		return detail_portable_binary_input_archive::read_number(*this, m_input_stream, *static_cast<signed char*>(t_object));
	}
	else if (t_type_id == type_id::of<signed short int>())
	{
		return detail_portable_binary_input_archive::read_number(*this, m_input_stream, *static_cast<signed short int*>(t_object));
	}
	else if (t_type_id == type_id::of<signed long int>())
	{
		return detail_portable_binary_input_archive::read_number(*this, m_input_stream, *static_cast<signed long int*>(t_object));
	}
	else if (t_type_id == type_id::of<signed long long int>())
	{
		return detail_portable_binary_input_archive::read_number(*this, m_input_stream, *static_cast<signed long long int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned int>())
	{
		return detail_portable_binary_input_archive::read_number(*this, m_input_stream, *static_cast<unsigned int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned char>())
	{
		return detail_portable_binary_input_archive::read_number(*this, m_input_stream, *static_cast<unsigned char*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned short int>())
	{
		return detail_portable_binary_input_archive::read_number(*this, m_input_stream, *static_cast<unsigned short int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned long int>())
	{
		return detail_portable_binary_input_archive::read_number(*this, m_input_stream, *static_cast<unsigned long int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned long long int>())
	{
		return detail_portable_binary_input_archive::read_number(*this, m_input_stream, *static_cast<unsigned long long int*>(t_object));
	}
	else if (t_type_id == type_id::of<float>())
	{
		return detail_portable_binary_input_archive::read_number(*this, m_input_stream, *static_cast<float*>(t_object));
	}
	else if (t_type_id == type_id::of<double>())
	{
		return detail_portable_binary_input_archive::read_number(*this, m_input_stream, *static_cast<double*>(t_object));
	}
	else if (t_type_id == type_id::of<long double>())
	{
		return detail_portable_binary_input_archive::read_number(*this, m_input_stream, *static_cast<long double*>(t_object));
	}
	else if (t_type_id == type_id::of<bool>())
	{
		return detail_portable_binary_input_archive::read_bool(*this, m_input_stream, *static_cast<bool*>(t_object));
	}
	else if (t_type_id == type_id::of<char>())
	{
		return detail_portable_binary_input_archive::read_char(*this, m_input_stream, *static_cast<char*>(t_object));
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<char8_t>())
	{
		return detail_portable_binary_input_archive::read_char(*this, m_input_stream, *static_cast<char8_t*>(t_object));
	}
#endif
	else if (t_type_id == type_id::of<char16_t>())
	{
		return detail_portable_binary_input_archive::read_char(*this, m_input_stream, *static_cast<char16_t*>(t_object));
	}
	else if (t_type_id == type_id::of<char32_t>())
	{
		return detail_portable_binary_input_archive::read_char(*this, m_input_stream, *static_cast<char32_t*>(t_object));
	}
	else if (t_type_id == type_id::of<std::byte>())
	{
		return detail_portable_binary_input_archive::read(*this, m_input_stream, { static_cast<std::byte*>(t_object), 1 });
	}
	else if (t_type_id == type_id::of<container>())
	{
		return detail_portable_binary_input_archive::read_container(*this, m_input_stream, *static_cast<container*>(t_object));
	}
	else if (t_type_id == type_id::of<string>())
	{
		return detail_portable_binary_input_archive::read_string(*this, m_input_stream, *static_cast<string*>(t_object));
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<u8string>())
	{
		return detail_portable_binary_input_archive::read_string(*this, m_input_stream, *static_cast<u8string*>(t_object));
	}
#endif
	else if (t_type_id == type_id::of<u16string>())
	{
		return detail_portable_binary_input_archive::read_string(*this, m_input_stream, *static_cast<u16string*>(t_object));
	}
	else if (t_type_id == type_id::of<u32string>())
	{
		return detail_portable_binary_input_archive::read_string(*this, m_input_stream, *static_cast<u32string*>(t_object));
	}
	else if (t_type_id == type_id::of<blob>())
	{
		return detail_portable_binary_input_archive::read_blob(*this, m_input_stream, *static_cast<blob*>(t_object));
	}
	else if (t_type_id == type_id::of<bit_set>())
	{
		return detail_portable_binary_input_archive::read_bit_set(*this, m_input_stream, *static_cast<bit_set*>(t_object));
	}
	else
	{
		// Value not handled.
		return false;
	}
}

}
