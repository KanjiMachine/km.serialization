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
#include "interfaces/string.h"
#include "narrow_cast.h"
#include "portable_binary_archives_common.h"
#include "stream.h"

namespace km::serialization
{

namespace detail_portable_binary_output_archive
{

//! @brief Create an error object denoting that a number -> bytes conversion failed.
//! @param t_value The value that failed the conversion.
//! @return A run-time error object to throw.
template<typename T>
static runtime_error _conversion_failed(T const& t_value)
{
	const_string_view const type_name = type_id::of<T>().to_string();
	if constexpr (std::is_signed_v<T>)
	{
		return runtime_error{
			format_string(
				"km::serialization::portable_binary_output_archive failed to convert value %jd of type '" KM_FMT_STRING_VIEW "' to binary data.",
				static_cast<std::intmax_t>(t_value),
				KM_FMTARG_STRING_VIEW(type_name)
			)
		};
	}
	else
	{
		return runtime_error{
			format_string(
				"km::serialization::portable_binary_output_archive failed to convert value %ju of type '" KM_FMT_STRING_VIEW "' to binary data.",
				static_cast<std::uintmax_t>(t_value),
				KM_FMTARG_STRING_VIEW(type_name)
			)
		};
	}
}

//! @brief Write data to an output stream.
//! @param t_stream The output stream.
//! @param t_data The data to write.
static void write(stream& t_stream, km::span<std::byte const> t_data)
{
	std::size_t const data_size = t_data.get_size();
	std::size_t const data_written = t_stream.write(t_data);
	if (data_written < data_size)
	{
		if (t_stream.is_seekable())
		{
			std::size_t const offset = t_stream.tell() - data_written;
			throw runtime_error{
				format_string(
					"km::serialization::portable_binary_output_archive attempted to write %zu bytes of data at offset %zu, but managed to write only %zu.",
					data_size,
					offset,
					data_written
				)
			};
		}
		else
		{
			throw runtime_error{
				format_string(
					"km::serialization::portable_binary_output_archive attempted to write %zu bytes of data, but managed to write only %zu.",
					data_size,
					data_written
				)
			};
		}
	}
}

//! @brief Write a number to an output stream.
//! Multi-byte types are converted according to the default endian-ness (multibyte_endian).
//! @param t_stream The output stream.
//! @param t_number The number to write.
template<typename T>
static void write_number(stream& t_stream, T t_number)
{
	std::byte buffer[sizeof(T)];
	std::byte* const end = number_to_bytes<detail_portable_binary_archives::multibyte_endian>(t_number, buffer, buffer + sizeof(buffer));
	if (end == nullptr)
	{
		throw _conversion_failed(t_number);
	}

	write(t_stream, { buffer, static_cast<std::size_t>(end - buffer) });
}

//! @brief Write a string to an output stream.
//! @param t_stream The output stream.
//! @param t_string The string to write.
template<typename T>
static void write_string(stream& t_stream, basic_string<T> const& t_string)
{
	using fixed_size_char = detail_portable_binary_archives::traits::char_fixed_size_type_t<T>;

	std::size_t const string_length = t_string.get_length();
	if (t_string.include_size())
	{
		write_number(t_stream, narrow_cast<detail_portable_binary_archives::size_t>(string_length));
	}

	std::size_t const buffer_size = string_length * sizeof(fixed_size_char);
	if constexpr ((sizeof(T) == sizeof(fixed_size_char)) && ((sizeof(T) == 1) || (detail_portable_binary_archives::multibyte_endian == endian::native)))
	{
		// The native char format is the same as the portable one.
		write(t_stream, { reinterpret_cast<std::byte const*>(t_string.get_const_data()), buffer_size });
	}
	else
	{
		// The native char format doesn't match the portable one, so we use a temporary buffer for the conversion.
		auto const buffer = std::make_unique<std::byte[]>(buffer_size);
		std::byte* buffer_data = buffer.get();
		std::byte* const buffer_data_end = buffer_data + buffer_size;
		T const* string_data = t_string.get_const_data();
		T const* const string_data_end = string_data + string_length;
		for (; string_data < string_data_end; ++string_data)
		{
			auto const value = static_cast<fixed_size_char>(*string_data);
			buffer_data = number_to_bytes<detail_portable_binary_archives::multibyte_endian>(value, buffer_data, buffer_data_end);
			if (buffer_data == nullptr)
			{
				throw _conversion_failed(value);
			}
		}

		write(t_stream, { buffer.get(), static_cast<std::size_t>(buffer_data - buffer.get()) });
	}
}

}

portable_binary_output_archive::portable_binary_output_archive(stream& t_output_stream) :
	archive{ archive_capability::output | archive_capability::stream | archive_capability::raw },
	m_output_stream{ &t_output_stream }
{
	if (!t_output_stream.is_output())
	{
		throw logic_error{ "km::serialization::portable_binary_output_archive requires an output stream." };
	}
}

portable_binary_output_archive::portable_binary_output_archive(portable_binary_output_archive&& t_other) noexcept :
	archive{ archive_capability::output | archive_capability::stream | archive_capability::raw },
	m_output_stream{ std::exchange(t_other.m_output_stream, nullptr) }
{
}

portable_binary_output_archive::~portable_binary_output_archive()
{
}

bool portable_binary_output_archive::process(void* t_object, type_id t_type_id)
{
	if (m_output_stream == nullptr)
	{
		throw logic_error{ "km::serialization::portable_binary_output_archive internal state is corrupted." };
	}

	if (t_type_id == type_id::of<signed int>())
	{
		return write(*static_cast<signed int const*>(t_object));
	}
	else if (t_type_id == type_id::of<signed char>())
	{
		return write(*static_cast<signed char const*>(t_object));
	}
	else if (t_type_id == type_id::of<signed short int>())
	{
		return write(*static_cast<signed short int const*>(t_object));
	}
	else if (t_type_id == type_id::of<signed long int>())
	{
		return write(*static_cast<signed long int const*>(t_object));
	}
	else if (t_type_id == type_id::of<signed long long int>())
	{
		return write(*static_cast<signed long long int const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned int>())
	{
		return write(*static_cast<unsigned int const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned char>())
	{
		return write(*static_cast<unsigned char const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned short int>())
	{
		return write(*static_cast<unsigned short int const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned long int>())
	{
		return write(*static_cast<unsigned long int const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned long long int>())
	{
		return write(*static_cast<unsigned long long int const*>(t_object));
	}
	else if (t_type_id == type_id::of<float>())
	{
		return write(*static_cast<float const*>(t_object));
	}
	else if (t_type_id == type_id::of<double>())
	{
		return write(*static_cast<double const*>(t_object));
	}
	else if (t_type_id == type_id::of<long double>())
	{
		return write(*static_cast<long double const*>(t_object));
	}
	else if (t_type_id == type_id::of<bool>())
	{
		return write(*static_cast<bool const*>(t_object));
	}
	else if (t_type_id == type_id::of<char>())
	{
		return write(*static_cast<char const*>(t_object));
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<char8_t>())
	{
		return write(*static_cast<char8_t const*>(t_object));
	}
#endif
	else if (t_type_id == type_id::of<char16_t>())
	{
		return write(*static_cast<char16_t const*>(t_object));
	}
	else if (t_type_id == type_id::of<char32_t>())
	{
		return write(*static_cast<char32_t const*>(t_object));
}
	else if (t_type_id == type_id::of<std::byte>())
	{
		return write(*static_cast<std::byte const*>(t_object));
	}
	else if (t_type_id == type_id::of<string>())
	{
		return write(*static_cast<string const*>(t_object));
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<u8string>())
	{
		return write(*static_cast<u8string const*>(t_object));
	}
#endif
	else if (t_type_id == type_id::of<u16string>())
	{
		return write(*static_cast<u16string const*>(t_object));
	}
	else if (t_type_id == type_id::of<u32string>())
	{
		return write(*static_cast<u32string const*>(t_object));
	}
	else if (t_type_id == type_id::of<blob>())
	{
		return write(*static_cast<blob const*>(t_object));
	}
	else if (t_type_id == type_id::of<bit_set>())
	{
		return write(*static_cast<bit_set const*>(t_object));
	}
	else
	{
		// Value not handled.
		return false;
	}
}

template<typename T>
bool portable_binary_output_archive::write(T const& t_object)
{
	if constexpr (traits::is_number_type_convertible_to_bytes_v<T>)
	{
		// Almost all the arithmetic types.
		detail_portable_binary_output_archive::write_number(*m_output_stream, t_object);
	}
	else if constexpr (std::is_same_v<T, bool>)
	{
		// Bool is serialized as a single byte value using only the LSB.
		std::byte const bool_byte = t_object ? std::byte{ 1 } : std::byte{ 0 };
		detail_portable_binary_output_archive::write(*m_output_stream, { &bool_byte, 1 });
	}
#if KM_HAS_CHAR8
	else if constexpr (traits::is_any_of_v<T, char, char8_t, char16_t, char32_t>)
#else
	else if constexpr (traits::is_any_of_v<T, char, char16_t, char32_t>)
#endif
	{
		// Serialize as its corresponding fixed type.
		using fixed_size_char = detail_portable_binary_archives::traits::char_fixed_size_type_t<T>;
		detail_portable_binary_output_archive::write_number(*m_output_stream, static_cast<fixed_size_char>(t_object));
	}
	else if constexpr (std::is_same_v<T, std::byte>)
	{
		// Write the byte as-is.
		detail_portable_binary_output_archive::write(*m_output_stream, { &t_object, 1 });
}
#if KM_HAS_CHAR8
	else if constexpr (traits::is_any_of_v<T, string, u8string, u16string, u32string>)
#else
	else if constexpr (traits::is_any_of_v<T, string, u16string, u32string>)
#endif
	{
		detail_portable_binary_output_archive::write_string(*m_output_stream, t_object);
	}
	else if constexpr (std::is_same_v<T, blob>)
	{
		// Write the blob as-is.
		std::size_t const blob_size = t_object.get_size();
		if (t_object.include_size())
		{
			detail_portable_binary_output_archive::write_number(*m_output_stream, narrow_cast<detail_portable_binary_archives::size_t>(blob_size));
		}
		detail_portable_binary_output_archive::write(*m_output_stream, { t_object.get_const_data(), blob_size });
	}
	else if constexpr (std::is_same_v<T, bit_set>)
	{
		// Serialize as a compact bit set.
		auto& bit_set_object = const_cast<bit_set&>(t_object);
		std::size_t const bit_set_size = bit_set_object.get_size();
		if (bit_set_object.include_size())
		{
			detail_portable_binary_output_archive::write_number(*m_output_stream, narrow_cast<detail_portable_binary_archives::size_t>(bit_set_size));
		}

		std::size_t const block_size = (bit_set_size + CHAR_BIT - 1) / CHAR_BIT;
		auto const block = std::make_unique<std::byte[]>(block_size);
		std::size_t byte_index = 0;
		std::size_t bit_index = 0;
		std::byte current_byte{};
		for (std::size_t i = 0; i < bit_set_size; ++i)
		{
			if (bit_index == CHAR_BIT)
			{
				block[byte_index] = current_byte;
				current_byte = {};
				++byte_index;
				bit_index = 0;
			}

			current_byte |= static_cast<std::byte>(bit_set_object.get_next_bit() * (1 << bit_index));
			++bit_index;
		}
		block[byte_index] = current_byte;

		detail_portable_binary_output_archive::write(*m_output_stream, { block.get(), block_size });
	}
	else
	{
		// Not supported.
		return false;
	}

	return true;
}

}
