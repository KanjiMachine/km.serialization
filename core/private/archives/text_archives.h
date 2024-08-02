//!
//! \file   archives/text_archives.h
//! \author KanjiMachine
//! \brief  Implementation details shared by text archives implementations.
//!

#pragma once

// C++
#include <cstddef>
#include <cwchar>
#include <type_traits>

// km.common
#include <km/platform.h>
#include <km/span.h>
#include <km/string_view.h>
#include <km/traits.h>
#include <km/unicode.h>

#if CHAR_BIT != 8
#error "Text archives assume 8-bit bytes."
#endif

#if !KM_HAS_UINT8 || !KM_HAS_UINT16 || !KM_HAS_UINT32
#error "Text archives require 8-bit, 16-bit and 32-bit fixed-width integer types, but the target platform doesn't define all of them."
#endif

namespace km::serialization::detail_text_archives
{

//! \brief Code point of the separator character (semicolon).
constexpr unicode::code_point separator_code_point = 0x003B_uc;

//! \brief Code point of the container open character (open square bracket).
constexpr unicode::code_point container_open_code_point = 0x005B_uc;

//! \brief Code point of the container close character (close square bracket).
constexpr unicode::code_point container_close_code_point = 0x005D_uc;

//! \brief Code point of the container element separator character (vertical line).
constexpr unicode::code_point container_element_separator_code_point = 0x007C_uc;

//! \brief Code point of the special character that identifies an empty string (asterisk).
constexpr unicode::code_point empty_string_code_point = 0x002A_uc;

//! \brief Code point of the escape character (backslash).
constexpr unicode::code_point escape_code_point = 0x005C_uc;

//! \brief The last code point supported by the ASCII encoding.
//! \details All the code points from 0 up to this value represent ASCII characters.
//! ASCII escape tables must contain one entry per ASCII character.
constexpr unicode::code_point last_ascii_code_point = 0x007F_uc;

//! \brief The boolean value 'true', as string.
//! \details This string is actually encoded in UTF-8, but it must be ASCII-compatible.
constexpr const_u8string_view string_true_ascii = u8"true"_sv;

//! \brief The boolean value 'false', as string.
//! \details This string is actually encoded in UTF-8, but it must be ASCII-compatible.
constexpr const_u8string_view string_false_ascii = u8"false"_sv;

//! \brief Field value prefix used to identify blob data stored in the form of a base64-encoded string.
//! \details This string is actually encoded in UTF-8, but it must be ASCII-compatible.
constexpr const_u8string_view base64_prefix_ascii = u8"base64:"_sv;

//! \brief Field value prefix used to identify bit set data stored in the form of a bit string (a sequence of '0's and '1's representing bit values).
//! \details This string is actually encoded in UTF-8, but it must be ASCII-compatible.
constexpr const_u8string_view bit_string_prefix_ascii = u8"bitstring:"_sv;

//! \brief Helper free function that computes the length in bytes of a code point using a specific encoding.
//! \tparam Encoding The encoding to use.
//! \param t_code_point The code point.
//! \return The length in bytes of t_code_point when encoded with Encoding.
template<unicode::encoding Encoding>
std::size_t count_bytes(unicode::code_point t_code_point) noexcept
{
	return t_code_point.get_length_in_bytes<Encoding>();
}

//! \brief Helper free function that computes the length in code units of a code point using a specific encoding.
//! \tparam Encoding The encoding to use.
//! \param t_code_point The code point.
//! \return The length in code units of t_code_point when encoded with Encoding.
template<unicode::encoding Encoding>
std::size_t count_code_units(unicode::code_point t_code_point) noexcept
{
	return t_code_point.get_length_in_code_units<Encoding>();
}

namespace traits
{

using namespace ::km::traits;

//! \brief Trait class that maps an encoding to its name.
//! \details The name is usually embedded in error messages.
//! \tparam Encoding The encoding.
template<unicode::encoding Encoding>
struct encoding_name {};

template<>
struct encoding_name<unicode::encoding::ascii>
{
	static constexpr char value[] = "ASCII";
};

template<>
struct encoding_name<unicode::encoding::utf8>
{
	static constexpr char value[] = "UTF-8";
};

template<>
struct encoding_name<unicode::encoding::utf16>
{
	static constexpr char value[] = "UTF-16";
};

template<>
struct encoding_name<unicode::encoding::utf16le>
{
	static constexpr char value[] = "UTF-16LE";
};

template<>
struct encoding_name<unicode::encoding::utf16be>
{
	static constexpr char value[] = "UTF-16BE";
};

template<>
struct encoding_name<unicode::encoding::utf32>
{
	static constexpr char value[] = "UTF-32";
};

template<>
struct encoding_name<unicode::encoding::utf32le>
{
	static constexpr char value[] = "UTF-32LE";
};

template<>
struct encoding_name<unicode::encoding::utf32be>
{
	static constexpr char value[] = "UTF-32BE";
};

template<>
struct encoding_name<unicode::encoding::ucs2>
{
	static constexpr char value[] = "UCS-2";
};

//! \brief String used when the encoding is not recognized.
constexpr char unknown_encoding_name[] = "<unknown>";

//! \brief Compile-time constant equal to the encoding's name.
//! \details The name is usually embedded in error messages.
//! \tparam Encoding The encoding.
template<unicode::encoding Encoding>
constexpr char const* encoding_name_v = encoding_name<Encoding>::value;

//! \brief Trait class that maps a char type to the encoding assumed for strings of such type.
//! \tparam T The char type.
template<typename T>
struct char_encoding {};

template<>
struct char_encoding<char> : std::integral_constant<
	unicode::encoding,
	unicode::encoding::utf8
> {};
static_assert(
	unicode::code_unit_size<char_encoding<char>::value>() == sizeof(char),
	"Text archives assume that 'char' has the same size as an UTF-8 code unit.");

template<>
struct char_encoding<wchar_t> : std::integral_constant<
	unicode::encoding,
	((sizeof(wchar_t)* CHAR_BIT) == 32) ? unicode::encoding::utf32 : unicode::encoding::ucs2
> {};
static_assert(
	unicode::code_unit_size<char_encoding<wchar_t>::value>() == sizeof(wchar_t),
	"Text archives assume that 'wchar_t' has the same size as a wide code unit (either UTF-32 or UCS-2, depending on the size of wchar_t).");
static_assert(
	((sizeof(wchar_t)* CHAR_BIT) == 32) || ((sizeof(wchar_t) * CHAR_BIT) == 16),
	"Text archives assume that 'wchar_t' is either 32-bit or 16-bit wide.");

#if KM_HAS_CHAR8
template<>
struct char_encoding<char8_t> : std::integral_constant<
	unicode::encoding,
	unicode::encoding::utf8
> {};
static_assert(
	unicode::code_unit_size<char_encoding<char8_t>::value>() == sizeof(char8_t),
	"Text archives assume that 'char8_t' has the same size as an UTF-8 code unit.");
#endif

template<>
struct char_encoding<char16_t> : std::integral_constant<
	unicode::encoding,
	unicode::encoding::utf16
> {};
static_assert(
	unicode::code_unit_size<char_encoding<char16_t>::value>() == sizeof(char16_t),
	"Text archives assume that 'char16_t' has the same size as an UTF-16 code unit.");

template<>
struct char_encoding<char32_t> : std::integral_constant<
	unicode::encoding,
	unicode::encoding::utf32
> {};
static_assert(
	unicode::code_unit_size<char_encoding<char32_t>::value>() == sizeof(char32_t),
	"Text archives assume that 'char32_t' has the same size as an UTF-32 code unit.");

//! \brief Compile-time constant equal to the encoding assumed for strings of a specific char type.
//! \tparam T The char type.
template<typename T>
constexpr unicode::encoding char_encoding_v = char_encoding<T>::value;

//! \brief Trait class that maps a type that must be parsed as number to its corresponding numeric type.
//! \tparam T The type.
template<typename T>
struct parse_as_number_type {};

template<>
struct parse_as_number_type<char> : type_identity<unsigned char> {};

template<>
struct parse_as_number_type<wchar_t> : type_identity<std::wint_t> {};

#if KM_HAS_CHAR8
template<>
struct parse_as_number_type<char8_t> : type_identity<std::uint8_t> {};
#endif

template<>
struct parse_as_number_type<char16_t> : type_identity<std::uint16_t> {};

template<>
struct parse_as_number_type<char32_t> : type_identity<std::uint32_t> {};

template<>
struct parse_as_number_type<std::byte> : type_identity<unsigned char> {};

//! \brief Typedef corresponding to the numeric type used for a specific type that must be parsed as number.
//! \tparam T The type.
template<typename T>
using parse_as_number_type_t = typename parse_as_number_type<T>::type;

}

}
