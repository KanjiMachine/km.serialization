//!
//! @file   utils/container_element_frame.cc
//! @author KanjiMachine
//! @brief  Custom frame that provides info about the current container element.
//!

#include "container_element_frame.h"

// km.common
#include <km/format_string.h>

namespace km::serialization::utils
{

container_element_frame::container_element_frame(archive& t_archive) noexcept :
	stack_frame{ t_archive },
	m_index{ 0 }
{
}

void container_element_frame::set_index(std::size_t t_index)
{
	m_index = t_index;
}

void container_element_frame::append_frame_name(std::string& t_path) const
{
	t_path.append(format_string("[%zu]", static_cast<std::size_t>(m_index)));
}

}
