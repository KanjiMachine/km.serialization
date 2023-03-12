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
	m_pArchive{}
{
	// No section calls for raw archives.
	if (!t_archive.IsRaw() && t_szKey && t_szKey[0])
	{
		t_archive.EnterSection(t_szKey);
		// Remember that we created a section.
		m_pArchive = &t_archive;
	}
}

inline Section::Section(Section&& t_other) noexcept :
	m_pArchive{ km::exchange(t_other.m_pArchive, nullptr) }
{
}

inline Section::~Section()
{
	if (m_pArchive)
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
