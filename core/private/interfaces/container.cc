//!
//! @file   interfaces/container.cc
//! @author KanjiMachine
//! @brief  Container serialization.
//!

#include "interfaces/container.h"

// C++
#include <cstring>

// km.common
#include <km/constexpr_utils.h>

#include "archive.h"
#include "primitive_types.h"
#include "section.h"

namespace km::serialization
{

namespace detail_container
{
constexpr char size_name[] = "size";
constexpr char item_name_prefix[] = "item";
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
			std::size_t new_size{ size };
			t_archive(new_size, detail_container::size_name);
			if (new_size != size)
			{
				t_container.resize(new_size);
				size = new_size;
			}
		}
		else
		{
			t_archive(size, detail_container::size_name);
		}
	}

	if (size > 0)
	{
		if (t_archive.is_raw())
		{
			// We don't need named sections.
			for (std::size_t i = 0; i < size; ++i)
			{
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
