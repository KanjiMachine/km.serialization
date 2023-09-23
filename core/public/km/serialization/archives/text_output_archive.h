//!
//! @file   km/serialization/archives/text_output_archive.h
//! @author KanjiMachine
//! @brief  Output serialization archive that serializes data to a flat one-line textual format.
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

//! @brief Flat output serialization archive that serializes data in a one-line textual format.
//! The text format has the following properties:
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
//! @see text_input_archive.
class text_output_archive final : public archive
{
	using encoding_read_function = std::byte const*(*)(std::byte const*, std::byte const*, unicode::code_point&);
	using encoding_write_function = std::byte*(*)(std::byte*, std::byte*, unicode::code_point, bool&);
	using encoding_size_function = std::size_t(*)(unicode::code_point);

public:
	//! @brief Minimum size of the encoding buffer.
	//! If a buffer with a size smaller than this value is provided to the archive's constructor, then the buffer will be ignored and an internal one will be allocated.
	static constexpr std::size_t minimum_encoding_buffer_size = 16;

public:
	//! @brief Construct a text output archive.
	//! @param t_encoding The output encoding format.
	//! @param t_output_stream The stream where to write the output data.
	//! @param t_encoding_buffer Optional user-supplied buffer for encoding conversions; if smaller than minimum_encoding_buffer_size, then the archive will allocate the buffer on its own.
	KM_SERIALIZATION_API explicit text_output_archive(text_archive_encoding t_encoding, stream& t_output_stream, span<std::byte> t_encoding_buffer = {});

	text_output_archive(text_output_archive const&) = delete;
	text_output_archive(text_output_archive&&) noexcept = delete;
	KM_SERIALIZATION_API ~text_output_archive();

	//! @brief Get the default size of the encoding buffer.
	//! This is the size of the buffer allocated by the archive itself.
	KM_SERIALIZATION_API static std::size_t default_encoding_buffer_size() noexcept;

	text_output_archive& operator=(text_output_archive const&) = delete;
	text_output_archive& operator=(text_output_archive&&) noexcept = delete;

protected:
	// archive
	virtual bool process(void* t_object, type_id t_type_id) override;
	// ~archive

private:
	//! @brief Write raw data to the output stream.
	//! @param t_data The data to write, encoded in the output format.
	void write(span<std::byte const> t_data);

	//! @brief Write a single character.
	//! The character will be encoded to the destination format. No escaping is performed.
	void write_raw_char(unicode::code_point t_char);

	//! @brief Write the separator character.
	//! The separator won't be written the first time this function is called, since there's no separator before the first field.
	void write_separator();

	//! @brief Write a field.
	//! The field's text content will be encoded to the destination format, and certain characters will be escaped.
	//! @tparam Encoding The encoding of t_field_content.
	//! @param t_field_content The field's text content, as a sequence of bytes; don't use the encoding buffer as source, as this function will overwrite it.
	template<unicode::encoding Encoding>
	void write_field(span<std::byte const> t_field_content);
	void _write_field(span<std::byte const> t_field_content, encoding_read_function t_encoding_read);

	//! @brief Write a number.
	//! @param t_number The value to write.
	//! @return true if the numeric type is supported; false otherwise.
	template<typename T>
	bool write_number(T const& t_number);

	//! @brief Write an object as a number.
	//! @param t_object The object to write.
	//! @return true if the corresponding numeric type is supported; false otherwise.
	template<typename T>
	bool write_as_number(T const& t_object);

	//! @brief Write a boolean.
	//! @param t_object The boolean to write.
	void write_bool(bool t_object);

	//! @brief Write a container.
	//! @param t_object The container to write.
	void write_container(container& t_object);

	//! @brief Write a string.
	//! @param t_object The string to write.
	template<typename T, typename Traits>
	void write_string(basic_string<T, Traits> const& t_object);

	//! @brief Write a blob.
	//! @param t_object The blob to write.
	void write_blob(blob const& t_object);

	//! @brief Write a bit set.
	//! @param t_object The bit set to write.
	void write_bit_set(bit_set& t_object);

	//! @brief Get the encoding's name from its read function.
	//! @param t_encoding_read The encoding read function.
	//! @return The encoding's name.
	static char const* get_encoding_name_by_read_function(encoding_read_function t_encoding_read) noexcept;

	//! @brief Get the encoding's name from its write function.
	//! @param t_encoding_write The encoding write function.
	//! @return The encoding's name.
	static char const* get_encoding_name_by_write_function(encoding_write_function t_encoding_write) noexcept;

private:
	stream& m_output_stream;
	encoding_write_function m_encoding_write;
	encoding_size_function m_encoding_size;
	span<std::byte> m_encoding_buffer;
	std::unique_ptr<std::byte[]> m_own_encoding_buffer;
	bool m_write_separator;
};

}
