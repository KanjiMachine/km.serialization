//!
//! @file   archives/portable_binary_output_archive.cc
//! @author KanjiMachine
//! @brief  Output serialization archive that serializes data in a portable binary format.
//!

#include "archives/portable_binary_output_archive.h"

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

namespace detail_portable_binary_output_archive
{

using namespace detail_portable_binary_archives;

//! @brief Create an error object denoting that a number -> bytes conversion failed.
//! @param t_archive The archive.
//! @param t_value The value that failed the conversion.
//! @return A run-time error object to throw.
template<typename T>
static runtime_error _conversion_failed(portable_binary_output_archive& t_archive, T const& t_value)
{
	const_string_view const type_name = type_id::of<T>().to_string();
	if constexpr (std::is_signed_v<T>)
	{
		return runtime_error{
			t_archive,
			"km::serialization::portable_binary_output_archive failed to convert value %jd of type '" KM_FMT_STRING_VIEW "' to binary data.",
			static_cast<std::intmax_t>(t_value),
			KM_FMTARG_STRING_VIEW(type_name)
		};
	}
	else
	{
		return runtime_error{
			t_archive,
			"km::serialization::portable_binary_output_archive failed to convert value %ju of type '" KM_FMT_STRING_VIEW "' to binary data.",
			static_cast<std::uintmax_t>(t_value),
			KM_FMTARG_STRING_VIEW(type_name)
		};
	}
}

//! @brief Write raw data to an output stream.
//! @param t_archive The archive.
//! @param t_stream The output stream.
//! @param t_data The data to write.
static bool write(portable_binary_output_archive& t_archive, stream& t_stream, km::span<std::byte const> t_data)
{
	std::size_t const data_size = t_data.get_size();
	std::size_t const data_written = t_stream.write(t_data);
	if (data_written < data_size)
	{
		if (t_stream.is_seekable())
		{
			std::size_t const offset = t_stream.tell() - data_written;
			throw runtime_error{
				t_archive,
				"km::serialization::portable_binary_output_archive attempted to write %zu bytes of data at offset %zu, but managed to write only %zu.",
				data_size,
				offset,
				data_written
			};
		}
		else
		{
			throw runtime_error{
				t_archive,
				"km::serialization::portable_binary_output_archive attempted to write %zu bytes of data, but managed to write only %zu.",
				data_size,
				data_written
			};
		}
	}

	return true;
}

//! @brief Write a number to an output stream.
//! @param t_archive The archive.
//! @param t_stream The output stream.
//! @param t_number The number to write.
template<typename T>
static bool write_number(portable_binary_output_archive& t_archive, stream& t_stream, T t_number)
{
	if constexpr (traits::is_number_type_convertible_to_bytes_v<T>)
	{
		std::byte buffer[sizeof(T)];
		std::byte* const end = number_to_bytes<multibyte_endian>(t_number, buffer, buffer + sizeof(buffer));
		if (end == nullptr)
		{
			throw _conversion_failed(t_archive, t_number);
		}

		write(t_archive, t_stream, { buffer, static_cast<std::size_t>(end - buffer) });

		return true;
	}
	else
	{
		// Number type not supported.
		return false;
	}
}

//! @brief Write a bool to an output stream.
//! @param t_archive The archive.
//! @param t_stream The output stream.
//! @param t_bool The bool to write.
static bool write_bool(portable_binary_output_archive& t_archive, stream& t_stream, bool t_bool)
{
	// bool is serialized as a single byte value using only the LSB.
	std::byte const bool_byte = t_bool ? std::byte{ 1 } : std::byte{ 0 };
	return write(t_archive, t_stream, { &bool_byte, 1 });
}

//! @brief Write a char to an output stream.
//! @param t_archive The archive.
//! @param t_stream The output stream.
//! @param t_char The char to write.
template<typename T>
static bool write_char(portable_binary_output_archive& t_archive, stream& t_stream, T t_char)
{
	using fixed_size_char = char_fixed_size_type_t<T>;
	return write_number(t_archive, t_stream, static_cast<fixed_size_char>(t_char));
}

//! @brief Write a container to an output stream.
//! @param t_archive The archive.
//! @param t_stream The output stream.
//! @param t_container The container to write.
static bool write_container(portable_binary_output_archive& t_archive, stream& t_stream, container& t_container)
{
	size_t const container_size = narrow_cast<size_t>(t_container.get_size(), t_archive);
	if (t_container.include_size())
	{
		write_number(t_archive, t_stream, container_size);
	}

	container_element_frame frame{ t_archive };
	for (size_t i = 0; i < container_size; ++i)
	{
		frame.set_index(i);
		t_container.serialize_next_element(t_archive);
	}
	return true;
}

//! @brief Write a string to an output stream.
//! @param t_archive The archive.
//! @param t_stream The output stream.
//! @param t_string The string to write.
template<typename T>
static bool write_string(portable_binary_output_archive& t_archive, stream& t_stream, basic_string<T> const& t_string)
{
	using fixed_size_char = char_fixed_size_type_t<T>;

	size_t const string_length = narrow_cast<size_t>(t_string.get_length(), t_archive);
	if (t_string.include_size())
	{
		write_number(t_archive, t_stream, string_length);
	}

	size_t const buffer_size = string_length * static_cast<size_t>(sizeof(fixed_size_char));
	if constexpr ((sizeof(T) == sizeof(fixed_size_char)) && ((sizeof(T) == 1) || (multibyte_endian == endian::native)))
	{
		// The native char format is the same as the portable one.
		write(t_archive, t_stream, { reinterpret_cast<std::byte const*>(t_string.get_const_data()), static_cast<std::size_t>(buffer_size) });
	}
	else
	{
		// The native char format doesn't match the portable one, so we use a temporary buffer for the conversion.
		auto const buffer = std::make_unique<std::byte[]>(static_cast<std::size_t>(buffer_size));
		std::byte* buffer_data = buffer.get();
		std::byte* const buffer_data_end = buffer_data + buffer_size;
		T const* string_data = t_string.get_const_data();
		T const* const string_data_end = string_data + string_length;
		for (; string_data < string_data_end; ++string_data)
		{
			auto const value = static_cast<fixed_size_char>(*string_data);
			buffer_data = number_to_bytes<multibyte_endian>(value, buffer_data, buffer_data_end);
			if (buffer_data == nullptr)
			{
				throw _conversion_failed(t_archive, value);
			}
		}

		write(t_archive, t_stream, { buffer.get(), static_cast<std::size_t>(buffer_data - buffer.get()) });
	}

	return true;
}

//! @brief Write a blob to an output stream.
//! @param t_archive The archive.
//! @param t_stream The output stream.
//! @param t_blob The blob to write.
static bool write_blob(portable_binary_output_archive& t_archive, stream& t_stream, blob const& t_blob)
{
	// Write the blob as-is.
	size_t const blob_size = narrow_cast<size_t>(t_blob.get_size(), t_archive);
	if (t_blob.include_size())
	{
		write_number(t_archive, t_stream, blob_size);
	}
	return write(t_archive, t_stream, { t_blob.get_const_data(), static_cast<size_t>(blob_size) });
}

//! @brief Write a bit set to an output stream.
//! @param t_archive The archive.
//! @param t_stream The output stream.
//! @param t_bit_set The bit set to write.
static bool write_bit_set(portable_binary_output_archive& t_archive, stream& t_stream, bit_set& t_bit_set)
{
	// Serialize as a compact bit set.
	size_t const bit_set_size = narrow_cast<size_t>(t_bit_set.get_size(), t_archive);
	if (t_bit_set.include_size())
	{
		write_number(t_archive, t_stream, bit_set_size);
	}

	std::size_t const block_size = (static_cast<std::size_t>(bit_set_size) + CHAR_BIT - 1) / CHAR_BIT;
	auto const block = std::make_unique<std::byte[]>(block_size);
	std::byte* current_byte = block.get();
	std::size_t bit_index = 0;
	for (size_t i = 0; i < bit_set_size; ++i)
	{
		if (bit_index == CHAR_BIT)
		{
			++current_byte;
			bit_index = 0;
		}

		*current_byte |= static_cast<std::byte>(t_bit_set.get_next_bit() * (1 << bit_index));
		++bit_index;
	}

	return write(t_archive, t_stream, { block.get(), block_size });
}

}

portable_binary_output_archive::portable_binary_output_archive(stream& t_output_stream) :
	archive{ archive_capability::output | archive_capability::stream | archive_capability::flat | archive_capability::binary },
	m_output_stream{ t_output_stream }
{
	if (!m_output_stream.is_output())
	{
		throw logic_error{ *this, "km::serialization::portable_binary_output_archive requires an output stream." };
	}
}

portable_binary_output_archive::~portable_binary_output_archive()
{
}

bool portable_binary_output_archive::process(void* t_object, type_id t_type_id)
{
	if (t_type_id == type_id::of<signed int>())
	{
		return detail_portable_binary_output_archive::write_number(*this, m_output_stream, *static_cast<signed int const*>(t_object));
	}
	else if (t_type_id == type_id::of<signed char>())
	{
		return detail_portable_binary_output_archive::write_number(*this, m_output_stream, *static_cast<signed char const*>(t_object));
	}
	else if (t_type_id == type_id::of<signed short int>())
	{
		return detail_portable_binary_output_archive::write_number(*this, m_output_stream, *static_cast<signed short int const*>(t_object));
	}
	else if (t_type_id == type_id::of<signed long int>())
	{
		return detail_portable_binary_output_archive::write_number(*this, m_output_stream, *static_cast<signed long int const*>(t_object));
	}
	else if (t_type_id == type_id::of<signed long long int>())
	{
		return detail_portable_binary_output_archive::write_number(*this, m_output_stream, *static_cast<signed long long int const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned int>())
	{
		return detail_portable_binary_output_archive::write_number(*this, m_output_stream, *static_cast<unsigned int const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned char>())
	{
		return detail_portable_binary_output_archive::write_number(*this, m_output_stream, *static_cast<unsigned char const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned short int>())
	{
		return detail_portable_binary_output_archive::write_number(*this, m_output_stream, *static_cast<unsigned short int const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned long int>())
	{
		return detail_portable_binary_output_archive::write_number(*this, m_output_stream, *static_cast<unsigned long int const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned long long int>())
	{
		return detail_portable_binary_output_archive::write_number(*this, m_output_stream, *static_cast<unsigned long long int const*>(t_object));
	}
	else if (t_type_id == type_id::of<float>())
	{
		return detail_portable_binary_output_archive::write_number(*this, m_output_stream, *static_cast<float const*>(t_object));
	}
	else if (t_type_id == type_id::of<double>())
	{
		return detail_portable_binary_output_archive::write_number(*this, m_output_stream, *static_cast<double const*>(t_object));
	}
	else if (t_type_id == type_id::of<long double>())
	{
		return detail_portable_binary_output_archive::write_number(*this, m_output_stream, *static_cast<long double const*>(t_object));
	}
	else if (t_type_id == type_id::of<bool>())
	{
		return detail_portable_binary_output_archive::write_bool(*this, m_output_stream, *static_cast<bool const*>(t_object));
	}
	else if (t_type_id == type_id::of<char>())
	{
		return detail_portable_binary_output_archive::write_char(*this, m_output_stream, *static_cast<char const*>(t_object));
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<char8_t>())
	{
		return detail_portable_binary_output_archive::write_char(*this, m_output_stream, *static_cast<char8_t const*>(t_object));
	}
#endif
	else if (t_type_id == type_id::of<char16_t>())
	{
		return detail_portable_binary_output_archive::write_char(*this, m_output_stream, *static_cast<char16_t const*>(t_object));
	}
	else if (t_type_id == type_id::of<char32_t>())
	{
		return detail_portable_binary_output_archive::write_char(*this, m_output_stream, *static_cast<char32_t const*>(t_object));
}
	else if (t_type_id == type_id::of<std::byte>())
	{
		return detail_portable_binary_output_archive::write(*this, m_output_stream, { static_cast<std::byte const*>(t_object), 1 });
	}
	else if (t_type_id == type_id::of<container>())
	{
		return detail_portable_binary_output_archive::write_container(*this, m_output_stream, *static_cast<container*>(t_object));
	}
	else if (t_type_id == type_id::of<string>())
	{
		return detail_portable_binary_output_archive::write_string(*this, m_output_stream, *static_cast<string const*>(t_object));
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<u8string>())
	{
		return detail_portable_binary_output_archive::write_string(*this, m_output_stream, *static_cast<u8string const*>(t_object));
	}
#endif
	else if (t_type_id == type_id::of<u16string>())
	{
		return detail_portable_binary_output_archive::write_string(*this, m_output_stream, *static_cast<u16string const*>(t_object));
	}
	else if (t_type_id == type_id::of<u32string>())
	{
		return detail_portable_binary_output_archive::write_string(*this, m_output_stream, *static_cast<u32string const*>(t_object));
	}
	else if (t_type_id == type_id::of<blob>())
	{
		return detail_portable_binary_output_archive::write_blob(*this, m_output_stream, *static_cast<blob const*>(t_object));
	}
	else if (t_type_id == type_id::of<bit_set>())
	{
		return detail_portable_binary_output_archive::write_bit_set(*this, m_output_stream, *static_cast<bit_set*>(t_object));
	}
	else
	{
		// Value not handled.
		return false;
	}
}

}
