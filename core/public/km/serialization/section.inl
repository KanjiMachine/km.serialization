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
	m_archive{},
	m_exceptions_count{}
{
	// No section calls for raw archives.
	if (!t_archive.is_raw() && t_key && t_key[0])
	{
		t_archive.enter_section(t_key);
		// Remember that we created a section.
		m_archive = &t_archive;
		// Remember the current uncaught exceptions count, to detect if an exception has been thrown by the serialization code.
		m_exceptions_count = std::uncaught_exceptions();
	}
}

inline section::section(section&& t_other) noexcept :
	m_archive{ km::exchange(t_other.m_archive, nullptr) },
	m_exceptions_count{ km::exchange(t_other.m_exceptions_count, 0) }
{
}

inline section::~section() noexcept(false)
{
	// exit_section() might throw; if the enclosed logic threw an exception, then don't call it to avoid a potential unpleasant program termination.
	// The serialization logic is unrecoverable at this point.
	if (m_archive && (m_exceptions_count == std::uncaught_exceptions()))
	{
		// Close the section we created previously.
		m_archive->exit_section();
	}
}

inline section& section::operator=(section t_other) noexcept
{
	m_archive = km::exchange(t_other.m_archive, nullptr);
	return *this;
}

}
