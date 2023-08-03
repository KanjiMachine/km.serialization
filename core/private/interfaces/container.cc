//!
//! @file   interfaces/container.cc
//! @author KanjiMachine
//! @brief  Container serialization.
//!

#include "interfaces/container.h"

// C++
#include <cstring>
#include <cstdint>

// km.common
#include <km/constexpr_utils.h>
#include <km/format_string.h>
#include <km/platform.h>

#include "archive.h"
#include "narrow_cast.h"
#include "primitive_types.h"
#include "section.h"
#include "stack_frame.h"

#if !KM_HAS_UINT32
#error "Default serialization of km::serialization::container requires 32-bit fixed-width integer type, but the target platform doesn't define it."
#endif

namespace km::serialization
{

namespace detail_container
{

//! @brief Custom stack frame for container elements used for raw serialization.
class element_frame : public stack_frame
{
public:
	element_frame(archive& t_archive) noexcept :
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

//! @brief Fixed-width integer type used for serializing the container's size.
//! std::size_t could have a different bit size in different platforms, so it's not good for raw (binary) serialization.
//! Container sizes usually fit a 32-bit integer, so we use std::uint32_t.
using size_t = std::uint32_t;

//! @brief The key used when serializing the container's size.
constexpr char size_name[] = "size";

//! @brief Prefix of keys used when serializing the container's elements.
constexpr char item_name_prefix[] = "item_";

}

void serialize(archive& t_archive, container& t_container)
{
	// If we don't serialize the container's size, then on restore we assume that the container has the correct size already.
	std::size_t size = t_container.get_size();
	if (t_container.include_size())
	{
		if (t_archive.is_input())
		{
			// Restore the size and resize the container if necessary.
			auto serialized_size = narrow_cast<detail_container::size_t>(size, t_archive);
			t_archive(serialized_size, detail_container::size_name);
			auto const new_size = narrow_cast<std::size_t>(serialized_size, t_archive);
			if (new_size != size)
			{
				t_container.resize(new_size);
				size = new_size;
			}
		}
		else
		{
			t_archive(narrow_cast<detail_container::size_t>(size, t_archive), detail_container::size_name);
		}
	}

	if (size > 0)
	{
		if (t_archive.is_raw())
		{
			// We don't need named sections, but we can still provide nice info.
			detail_container::element_frame current_element_frame{ t_archive };
			for (std::size_t i = 0; i < size; ++i)
			{
				current_element_frame.set_index(i);
				t_container.serialize_next_element(t_archive);
			}
		}
		else
		{
			// Generate unique section names.
			// The element's name is built by concatenating a fixed prefix with the item's number, starting from 1.
			constexpr std::size_t prefix_length = strlen(detail_container::item_name_prefix);
			char element_name_buffer[prefix_length + std::numeric_limits<std::size_t>::digits10 + 2];
			constexpr std::size_t suffix_length = array_size(element_name_buffer) - prefix_length;
			std::strncpy(element_name_buffer, detail_container::item_name_prefix, prefix_length);
			for (std::size_t i = 0; i < size;)
			{
				// Enclose each element inside a section, each with a different name.
				std::snprintf(element_name_buffer + prefix_length, suffix_length, "%zu", ++i);
				section const element_section{ t_archive, element_name_buffer };
				t_container.serialize_next_element(t_archive);
			}
		}
	}
}

}
