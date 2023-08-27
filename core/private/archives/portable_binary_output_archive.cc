//!
//! @file   archives/portable_binary_output_archive.cc
//! @author KanjiMachine
//! @brief  Output serialization archive that serializes data in a portable flat binary format.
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

portable_binary_output_archive::portable_binary_output_archive(stream& t_output_stream) :
	archive{ archive_capability::output | archive_capability::stream | archive_capability::flat | archive_capability::binary },
	m_output_stream{ t_output_stream }
{
	if (!t_output_stream.is_output())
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
		return write_number(*static_cast<signed int const*>(t_object));
	}
	else if (t_type_id == type_id::of<signed char>())
	{
		return write_number(*static_cast<signed char const*>(t_object));
	}
	else if (t_type_id == type_id::of<signed short int>())
	{
		return write_number(*static_cast<signed short int const*>(t_object));
	}
	else if (t_type_id == type_id::of<signed long int>())
	{
		return write_number(*static_cast<signed long int const*>(t_object));
	}
	else if (t_type_id == type_id::of<signed long long int>())
	{
		return write_number(*static_cast<signed long long int const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned int>())
	{
		return write_number(*static_cast<unsigned int const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned char>())
	{
		return write_number(*static_cast<unsigned char const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned short int>())
	{
		return write_number(*static_cast<unsigned short int const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned long int>())
	{
		return write_number(*static_cast<unsigned long int const*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned long long int>())
	{
		return write_number(*static_cast<unsigned long long int const*>(t_object));
	}
	else if (t_type_id == type_id::of<float>())
	{
		return write_number(*static_cast<float const*>(t_object));
	}
	else if (t_type_id == type_id::of<double>())
	{
		return write_number(*static_cast<double const*>(t_object));
	}
	else if (t_type_id == type_id::of<long double>())
	{
		return write_number(*static_cast<long double const*>(t_object));
	}
	else if (t_type_id == type_id::of<bool>())
	{
		write_bool(*static_cast<bool const*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<char>())
	{
		write_char(*static_cast<char const*>(t_object));
		return true;
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<char8_t>())
	{
		write_char(*static_cast<char8_t const*>(t_object));
		return true;
	}
#endif
	else if (t_type_id == type_id::of<char16_t>())
	{
		write_char(*static_cast<char16_t const*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<char32_t>())
	{
		write_char(*static_cast<char32_t const*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<std::byte>())
	{
		write({ static_cast<std::byte const*>(t_object), 1 });
		return true;
	}
	else if (t_type_id == type_id::of<container>())
	{
		write_container(*static_cast<container*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<string>())
	{
		write_string(*static_cast<string const*>(t_object));
		return true;
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<u8string>())
	{
		write_string(*static_cast<u8string const*>(t_object));
		return true;
	}
#endif
	else if (t_type_id == type_id::of<u16string>())
	{
		write_string(*static_cast<u16string const*>(t_object));
		return true;
}
	else if (t_type_id == type_id::of<u32string>())
	{
		write_string(*static_cast<u32string const*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<blob>())
	{
		write_blob(*static_cast<blob const*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<bit_set>())
	{
		write_bit_set(*static_cast<bit_set*>(t_object));
		return true;
	}
	else
	{
		// Value not handled.
		return false;
	}
}

void portable_binary_output_archive::write(span<std::byte const> t_data)
{
	std::size_t const data_size = t_data.get_size();
	std::size_t const data_written = m_output_stream.write(t_data);
	if (data_written < data_size)
	{
		if (m_output_stream.is_seekable())
		{
			std::size_t const offset = m_output_stream.tell() - data_written;
			throw runtime_error{
				*this,
				"km::serialization::portable_binary_output_archive attempted to write %zu bytes of data at offset %zu, but managed to write only %zu.",
				data_size,
				offset,
				data_written
			};
		}
		else
		{
			throw runtime_error{
				*this,
				"km::serialization::portable_binary_output_archive attempted to write %zu bytes of data, but managed to write only %zu.",
				data_size,
				data_written
			};
		}
	}
}

template<typename T>
bool portable_binary_output_archive::write_number(T const& t_number)
{
	if constexpr (traits::is_number_type_convertible_to_bytes_v<T>)
	{
		std::byte buffer[sizeof(T)];
		std::byte* const end = number_to_bytes<detail_portable_binary_archives::multibyte_endian>(t_number, buffer, buffer + sizeof(buffer));
		if (end == nullptr)
		{
			// Conversion failed.
			const_string_view const type_name = type_id::of<T>().to_string();
			if constexpr (std::is_signed_v<T>)
			{
				throw runtime_error{
					*this,
					"km::serialization::portable_binary_output_archive failed to convert value %jd of type '" KM_FMT_STRING_VIEW "' to binary data.",
					static_cast<std::intmax_t>(t_number),
					KM_FMTARG_STRING_VIEW(type_name)
				};
			}
			else
			{
				throw runtime_error{
					*this,
					"km::serialization::portable_binary_output_archive failed to convert value %ju of type '" KM_FMT_STRING_VIEW "' to binary data.",
					static_cast<std::uintmax_t>(t_number),
					KM_FMTARG_STRING_VIEW(type_name)
				};
			}
		}

		write({ buffer, static_cast<std::size_t>(end - buffer) });
		return true;
	}
	else
	{
		// Number type not supported.
		return false;
	}
}

void portable_binary_output_archive::write_bool(bool t_bool)
{
	// bool is serialized as a single byte value using only the LSB.
	std::byte const bool_byte = t_bool ? std::byte{ 1 } : std::byte{ 0 };
	write({ &bool_byte, 1 });
}

template<typename T>
void portable_binary_output_archive::write_char(T const& t_char)
{
	using fixed_size_char = detail_portable_binary_archives::char_fixed_size_type_t<T>;
	static_assert(traits::is_number_type_convertible_to_bytes_v<fixed_size_char>, "write_number() won't work as expected here.");
	write_number(static_cast<fixed_size_char>(t_char));
}

void portable_binary_output_archive::write_container(container& t_container)
{
	detail_portable_binary_archives::size_t const container_size = narrow_cast<detail_portable_binary_archives::size_t>(t_container.get_size(), *this);
	if (t_container.include_size())
	{
		write_number(container_size);
	}

	detail_portable_binary_archives::container_element_frame frame{ *this };
	for (detail_portable_binary_archives::size_t i = 0; i < container_size; ++i)
	{
		frame.set_index(i);
		t_container.serialize_next_element(*this);
	}
}

template<typename T, typename Traits>
void portable_binary_output_archive::write_string(basic_string<T, Traits> const& t_string)
{
	using fixed_size_char = detail_portable_binary_archives::char_fixed_size_type_t<T>;

	detail_portable_binary_archives::size_t const string_length = narrow_cast<detail_portable_binary_archives::size_t>(t_string.get_length(), *this);
	if (t_string.include_size())
	{
		write_number(string_length);
	}

	detail_portable_binary_archives::size_t const buffer_size = string_length * static_cast<detail_portable_binary_archives::size_t>(sizeof(fixed_size_char));
	if constexpr ((sizeof(T) == sizeof(fixed_size_char)) && ((sizeof(T) == 1) || (detail_portable_binary_archives::multibyte_endian == endian::native)))
	{
		// The native char format is the same as the portable one.
		write({ reinterpret_cast<std::byte const*>(t_string.get_const_data()), static_cast<std::size_t>(buffer_size) });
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
			buffer_data = number_to_bytes<detail_portable_binary_archives::multibyte_endian>(value, buffer_data, buffer_data_end);
			if (buffer_data == nullptr)
			{
				// Conversion failed.
				const_string_view const char_type_name = type_id::of<T>().to_string();
				if constexpr (std::is_signed_v<fixed_size_char>)
				{
					throw runtime_error{
						*this,
						"km::serialization::portable_binary_output_archive failed to convert value %jd of char type '" KM_FMT_STRING_VIEW "' to binary data.",
						static_cast<std::intmax_t>(value),
						KM_FMTARG_STRING_VIEW(char_type_name)
					};
				}
				else
				{
					throw runtime_error{
						*this,
						"km::serialization::portable_binary_output_archive failed to convert value %ju of char type '" KM_FMT_STRING_VIEW "' to binary data.",
						static_cast<std::uintmax_t>(value),
						KM_FMTARG_STRING_VIEW(char_type_name)
					};
				}
			}
		}

		write({ buffer.get(), static_cast<std::size_t>(buffer_data - buffer.get()) });
	}
}

void portable_binary_output_archive::write_blob(blob const& t_blob)
{
	// Write the blob as-is.
	detail_portable_binary_archives::size_t const blob_size = narrow_cast<detail_portable_binary_archives::size_t>(t_blob.get_size(), *this);
	if (t_blob.include_size())
	{
		write_number(blob_size);
	}
	write({ t_blob.get_const_data(), static_cast<size_t>(blob_size) });
}

void portable_binary_output_archive::write_bit_set(bit_set& t_bit_set)
{
	// Serialize as a compact bit set.
	detail_portable_binary_archives::size_t const bit_set_size = narrow_cast<detail_portable_binary_archives::size_t>(t_bit_set.get_size(), *this);
	if (t_bit_set.include_size())
	{
		write_number(bit_set_size);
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

	write({ block.get(), block_size });
}

}
