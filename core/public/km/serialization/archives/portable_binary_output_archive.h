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

//! \brief Flat output serialization archive that serializes data in a compact platform-independent binary format.
//! \details Support for primitive serializable types is restricted to the following:
//! - Fixed-size signed integer types: std::int8_t, std::int16_t, std::int32_t, std::int64_t.
//! - Fixed-size unsigned integer types: std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t.
//! - Floating point types: float (only if IEEE 754 binary32), double (only if IEEE 754 binary64), long double (only if IEEE 754 binary128).
//! - bool.
//! - Char types: char, char8_t (since C++20), char16_t, char32_t.
//! - std::byte.
//! Support for fixed-size integer types is conditional to their availability in the current platform.
//! Support for floating point types is conditional, and it has nothing to do with their availability in the current platform; fixed-size floating point types introduced in C++23 are not (yet) supported.
//! The output binary data has the following properties:
//! - 8-bit bytes; multi-byte values are serialized little-endian.
//! - Signed integral types are serialized using 2's complement notation, without padding bits.
//! - Unsigned integral types are serialized as unsigned binary numbers, without padding bits.
//! - Floating point types are serialized as IEEE 754 binary floating point numbers, without padding bits.
//! - bool is serialized as a single byte with the LSB (least significant bit) set to 0 (false) or 1 (true), and 7 padding bits.
//! - char is serialized as a 8-bit unsigned binary number, regardless of whether the implementation is signed or not; no encoding conversion is performed.
//! - Unicode char types are serialized in the same way as their corresponding fixed-size unsigned integer counterpart (even if the fixed-size integer is not supported); no encoding conversion is performed.
//! - std::byte is serialized as a single byte, as-is.
//! - Containers, strings and blobs are serialized by emitting their size first (as 32-bit unsigned binary number), then their elements in order.
//! - Bitsets are serialized by emitting their size first (like containers), then their bits in a packed format: little-endian at the bit level, 8 bits per byte, with padding bits as needed in order to fill the MSB (most significant byte).
//! \note Remember that fixed-size integer types are typedefs for standard non-fixed-integer types, so these are implicitly supported as well; however, serializing those types without using the fixed-size typedef is highly discouraged due to their serialization behavior being implementation-dependent.
//! \sa portable_binary_input_archive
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
