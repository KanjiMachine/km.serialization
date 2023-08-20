//!
//! @file   km/serialization/section.inl
//! @author KanjiMachine
//! @brief  Serialization sections.
//!

#pragma once

#include "section.h"

// km.common
#include <km/constexpr_utils.h>

#include "archive.h"

namespace km::serialization
{

inline section::section(archive& t_archive, char const* t_key) :
	stack_frame{ t_archive },
	m_key{},
	m_exceptions_count{}
{
	// No section calls for flat archives.
	if (!t_archive.is_flat() && t_key && t_key[0])
	{
		t_archive.enter_section(t_key);
		// Remember that we created a named section.
		m_key = t_key;
		// Remember the current uncaught exceptions count, to detect if an exception has been thrown by the serialization code.
		m_exceptions_count = std::uncaught_exceptions();
	}
}

inline section::~section() noexcept(false)
{
	// exit_section() might throw; if the enclosed logic threw an exception, then don't call it to avoid a potential unpleasant program termination.
	// The serialization logic is unrecoverable at this point.
	if (m_key && (m_exceptions_count == std::uncaught_exceptions()))
	{
		// Close the section we created previously.
		get_archive().exit_section();
	}
}

inline void section::append_frame_name(std::string& t_path) const
{
	if (m_key)
	{
		t_path.append("/");
		t_path.append(m_key);
	}
}

}
