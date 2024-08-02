//!
//! \file   archives/common.h
//! \author KanjiMachine
//! \brief  Implementation details shared by JSON archives.
//!

#pragma once

// RapidJSON
#include <rapidjson/allocators.h>
#include <rapidjson/document.h>

// km.common
#include <km/string_view.h>
#include <km/traits.h>
#include <km/unicode.h>

// km.serialization
#include <km/serialization/stack_frame.h>

namespace km::serialization::detail_json_archives
{

template<typename CharType>
struct char_type_to_encoding {};

template<>
struct char_type_to_encoding<char> : std::integral_constant<unicode::encoding, unicode::encoding::utf8> {};

template<>
struct char_type_to_encoding<wchar_t> : std::integral_constant<unicode::encoding, (sizeof(wchar_t) == 2) ? unicode::encoding::ucs2 : unicode::encoding::ucs4> {};

#if KM_HAS_CHAR8
template<>
struct char_type_to_encoding<char8_t> : std::integral_constant<unicode::encoding, unicode::encoding::utf8> {};
#endif

template<>
struct char_type_to_encoding<char16_t> : std::integral_constant<unicode::encoding, unicode::encoding::utf16> {};

template<>
struct char_type_to_encoding<char32_t> : std::integral_constant<unicode::encoding, unicode::encoding::utf32> {};

template<typename CharType>
static constexpr unicode::encoding char_type_to_encoding_v = char_type_to_encoding<CharType>::value;

//! \brief Custom stack frame for container elements.
class container_element_frame : public stack_frame
{
public:
	container_element_frame(archive& t_archive) noexcept :
		stack_frame{ t_archive },
		m_index{}
	{
	}

	void set_index(std::size_t t_index)
	{
		m_index = t_index;
	}

protected:
	// stack_frame
	virtual void append_frame_name(std::string& t_path) const override
	{
		t_path.append(format_string("[%zu]", m_index));
	}
	// ~stack_frame

private:
	std::size_t m_index;
};

//! \brief RapidJSON document type used by the JSON archives.
using rapidjson_document = rapidjson::GenericDocument<rapidjson::UTF8<char>, rapidjson::CrtAllocator, rapidjson::CrtAllocator>;

//! \brief RapidJSON value type used by the JSON archives.
using rapidjson_value = rapidjson::GenericValue<rapidjson::UTF8<char>, rapidjson::CrtAllocator>;

//! \brief Initial stack capacity for RapidJSON documents.
constexpr std::size_t rapidjson_document_initial_stack_capacity = 1024;

//! \brief The prefix used to identify blob data stored as base64-encoded string.
constexpr const_string_view base64_prefix = "base64:"_sv;

//! \brief The prefix used to idenfity bit set data stored as a bit string (a sequence of '0's and '1's representing bit values).
constexpr const_string_view bit_string_prefix = "bitstring:"_sv;

//! \brief Name of the object member that stores an optional's value.
constexpr char optional_value_member_name[] = "value";

}
