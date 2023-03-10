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
	bool const hasValidKey = t_szKey && t_szKey[0];
	if (hasValidKey && t_archive.TryEnterSection(t_szKey))
	{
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
		m_pArchive->TryExitSection();
	}
}

bool Section::IsCreated() const noexcept
{
	return m_pArchive != nullptr;
}

Section& Section::operator=(Section t_other) noexcept
{
	m_pArchive = km::exchange(t_other.m_pArchive, nullptr);
	return *this;
}
}
