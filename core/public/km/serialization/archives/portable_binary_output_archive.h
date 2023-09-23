//!
//! @file   km/serialization/archives/portable_binary_output_archive.h
//! @author KanjiMachine
//! @brief  Output serialization archive that serializes data in a portable flat binary format.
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

//! @brief Flat output serialization archive that serializes data in a compact binary format.
//! The resulting binary data satisfies the following properties:
//! - Bytes are 8-bit; multi-byte values are serialized as little-endian.
//! - Signed integral types are serialized using 2's complement, without padding bits.
//! - Floating point types are serialized using IEEE 754 binary floating point formats (binary32 for 'float', binary64 for 'double' and binary128 for 'long double'), without padding bits.
//! - bool is serialized as a single byte with the LSB (least significant bit) set to 0 (false) or 1 (true), and 7 padding bits.
//! - Bytes (as std::byte) are serialized as-is.
//! Although the data format itself is portable, it's not enough to achieve true portability; all the involved serialization functions must meet the following requirements when dealing with raw archives:
//! - Serialize only fixed-size integer types (e.g. std::uint32_t).
//! - Floating point types can be serialized; however, their support is conditional; C++23 fixed-size floating point types are not yet supported.
//! - bool can be serialized.
//! - char can be serialized; however, the serialization function must deal with the encoding.
//! - Don't serialize wchar_t.
//! - UTF char types (char8_t since C++20, char16_t, char32_t) can be serialized.
//! - std::byte can be serialized.
//! - Non-primitive-serializable types can be serialized as long as their serialization functions meet these requirements.
//! Some primitive serializable types might not be supported at all (like wchar_t), and some types might be conditionally supported (usually depending on the platform).
//! @see portable_binary_input_archive.
class portable_binary_output_archive final : public archive
{
public:
	//! @brief Construct a portable binary output archive.
	//! @param t_output_stream The stream where to write the output data.
	KM_SERIALIZATION_API explicit portable_binary_output_archive(stream& t_output_stream);

	portable_binary_output_archive(portable_binary_output_archive const&) = delete;
	portable_binary_output_archive(portable_binary_output_archive&&) noexcept = delete;
	KM_SERIALIZATION_API ~portable_binary_output_archive();

	portable_binary_output_archive& operator=(portable_binary_output_archive const&) = delete;
	portable_binary_output_archive& operator=(portable_binary_output_archive&&) noexcept = delete;

protected:
	// archive
	virtual bool process(void* t_object, type_id t_type_id) override;
	// ~archive

private:
	//! @brief Write data.
	//! @param t_data The buffer containing the data to write; its length determines how many bytes to write.
	void write(span<std::byte const> t_data);

	//! @brief Write a number.
	//! @param t_number Data to write.
	//! @return true if the numeric type is supported; false otherwise.
	template<typename T>
	bool write_number(T const& t_number);

	//! @brief Write a bool.
	//! @param t_bool Data to write.
	void write_bool(bool t_bool);

	//! @brief Write a char.
	//! @param t_char Data to write.
	template<typename T>
	void write_char(T const& t_char);

	//! @brief Write a container.
	//! @param t_container Data to write.
	void write_container(container& t_container);

	//! @brief Write a string.
	//! @param t_string Data to write.
	template<typename T, typename Traits>
	void write_string(basic_string<T, Traits> const& t_string);

	//! @brief Write a blob.
	//! @param t_blob Data to write.
	void write_blob(blob const& t_blob);

	//! @brief Write a bit set.
	//! @param t_bit_set Data to write.
	void write_bit_set(bit_set& t_bit_set);

private:
	stream& m_output_stream;
};

}
