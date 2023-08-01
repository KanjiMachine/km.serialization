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
#include "interfaces/string.h"
#include "narrow_cast.h"
#include "portable_binary_archives_common.h"
#include "stream.h"

namespace km::serialization
{

namespace detail_portable_binary_input_archive
{

//! @brief Create an error object denoting that a bytes -> number conversion failed.
//! @param t_stream The input stream.
//! @param t_offset Location of the read data from the current stream position (backward).
//! @return A run-time error object to throw.
template<typename T>
static runtime_error _conversion_failed(stream& t_stream, std::size_t t_offset)
{
	const_string_view const type_name = type_id::of<T>().to_string();
	if (t_stream.is_seekable())
	{
		std::size_t const offset = t_stream.tell() - t_offset;
		throw runtime_error{
			format_string(
				"km::serialization::portable_binary_input_archive failed to convert binary data at offset %zu to value of type '" KM_FMT_STRING_VIEW "'.",
				offset,
				KM_FMTARG_STRING_VIEW(type_name)
			)
		};
	}
	else
	{
		throw runtime_error{
			format_string(
				"km::serialization::portable_binary_input_archive failed to convert binary data to value of type '" KM_FMT_STRING_VIEW "'.",
				KM_FMTARG_STRING_VIEW(type_name)
			)
		};
	}
}

//! @brief Read data from an input stream.
//! @param t_stream The input stream.
//! @param t_data Span for the data that will be read.
static void read(stream& t_stream, km::span<std::byte> t_data)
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
				format_string(
					"km::serialization::portable_binary_input_archive attempted to read %zu bytes of data at offset %zu, but managed to read only %zu.",
					data_size,
					offset,
					data_read
				)
			};
		}
		else
		{
			throw runtime_error{
				format_string(
					"km::serialization::portable_binary_input_archive attempted to read %zu bytes of data, but managed to read only %zu.",
					data_size,
					data_read
				)
			};
		}
	}
}

//! @brief Read a number from an input stream.
//! Multi-byte types are converted according to the default endian-ness (multibyte_endian).
//! @param t_stream The input stream.
//! @param t_number The number to read.
template<typename T>
static void read_number(stream& t_stream, T& t_number)
{
	std::byte buffer[sizeof(T)];
	read(t_stream, { buffer, sizeof(buffer) });

	if (bytes_to_number<detail_portable_binary_archives::multibyte_endian>(t_number, buffer, buffer + sizeof(buffer)) == nullptr)
	{
		throw _conversion_failed<T>(t_stream, sizeof(buffer));
	}
}

//! @brief Read a string from an input stream.
//! @param t_stream The input stream.
//! @param t_string The string to read.
template<typename T>
static void read_string(stream& t_stream, basic_string<T>& t_string)
{
	using fixed_size_char = detail_portable_binary_archives::traits::char_fixed_size_type_t<T>;

	std::size_t string_length = t_string.get_length();
	if (t_string.include_size())
	{
		auto serialized_string_length = narrow_cast<detail_portable_binary_archives::size_t>(string_length);
		read_number(t_stream, serialized_string_length);
		auto const new_string_length = narrow_cast<std::size_t>(serialized_string_length);
		if (string_length != new_string_length)
		{
			t_string.resize(new_string_length);
			string_length = new_string_length;
		}
	}

	std::size_t const buffer_size = string_length * sizeof(fixed_size_char);
	if constexpr ((sizeof(T) == sizeof(fixed_size_char)) && ((sizeof(T) == 1) || (detail_portable_binary_archives::multibyte_endian == endian::native)))
	{
		// The native char format is the same as the portable one.
		read(t_stream, { reinterpret_cast<std::byte*>(t_string.get_data()), buffer_size });
	}
	else
	{
		// The native char format doesn't match the portable one, so we use a temporary buffer for the conversion.
		auto const buffer = std::make_unique<std::byte[]>(buffer_size);
		std::byte* buffer_data = buffer.get();
		read(t_stream, { buffer_data, buffer_size });

		std::byte const* const buffer_data_end = buffer_data + buffer_size;
		T* string_data = t_string.get_data();
		T* const string_data_end = string_data + string_length;
		fixed_size_char value;
		for (; string_data < string_data_end; ++string_data)
		{
			std::byte const* const new_buffer_data = bytes_to_number<detail_portable_binary_archives::multibyte_endian>(value, buffer_data, buffer_data_end);
			if (new_buffer_data == nullptr)
			{
				throw _conversion_failed<fixed_size_char>(t_stream, static_cast<std::size_t>(buffer_data_end - buffer_data));
			}

			buffer_data = new_buffer_data;
			*string_data = static_cast<T>(value);
		}
	}
}

}

portable_binary_input_archive::portable_binary_input_archive(stream& t_input_stream) :
	archive{ archive_capability::input | archive_capability::stream | archive_capability::raw },
	m_input_stream{ &t_input_stream }
{
	if (!t_input_stream.is_input())
	{
		throw logic_error{ "km::serialization::portable_binary_input_archive requires an input stream." };
	}
}

portable_binary_input_archive::portable_binary_input_archive(portable_binary_input_archive&& t_other) noexcept :
	archive{ archive_capability::input | archive_capability::stream | archive_capability::raw },
	m_input_stream{ std::exchange(t_other.m_input_stream, nullptr) }
{
}

portable_binary_input_archive::~portable_binary_input_archive()
{
}

bool portable_binary_input_archive::process(void* t_object, type_id t_type_id)
{
	if (m_input_stream == nullptr)
	{
		throw logic_error{ "km::serialization::portable_binary_input_archive internal state is corrupted." };
	}

	if (t_type_id == type_id::of<signed int>())
	{
		return read(*static_cast<signed int*>(t_object));
	}
	else if (t_type_id == type_id::of<signed char>())
	{
		return read(*static_cast<signed char*>(t_object));
	}
	else if (t_type_id == type_id::of<signed short int>())
	{
		return read(*static_cast<signed short int*>(t_object));
	}
	else if (t_type_id == type_id::of<signed long int>())
	{
		return read(*static_cast<signed long int*>(t_object));
	}
	else if (t_type_id == type_id::of<signed long long int>())
	{
		return read(*static_cast<signed long long int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned int>())
	{
		return read(*static_cast<unsigned int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned char>())
	{
		return read(*static_cast<unsigned char*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned short int>())
	{
		return read(*static_cast<unsigned short int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned long int>())
	{
		return read(*static_cast<unsigned long int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned long long int>())
	{
		return read(*static_cast<unsigned long long int*>(t_object));
	}
	else if (t_type_id == type_id::of<float>())
	{
		return read(*static_cast<float*>(t_object));
	}
	else if (t_type_id == type_id::of<double>())
	{
		return read(*static_cast<double*>(t_object));
	}
	else if (t_type_id == type_id::of<long double>())
	{
		return read(*static_cast<long double*>(t_object));
	}
	else if (t_type_id == type_id::of<bool>())
	{
		return read(*static_cast<bool*>(t_object));
	}
	else if (t_type_id == type_id::of<char>())
	{
		return read(*static_cast<char*>(t_object));
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<char8_t>())
	{
		return read(*static_cast<char8_t*>(t_object));
	}
#endif
	else if (t_type_id == type_id::of<char16_t>())
	{
		return read(*static_cast<char16_t*>(t_object));
	}
	else if (t_type_id == type_id::of<char32_t>())
	{
		return read(*static_cast<char32_t*>(t_object));
}
	else if (t_type_id == type_id::of<std::byte>())
	{
		return read(*static_cast<std::byte*>(t_object));
	}
	else if (t_type_id == type_id::of<string>())
	{
		return read(*static_cast<string*>(t_object));
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<u8string>())
	{
		return read(*static_cast<u8string*>(t_object));
	}
#endif
	else if (t_type_id == type_id::of<u16string>())
	{
		return read(*static_cast<u16string*>(t_object));
	}
	else if (t_type_id == type_id::of<u32string>())
	{
		return read(*static_cast<u32string*>(t_object));
	}
	else if (t_type_id == type_id::of<blob>())
	{
		return read(*static_cast<blob*>(t_object));
	}
	else if (t_type_id == type_id::of<bit_set>())
	{
		return read(*static_cast<bit_set*>(t_object));
	}
	else
	{
		// Value not handled.
		return false;
	}
}

template<typename T>
bool portable_binary_input_archive::read(T& t_object)
{
	if constexpr (traits::is_number_type_convertible_to_bytes_v<T>)
	{
		// Almost all the arithmetic types.
		detail_portable_binary_input_archive::read_number(*m_input_stream, t_object);
	}
	else if constexpr (std::is_same_v<T, bool>)
	{
		// Bool is serialized as a single byte value using only the LSB.
		std::byte bool_byte;
		detail_portable_binary_input_archive::read(*m_input_stream, { &bool_byte, 1 });
		t_object = (bool_byte & std::byte{ 0x01 }) != std::byte{};
	}
#if KM_HAS_CHAR8
	else if constexpr (traits::is_any_of_v<T, char, char8_t, char16_t, char32_t>)
#else
	else if constexpr (traits::is_any_of_v<T, char, char16_t, char32_t>)
#endif
	{
		// Serialize as its corresponding fixed type.
		using fixed_size_char = detail_portable_binary_archives::traits::char_fixed_size_type_t<T>;
		fixed_size_char value;
		detail_portable_binary_input_archive::read_number(*m_input_stream, value);
		t_object = static_cast<T>(value);
	}
	else if constexpr (std::is_same_v<T, std::byte>)
	{
		// Read the byte as-is.
		detail_portable_binary_input_archive::read(*m_input_stream, { &t_object, 1 });
}
#if KM_HAS_CHAR8
	else if constexpr (traits::is_any_of_v<T, string, u8string, u16string, u32string>)
#else
	else if constexpr (traits::is_any_of_v<T, string, u16string, u32string>)
#endif
	{
		detail_portable_binary_input_archive::read_string(*m_input_stream, t_object);
	}
	else if constexpr (std::is_same_v<T, blob>)
	{
		// Read the blob as-is.
		std::size_t blob_size = t_object.get_size();
		if (t_object.include_size())
		{
			auto serialized_blob_size = narrow_cast<detail_portable_binary_archives::size_t>(blob_size);
			detail_portable_binary_input_archive::read_number(*m_input_stream, serialized_blob_size);
			auto const new_blob_size = narrow_cast<std::size_t>(serialized_blob_size);
			if (blob_size != new_blob_size)
			{
				t_object.resize(new_blob_size);
				blob_size = new_blob_size;
			}
		}

		detail_portable_binary_input_archive::read(*m_input_stream, { t_object.get_data(), blob_size });
	}
	else if constexpr (std::is_same_v<T, bit_set>)
	{
		// Serialize as a compact bit set.
		std::size_t bit_set_size = t_object.get_size();
		if (t_object.include_size())
		{
			auto serialized_bit_set_size = narrow_cast<detail_portable_binary_archives::size_t>(bit_set_size);
			detail_portable_binary_input_archive::read_number(*m_input_stream, serialized_bit_set_size);
			auto const new_bit_set_size = narrow_cast<std::size_t>(serialized_bit_set_size);
			if (bit_set_size != new_bit_set_size)
			{
				t_object.resize(new_bit_set_size);
				bit_set_size = new_bit_set_size;
			}
		}

		std::size_t const block_size = (bit_set_size + CHAR_BIT - 1) / CHAR_BIT;
		auto const block = std::make_unique<std::byte[]>(block_size);
		detail_portable_binary_input_archive::read(*m_input_stream, { block.get(), block_size });

		std::size_t byte_index = 0;
		std::size_t bit_index = 0;
		for (std::size_t i = 0; i < bit_set_size; ++i)
		{
			if (bit_index == CHAR_BIT)
			{
				++byte_index;
				bit_index = 0;
			}

			t_object.set_next_bit(static_cast<bool>(static_cast<unsigned int>(block[byte_index]) & (1 << bit_index)));
			++bit_index;
		}
	}
	else
	{
		// Not supported.
		return false;
	}

	return true;
}

}
