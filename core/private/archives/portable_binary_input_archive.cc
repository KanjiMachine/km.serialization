//!
//! @file   archives/portable_binary_input_archive.cc
//! @author KanjiMachine
//! @brief  Input serialization archive that deserializes data encoded in a portable flat binary format.
//!

#include "archives/portable_binary_input_archive.h"

// C++
#include <memory>

// km.common
#include <km/format_string.h>
#include <km/math_utils.h>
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

portable_binary_input_archive::portable_binary_input_archive(stream& t_input_stream) :
	archive{ archive_capability::input | archive_capability::stream | archive_capability::flat | archive_capability::binary },
	m_input_stream{ &t_input_stream },
	m_input_buffer{},
	m_input_buffer_offset{},
	m_read_function{ &portable_binary_input_archive::_read_stream }
{
	if (!t_input_stream.is_input())
	{
		throw logic_error{ *this, "km::serialization::portable_binary_input_archive requires an input stream." };
	}
}

portable_binary_input_archive::portable_binary_input_archive(span<std::byte const> t_input_buffer) :
	archive{ archive_capability::input | archive_capability::stream | archive_capability::flat | archive_capability::binary },
	m_input_stream{},
	m_input_buffer{ t_input_buffer },
	m_input_buffer_offset{},
	m_read_function{ &portable_binary_input_archive::_read_mmio }
{
}

portable_binary_input_archive::~portable_binary_input_archive()
{
}

bool portable_binary_input_archive::process(void* t_object, type_id t_type_id)
{
	if (t_type_id == type_id::of<signed int>())
	{
		return read_number(*static_cast<signed int*>(t_object));
	}
	else if (t_type_id == type_id::of<signed char>())
	{
		return read_number(*static_cast<signed char*>(t_object));
	}
	else if (t_type_id == type_id::of<signed short int>())
	{
		return read_number(*static_cast<signed short int*>(t_object));
	}
	else if (t_type_id == type_id::of<signed long int>())
	{
		return read_number(*static_cast<signed long int*>(t_object));
	}
	else if (t_type_id == type_id::of<signed long long int>())
	{
		return read_number(*static_cast<signed long long int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned int>())
	{
		return read_number(*static_cast<unsigned int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned char>())
	{
		return read_number(*static_cast<unsigned char*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned short int>())
	{
		return read_number(*static_cast<unsigned short int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned long int>())
	{
		return read_number(*static_cast<unsigned long int*>(t_object));
	}
	else if (t_type_id == type_id::of<unsigned long long int>())
	{
		return read_number(*static_cast<unsigned long long int*>(t_object));
	}
	else if (t_type_id == type_id::of<float>())
	{
		return read_number(*static_cast<float*>(t_object));
	}
	else if (t_type_id == type_id::of<double>())
	{
		return read_number(*static_cast<double*>(t_object));
	}
	else if (t_type_id == type_id::of<long double>())
	{
		return read_number(*static_cast<long double*>(t_object));
	}
	else if (t_type_id == type_id::of<bool>())
	{
		read_bool(*static_cast<bool*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<char>())
	{
		read_char(*static_cast<char*>(t_object));
		return true;
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<char8_t>())
	{
		read_char(*static_cast<char8_t*>(t_object));
		return true;
	}
#endif
	else if (t_type_id == type_id::of<char16_t>())
	{
		read_char(*static_cast<char16_t*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<char32_t>())
	{
		read_char(*static_cast<char32_t*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<std::byte>())
	{
		read({ static_cast<std::byte*>(t_object), 1 });
		return true;
	}
	else if (t_type_id == type_id::of<container>())
	{
		read_container(*static_cast<container*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<string>())
	{
		read_string(*static_cast<string*>(t_object));
		return true;
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<u8string>())
	{
		read_string(*static_cast<u8string*>(t_object));
		return true;
	}
#endif
	else if (t_type_id == type_id::of<u16string>())
	{
		read_string(*static_cast<u16string*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<u32string>())
	{
		read_string(*static_cast<u32string*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<blob>())
	{
		read_blob(*static_cast<blob*>(t_object));
		return true;
	}
	else if (t_type_id == type_id::of<bit_set>())
	{
		read_bit_set(*static_cast<bit_set*>(t_object));
		return true;
	}
	else
	{
		// Value not handled.
		return false;
	}
}

void portable_binary_input_archive::read(span<std::byte> t_data)
{
	(this->*m_read_function)(t_data);
}

template<typename T>
bool portable_binary_input_archive::read_number(T& t_number)
{
	if constexpr (traits::is_number_type_convertible_to_bytes_v<T>)
	{
		std::byte buffer[sizeof(T)];
		read({ buffer, sizeof(buffer) });

		if (bytes_to_number<detail_portable_binary_archives::multibyte_endian>(t_number, buffer, buffer + sizeof(buffer)) == nullptr)
		{
			// Conversion failed.
			const_string_view const type_name = type_id::of<T>().to_string();
			if (m_input_stream)
			{
				if (m_input_stream->is_seekable())
				{
					std::size_t const offset = m_input_stream->tell() - sizeof(buffer);
					throw runtime_error{
						*this,
						"km::serialization::portable_binary_input_archive failed to convert binary data at offset %zu to value of type '" KM_FMT_STRING_VIEW "'.",
						offset,
						KM_FMTARG_STRING_VIEW(type_name)
					};
				}
				else
				{
					throw runtime_error{
						*this,
						"km::serialization::portable_binary_input_archive failed to convert binary data to value of type '" KM_FMT_STRING_VIEW "'.",
						KM_FMTARG_STRING_VIEW(type_name)
					};
				}
			}
			else
			{
				std::size_t const offset = m_input_buffer_offset - sizeof(buffer);
				throw runtime_error{
					*this,
					"km::serialization::portable_binary_input_archive failed to convert binary data at offset %zu to value of type '" KM_FMT_STRING_VIEW "'.",
					offset,
					KM_FMTARG_STRING_VIEW(type_name)
				};
			}
		}

		return true;
	}
	else
	{
		// Number type not supported.
		return false;
	}
}

void portable_binary_input_archive::read_bool(bool& t_bool)
{
	std::byte bool_byte;
	read({ &bool_byte, 1 });
	t_bool = (static_cast<int>(bool_byte) & 0x01);
}

//! @brief Read a char from an input stream.
//! @param t_archive The archive.
//! @param t_stream The input stream.
//! @param t_char The char to read.
template<typename T>
void portable_binary_input_archive::read_char(T& t_char)
{
	using fixed_size_char = detail_portable_binary_archives::char_fixed_size_type_t<T>;
	fixed_size_char value;
	static_assert(traits::is_number_type_convertible_to_bytes_v<fixed_size_char>, "read_number() won't work as expected here.");
	read_number(value);
	t_char = static_cast<T>(value);
}

void portable_binary_input_archive::read_container(container& t_container)
{
	detail_portable_binary_archives::size_t container_size = narrow_cast<detail_portable_binary_archives::size_t>(t_container.get_size(), *this);
	if (t_container.include_size())
	{
		detail_portable_binary_archives::size_t const current_container_size = container_size;
		static_assert(traits::is_number_type_convertible_to_bytes_v<detail_portable_binary_archives::size_t>, "read_number() won't work as expected here.");
		read_number(container_size);
		if (current_container_size != container_size)
		{
			t_container.resize(narrow_cast<std::size_t>(container_size, *this));
		}
	}

	detail_portable_binary_archives::container_element_frame frame{ *this };
	for (detail_portable_binary_archives::size_t i = 0; i < container_size; ++i)
	{
		frame.set_index(i);
		t_container.serialize_next_element(*this);
	}
}

template<typename T, typename Traits>
void portable_binary_input_archive::read_string(basic_string<T, Traits>& t_string)
{
	using fixed_size_char = detail_portable_binary_archives::char_fixed_size_type_t<T>;

	detail_portable_binary_archives::size_t string_length = narrow_cast<detail_portable_binary_archives::size_t>(t_string.get_length(), *this);
	if (t_string.include_size())
	{
		detail_portable_binary_archives::size_t const current_string_length = string_length;
		static_assert(traits::is_number_type_convertible_to_bytes_v<detail_portable_binary_archives::size_t>, "read_number() won't work as expected here.");
		read_number(string_length);
		if (current_string_length != string_length)
		{
			t_string.resize(narrow_cast<std::size_t>(string_length, *this));
		}
	}

	std::size_t const buffer_size = static_cast<std::size_t>(string_length) * sizeof(fixed_size_char);
	if constexpr ((sizeof(T) == sizeof(fixed_size_char)) && ((sizeof(T) == 1) || (detail_portable_binary_archives::multibyte_endian == endian::native)))
	{
		// The native char format is the same as the portable one.
		read({ reinterpret_cast<std::byte*>(t_string.get_data()), buffer_size });
	}
	else
	{
		// The native char format doesn't match the portable one, so we use a temporary buffer for the conversion.
		auto const buffer = std::make_unique<std::byte[]>(buffer_size);
		std::byte* buffer_data = buffer.get();
		read({ buffer_data, buffer_size });

		std::byte const* const buffer_data_end = buffer_data + buffer_size;
		T* string_data = t_string.get_data();
		T* const string_data_end = string_data + string_length;
		fixed_size_char value;
		for (; string_data < string_data_end; ++string_data)
		{
			std::byte const* const new_buffer_data = bytes_to_number<detail_portable_binary_archives::multibyte_endian>(value, buffer_data, buffer_data_end);
			if (new_buffer_data == nullptr)
			{
				// Conversion failed.
				const_string_view const char_type_name = type_id::of<T>().to_string();
				if (m_input_stream)
				{
					if (m_input_stream->is_seekable())
					{
						std::size_t const offset = m_input_stream->tell() - buffer_size + (string_data - t_string.get_data());
						throw runtime_error{
							*this,
							"km::serialization::portable_binary_input_archive failed to convert binary data at offset %zu to value of char type '" KM_FMT_STRING_VIEW "'.",
							offset,
							KM_FMTARG_STRING_VIEW(char_type_name)
						};
					}
					else
					{
						throw runtime_error{
							*this,
							"km::serialization::portable_binary_input_archive failed to convert binary data to value of char type '" KM_FMT_STRING_VIEW "'.",
							KM_FMTARG_STRING_VIEW(char_type_name)
						};
					}
				}
				else
				{
					std::size_t const offset = m_input_buffer_offset - buffer_size + (string_data - t_string.get_data());
					throw runtime_error{
						*this,
						"km::serialization::portable_binary_input_archive failed to convert binary data at offset %zu to value of char type '" KM_FMT_STRING_VIEW "'.",
						offset,
						KM_FMTARG_STRING_VIEW(char_type_name)
					};
				}
			}

			buffer_data = new_buffer_data;
			*string_data = static_cast<T>(value);
		}
	}
}

void portable_binary_input_archive::read_blob(blob& t_blob)
{
	// Read the blob as-is.
	detail_portable_binary_archives::size_t blob_size = narrow_cast<detail_portable_binary_archives::size_t>(t_blob.get_size(), *this);
	if (t_blob.include_size())
	{
		detail_portable_binary_archives::size_t const current_blob_size = blob_size;
		static_assert(traits::is_number_type_convertible_to_bytes_v<detail_portable_binary_archives::size_t>, "read_number() won't work as expected here.");
		read_number(blob_size);
		if (current_blob_size != blob_size)
		{
			t_blob.resize(narrow_cast<std::size_t>(blob_size, *this));
		}
	}

	read({ t_blob.get_data(), static_cast<std::size_t>(blob_size) });
}

void portable_binary_input_archive::read_bit_set(bit_set& t_bit_set)
{
	// Serialize as a compact bit set.
	detail_portable_binary_archives::size_t bit_set_size = narrow_cast<detail_portable_binary_archives::size_t>(t_bit_set.get_size(), *this);
	if (t_bit_set.include_size())
	{
		detail_portable_binary_archives::size_t const current_bit_set_size = bit_set_size;
		static_assert(traits::is_number_type_convertible_to_bytes_v<detail_portable_binary_archives::size_t>, "read_number() won't work as expected here.");
		read_number(bit_set_size);
		if (current_bit_set_size != bit_set_size)
		{
			t_bit_set.resize(narrow_cast<std::size_t>(bit_set_size, *this));
		}
	}

	std::size_t const block_size = (static_cast<std::size_t>(bit_set_size) + CHAR_BIT - 1) / CHAR_BIT;
	auto const block = std::make_unique<std::byte[]>(block_size);
	read({ block.get(), block_size });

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
}

void portable_binary_input_archive::_read_stream(span<std::byte> t_read_buffer)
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
				"km::serialization::portable_binary_input_archive attempted to read %zu bytes of data at offset %zu, but managed to read only %zu.",
				data_size,
				offset,
				data_read
			};
		}
		else
		{
			throw runtime_error{
				*this,
				"km::serialization::portable_binary_input_archive attempted to read %zu bytes of data, but managed to read only %zu.",
				data_size,
				data_read
			};
		}
	}
	// Read successful.
}

void portable_binary_input_archive::_read_mmio(span<std::byte> t_read_buffer)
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
			"km::serialization::portable_binary_input_archive attempted to read %zu bytes of data at offset %zu, but managed to read only %zu.",
			data_size,
			offset,
			data_read
		};
	}
	// Read successful.
}

}
