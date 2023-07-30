//!
//! @file   km/serialization/archives/portable_binary_output_archive.h
//! @author KanjiMachine
//! @brief  Output serialization archive that serializes data in a portable binary format.
//!

#pragma once

#include "../archive.h"

namespace km::serialization
{
class stream;
}

namespace km::serialization
{

//! @brief Raw output serialization archive that serializes data in a compact binary format.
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
class KM_SERIALIZATION_API portable_binary_output_archive final : public archive
{
public:
	//! @brief Construct a portable binary output archive.
	//! @param t_output_stream The stream where to write the output data.
	portable_binary_output_archive(stream& t_output_stream);

	portable_binary_output_archive(portable_binary_output_archive const&) = delete;
	portable_binary_output_archive(portable_binary_output_archive&&) noexcept;
	~portable_binary_output_archive();

	portable_binary_output_archive& operator=(portable_binary_output_archive const&) = delete;
	portable_binary_output_archive& operator=(portable_binary_output_archive&&) noexcept = delete;

protected:
	// archive
	virtual bool process(void* t_object, type_id t_type_id) override;
	// ~archive

private:
	//! @brief Write an object to the output stream.
	//! @param t_object The object to write.
	template<typename T>
	bool write(T const& t_object);

private:
	stream* m_output_stream;
};

}
