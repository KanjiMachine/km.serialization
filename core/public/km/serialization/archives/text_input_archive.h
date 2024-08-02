//!
//! \file   km/serialization/archives/text_input_archive.h
//! \author KanjiMachine
//! \brief  Output serialization archive that deserializes data from a flat one-line textual format.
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

//! \brief Flat input serialization archive that deserializes data from a one-line textual format.
//! \details This class can deserialize data produced by text_output_archive.
//! \sa text_output_archive.
class text_input_archive final : public archive
{
	using _encoding_read_function = std::byte const*(*)(std::byte const*, std::byte const*, unicode::code_point&) noexcept;
	using _encoding_write_function = std::byte* (*)(std::byte*, std::byte*, unicode::code_point, bool&) noexcept;
	using _encoding_size_function = std::size_t(*)(unicode::code_point) noexcept;

public:
	//! \brief Construct a text input archive.
	//! \details The data will be read from a stream using the stream API.
	//! \param t_encoding The input encoding format.
	//! \param t_input_stream The stream from which input data will be read.
	KM_SERIALIZATION_API explicit text_input_archive(text_archive_encoding t_encoding, stream& t_input_stream);

	//! \brief Construct a text input archive.
	//! \details The data will be read from a memory buffer (mmio).
	//! \param t_encoding The input encoding format.
	//! \param t_input_buffer The input buffer from which input data will be read.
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

	static char const* _get_encoding_name_by_read_function(_encoding_read_function t_encoding_read) noexcept;
	static char const* _get_encoding_name_by_write_function(_encoding_write_function t_encoding_write) noexcept;
	template<unicode::encoding InputEncoding>
	void _fill_decoding_buffer(stream& t_input_stream);
	template<unicode::encoding InputEncoding>
	void _resize_decoding_buffer();
	unicode::code_point _read_raw_code_point();
	unicode::code_point _read_code_point();
	template<unicode::encoding OutputEncoding>
	std::size_t _compute_next_string_length();
	std::size_t _compute_next_string_length(_encoding_size_function t_output_encoding_size);
	template<unicode::encoding OutputEncoding>
	std::size_t _read_field(span<std::byte> t_output);
	std::size_t _read_field(span<std::byte> t_output, _encoding_write_function t_output_encoding_write);
	void _parse_separator();
	void _parse_raw_code_point(unicode::code_point t_code_point);
	template<typename T>
	bool _parse_number(T& t_number);
	template<typename T>
	bool _parse_as_number(T& t_object);
	void _parse_bool(bool& t_object);
	void _parse_container(container& t_object);
	template<typename T, typename Traits>
	void _parse_string(basic_string<T, Traits>& t_object);
	void _parse_blob(blob& t_object);
	void _parse_bit_set(bit_set& t_object);
	[[noreturn]] void _throw_incomplete_code_unit(std::size_t t_bytes_read, std::size_t t_code_unit_size);
	[[noreturn]] void _throw_incomplete_code_unit(std::size_t t_bytes_read, std::size_t t_code_unit_size, std::size_t t_offset);
	[[noreturn]] void _throw_incomplete_escape_sequence(std::byte const* t_where);
	[[noreturn]] void _throw_invalid_escape_sequence(std::byte const* t_where, unicode::code_point t_escape_code_point);
	[[noreturn]] void _throw_unexpected_character(std::byte const* t_where, unicode::code_point t_code_point);
	[[noreturn]] void _throw_unexpected_end_of_input(std::byte const* t_where);
	[[noreturn]] void _throw_output_buffer_too_small(std::byte const* t_where);
	[[noreturn]] void _throw_code_point_not_encodable(std::byte const* t_where, unicode::code_point t_code_point, _encoding_write_function t_output_encoding_write);
	[[noreturn]] void _throw_invalid_field_value(std::byte const* t_where, const_string_view t_field_type_name, const_string_view t_reason = {});

private:
	std::byte const* m_decoding_buffer_current;
	std::byte const* m_decoding_buffer_begin;
	std::byte const* m_decoding_buffer_end;
	_encoding_read_function m_encoding_read;
	std::vector<std::byte> m_own_decoding_buffer;
	bool m_parse_separator;
};

}
