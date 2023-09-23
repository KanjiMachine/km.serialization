//!
//! @file   km/serialization/archives/text_input_archive.h
//! @author KanjiMachine
//! @brief  Output serialization archive that deserializes data from a flat one-line textual format.
//!

// C++
#include <cstddef>
#include <vector>

// km.common
#include <km/span.h>

#include "text_archive_encoding.h"
#include "../archive.h"

namespace km::serialization
{
class stream;
class bit_set;
class blob;
template<typename T, typename Traits>
class basic_string;
class container;
}

namespace km::unicode
{
class code_point;
enum class encoding : unsigned int;
}

namespace km::serialization
{

//! @brief Flat input serialization archive that deserializes data from a one-line textual format.
//! This class can deserialize data produced by text_output_archive.
//! @see text_output_archive.
class text_input_archive final : public archive
{
	using encoding_read_function = std::byte const*(*)(std::byte const*, std::byte const*, unicode::code_point&);
	using encoding_write_function = std::byte* (*)(std::byte*, std::byte*, unicode::code_point, bool&);
	using encoding_size_function = std::size_t(*)(unicode::code_point);

public:
	//! @brief Construct a text input archive.
	//! The data will be read from a stream using the stream API.
	//! @param t_encoding The input encoding format.
	//! @param t_input_stream The stream from which input data will be read.
	KM_SERIALIZATION_API explicit text_input_archive(text_archive_encoding t_encoding, stream& t_input_stream);

	//! @brief Construct a text input archive.
	//! The data will be read from a memory buffer (mmio).
	//! @param t_encoding The input encoding format.
	//! @param t_input_buffer The input buffer from which input data will be read.
	KM_SERIALIZATION_API explicit text_input_archive(text_archive_encoding t_encoding, span<std::byte const> t_input_buffer);

	text_input_archive(text_input_archive const&) = delete;
	text_input_archive(text_input_archive&&) noexcept = delete;
	KM_SERIALIZATION_API ~text_input_archive();

	text_input_archive& operator=(text_input_archive const&) = delete;
	text_input_archive& operator=(text_input_archive&&) noexcept = delete;

protected:
	// archive
	virtual bool process(void* t_object, type_id t_type_id) override;
	// ~archive

private:
	text_input_archive(text_archive_encoding t_encoding);

	//! @brief Read a character from the decoding buffer.
	//! If an escape sequence is found, then it will be interpreted and the corresponding character is returned.
	//! If the end of the current field is reached (e.g. separator), then an invalid code point is returned.
	//! If an unexpected special character is found, then serialization fails.
	//! @return The code point read, according to the rules described above.
	unicode::code_point read_char();

	//! @brief Read a character from the decoding buffer.
	//! The character is returned as-is, without any special handling.
	//! \return The code point that has been read on success; an invalid code point otherwise.
	unicode::code_point read_raw_char();

	//! @brief Read the separator character.
	//! The separator won't be read the first time this function is called, since there's no separator before the first field.
	void read_separator();

	//! @brief Read a special character.
	//! If the character doesn't match the expected one, then serialization fails.
	//! @param t_code_point The expected code point.
	void read_special_char(unicode::code_point t_code_point);

	//! @brief Read a field.
	//! The field's text content will be converted from the source encoding to the buffer's encoding, handling escape sequences.
	//! @tparam Encoding The encoding of t_field_content.
	//! @param t_field_content Buffer to fill with the the field's value as text; it must be big enough to contain the field's value encoded in Encoding.
	//! @return The length of the valid portion of t_field_content.
	template<unicode::encoding Encoding>
	std::size_t read_field(span<std::byte> t_field_content);
	std::size_t _read_field(span<std::byte> t_field_content, encoding_write_function t_encoding_write);

	//! @brief Compute the length of a field in code units of the target encoding.
	//! @return The amount of code units required to store the field's content in the target encoding.
	template<unicode::encoding Encoding>
	std::size_t compute_field_length();
	std::size_t _compute_field_length(encoding_size_function t_encoding_size);

	//! @brief Read a number.
	//! @param t_number Output parameter to fill with the number read.
	//! @return true if the numeric type is supported; false otherwise.
	template<typename T>
	bool read_number(T& t_number);

	//! @brief Read an object as a number.
	//! @param t_object The object to read.
	//! @return true if the corresponding numeric type is supported; false otherwise.
	template<typename T>
	bool read_as_number(T& t_object);

	//! @brief Read a boolean.
	//! @param t_object The boolean to read.
	void read_bool(bool& t_object);

	//! @brief Read a container.
	//! @param t_object The container to read.
	void read_container(container& t_object);

	//! @brief Read a string.
	//! @param t_object Output parameter to fill with the string read.
	template<typename T, typename Traits>
	void read_string(basic_string<T, Traits>& t_object);

	//! @brief Read a blob.
	//! @param t_object The blob to read.
	void read_blob(blob& t_object);

	//! @brief Read a bit set.
	//! @param t_object The bit set to read.
	void read_bit_set(bit_set& t_object);

	//! @brief Get the encoding's name from its read function.
	//! @param t_encoding_read The encoding read function.
	//! @return The encoding's name.
	static char const* get_encoding_name_by_read_function(encoding_read_function t_encoding_read) noexcept;

	//! @brief Get the encoding's name from its write function.
	//! @param t_encoding_write The encoding write function.
	//! @return The encoding's name.
	static char const* get_encoding_name_by_write_function(encoding_write_function t_encoding_write) noexcept;

private:
	std::byte const* m_decoding_buffer_current;
	std::byte const* m_decoding_buffer_begin;
	std::byte const* m_decoding_buffer_end;
	encoding_read_function m_encoding_read;
	std::vector<std::byte> m_own_decoding_buffer;
	bool m_inside_container;
};

}
