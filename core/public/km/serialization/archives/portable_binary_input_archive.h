//!
//! @file   km/serialization/archives/portable_binary_input_archive.h
//! @author KanjiMachine
//! @brief  Input serialization archive that deserializes data encoded in a portable flat binary format.
//!

#pragma once

// C++
#include <cstddef>

// km.common
#include <km/span.h>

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

namespace km::serialization
{

//! @brief Flat input serialization archive that deserializes data encoded in a compact binary format.
//! This class can deserialize data produced by portable_binary_output_archive.
//! The same requirements and guidelines specified for portable_binary_output_archive apply to this archive as well.
//! Like with portable_binary_output_archive, some primitive serializable types might not be supported at all (like wchar_t), and some types might be conditionally supported (usually depending on the platform).
//! @see portable_binary_output_archive.
class portable_binary_input_archive final : public archive
{
	using read_function = void(portable_binary_input_archive::*)(span<std::byte>);

public:
	//! @brief Construct a portable binary input archive.
	//! The data will be read from a stream using the stream API.
	//! @param t_input_stream The stream from which input data will be read.
	KM_SERIALIZATION_API explicit portable_binary_input_archive(stream& t_input_stream);

	//! @brief Construct a portable binary input archive.
	//! The data will be read from a memory buffer (mmio).
	//! @param t_input_buffer The input buffer from which input data will be read.
	KM_SERIALIZATION_API explicit portable_binary_input_archive(span<std::byte const> t_input_buffer);

	portable_binary_input_archive(portable_binary_input_archive const&) = delete;
	portable_binary_input_archive(portable_binary_input_archive&&) noexcept = delete;
	KM_SERIALIZATION_API ~portable_binary_input_archive();

	portable_binary_input_archive& operator=(portable_binary_input_archive const&) = delete;
	portable_binary_input_archive& operator=(portable_binary_input_archive&&) noexcept = delete;

protected:
	// archive
	virtual bool process(void* t_object, type_id t_type_id) override;
	// ~archive

private:
	//! @brief Read data.
	//! @param t_data The buffer to fill with data; its length determines how many bytes to read.
	void read(span<std::byte> t_data);

	//! @brief Read a number.
	//! @param t_number Output parameter to fill.
	//! @return true if the operation is supported for the number's type; false otherwise.
	template<typename T>
	bool read_number(T& t_number);

	//! @brief Read a bool.
	//! @param t_bool Output parameter to fill.
	void read_bool(bool& t_bool);

	//! @brief Read a char.
	//! @param t_char Output parameter to fill.
	template<typename T>
	void read_char(T& t_char);

	//! @brief Read a container.
	//! @param t_container Output parameter to fill.
	void read_container(container& t_container);

	//! @brief Read a string.
	//! @param t_string Output parameter to fill.
	template<typename T, typename Traits>
	void read_string(basic_string<T, Traits>& t_string);

	//! @brief Read a blob.
	//! @param t_blob Output parameter to fill.
	void read_blob(blob& t_blob);

	//! @brief Read a bit set.
	//! @param t_bit_set Output parameter to fill.
	void read_bit_set(bit_set& t_bit_set);

	//! @brief Read data from the stream.
	//! @param t_read_buffer The buffer to fill with data; its length determines how many bytes to read.
	void _read_stream(span<std::byte> t_read_buffer);

	//! @brief Read data from the memory buffer.
	//! @param t_read_buffer The buffer to fill with data; its length determines how many bytes to read.
	void _read_mmio(span<std::byte> t_read_buffer);

private:
	stream* m_input_stream;
	span<std::byte const> m_input_buffer;
	std::size_t m_input_buffer_offset;
	read_function m_read_function;
};

}
