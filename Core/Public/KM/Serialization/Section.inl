//!
//! @file   KM/Serialization/IArchive.inl
//! @author KanjiMachine
//! @brief  Serialization archive interface.
//!

#pragma once

#include "Section.h"

#include "Archive.h"

// KM.Common
#include <KM/ConstexprUtils.h>

namespace km::serialization
{
inline Section::Section(IArchive& t_archive, char const* t_szKey) :
	m_pArchive{},
	m_exceptionsCount{}
{
	// No section calls for raw archives.
	if (!t_archive.IsRaw() && t_szKey && t_szKey[0])
	{
		t_archive.EnterSection(t_szKey);
		// Remember that we created a section.
		m_pArchive = &t_archive;
		// Remember the current uncaught exceptions count, to detect if an exception has been thrown by the serialization code.
		m_exceptionsCount = std::uncaught_exceptions();
	}
}

inline Section::Section(Section&& t_other) noexcept :
	m_pArchive{ km::exchange(t_other.m_pArchive, nullptr) },
	m_exceptionsCount{ km::exchange(t_other.m_exceptionsCount, 0) }
{
}

inline Section::~Section() noexcept(false)
{
	// ExitSection() might throw; if the enclosed logic threw an exception, then don't call it to avoid a potential unpleasant program termination.
	// The serialization logic is unrecoverable at this point.
	if (m_pArchive && (m_exceptionsCount == std::uncaught_exceptions()))
	{
		// Close the section we created previously.
		m_pArchive->ExitSection();
	}
}

inline Section& Section::operator=(Section t_other) noexcept
{
	m_pArchive = km::exchange(t_other.m_pArchive, nullptr);
	return *this;
}
}
