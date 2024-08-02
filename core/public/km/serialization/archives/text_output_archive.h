//!
//! \file   km/serialization/archives/text_output_archive.h
//! \author KanjiMachine
//! \brief  Output serialization archive that serializes data to a flat one-line textual format.
//!

#pragma once

// C++
#include <cstddef>
#include <memory>

// km.common
#include <km/span.h>

#include "text_archive_encoding.h"
#include "../archive.h"

namespace km::serialization
{
template<typename T, typename Traits>
class basic_string;
class bit_set;
class blob;
class container;
class stream;
}

namespace km::unicode
{
class code_point;
enum class encoding : unsigned int;
}

namespace km::serialization
{

//! \brief Flat output serialization archive that serializes data in a one-line textual format.
//! \details The text format has the following properties:
//! - Fields are written one after the other, on a single line.
//! - A field's content is never empty.
//! - Fields are separated with ';' (semi-colon).
//! - Numeric types except 'bool' are stored using a text representation.
//! - Boolean values ('bool') are stored as string "true" or "false".
//! - String types are stored as-is (encoding conversion may apply); empty strings are serialized as '*' (asterisk).
//! - Containers are stored as sequence of fields (one per element) enclosed between the special characters '[' and ']'.
//! - Blobs are stored as base64-encoded strings.
//! - Bit sets are stored as bit strings (a sequence of 0s and 1s).
//! - Escape sequences are supported; the escape character is '\'; some ASCII control characters (NUL, LF, CR etc.) are escaped similar to C++ simple escape sequences.
//! - If a field contains a character that has a special meaning (e.g. ';', '*'), then those characters are escaped in order to suppress their special meaning.
//! \sa text_input_archive.
class text_output_archive final : public archive
{
	using _encoding_read_function = std::byte const*(*)(std::byte const*, std::byte const*, unicode::code_point&) noexcept;
	using _encoding_write_function = std::byte*(*)(std::byte*, std::byte*, unicode::code_point, bool&) noexcept;
	using _encoding_size_function = std::size_t(*)(unicode::code_point) noexcept;

public:
	//! \brief Minimum size of the encoding buffer.
	//! \details If a buffer with a size smaller than this value is provided to the archive's constructor, then the buffer will be ignored and an internal one will be allocated.
	static constexpr std::size_t minimum_encoding_buffer_size = 16;

public:
	//! \brief Construct a text output archive.
	//! \param t_encoding The output encoding format.
	//! \param t_output_stream The stream where to write the output data.
	//! \param t_encoding_buffer Optional user-supplied buffer for encoding conversions; if smaller than minimum_encoding_buffer_size, then the archive will allocate the buffer on its own.
	KM_SERIALIZATION_API explicit text_output_archive(text_archive_encoding t_encoding, stream& t_output_stream, span<std::byte> t_encoding_buffer = {});

	text_output_archive(text_output_archive const&) = delete;
	text_output_archive(text_output_archive&&) noexcept = delete;
	KM_SERIALIZATION_API ~text_output_archive();

	//! \brief Get the default size of the encoding buffer.
	//! \details This is the size of the buffer allocated by the archive itself.
	KM_SERIALIZATION_API static std::size_t default_encoding_buffer_size() noexcept;

	text_output_archive& operator=(text_output_archive const&) = delete;
	text_output_archive& operator=(text_output_archive&&) noexcept = delete;

protected:
	// archive
	virtual bool process(void* t_object, type_id t_type_id) override;
	// ~archive

private:
	static char const* _get_encoding_name_by_read_function(_encoding_read_function t_encoding_read) noexcept;
	static char const* _get_encoding_name_by_write_function(_encoding_write_function t_encoding_write) noexcept;
	void _write(span<std::byte const> t_data);
	void _write_raw_char(unicode::code_point t_char);
	void _write_separator();
	template<unicode::encoding InputEncoding>
	void _write_field(span<std::byte const> t_field_content);
	void _write_field(span<std::byte const> t_field_content, _encoding_read_function t_encoding_read);
	template<typename T>
	bool _write_number(T const& t_number);
	template<typename T>
	bool _write_as_number(T const& t_object);
	void _write_bool(bool t_object);
	void _write_container(container& t_object);
	template<typename T, typename Traits>
	void _write_string(basic_string<T, Traits> const& t_object);
	void _write_blob(blob const& t_object);
	void _write_bit_set(bit_set& t_object);

private:
	stream& m_output_stream;
	_encoding_write_function m_encoding_write;
	_encoding_size_function m_encoding_size;
	span<std::byte> m_encoding_buffer;
	std::unique_ptr<std::byte[]> m_own_encoding_buffer;
	bool m_write_separator;
};

}
