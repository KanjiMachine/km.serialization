//!
//! @file   archives/common.h
//! @author KanjiMachine
//! @brief  Implementation details shared by JSON archives.
//!

#pragma once

// RapidJSON
#include <rapidjson/allocators.h>
#include <rapidjson/document.h>

// km.common
#include <km/string_view.h>

namespace km::serialization::detail_json_archives
{

//! @brief Custom stack frame for container elements.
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

//! @brief RapidJSON document type used by the JSON archives.
using rapidjson_document = rapidjson::GenericDocument<rapidjson::UTF8<char>, rapidjson::CrtAllocator, rapidjson::CrtAllocator>;

//! @brief RapidJSON value type used by the JSON archives.
using rapidjson_value = rapidjson::GenericValue<rapidjson::UTF8<char>, rapidjson::CrtAllocator>;

//! @brief Initial stack capacity for RapidJSON documents.
constexpr std::size_t rapidjson_document_initial_stack_capacity = 1024;

//! @brief The prefix used to identify blob data stored as base64-encoded string.
constexpr const_string_view base64_prefix = "base64:"_sv;

//! @brief The prefix used to idenfity bit set data stored as a bit string (a sequence of '0's and '1's representing bit values).
constexpr const_string_view bit_string_prefix = "bitstring:"_sv;

//! @brief Name of the object member that stores an optional's value.
constexpr char optional_value_member_name[] = "value";

}
