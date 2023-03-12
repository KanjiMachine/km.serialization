//!
//! @file   KM/Serialization/Interfaces/Container.inl
//! @author KanjiMachine
//! @brief  Container serialization.
//!

#pragma once

#include "Container.h"

namespace km::serialization
{
inline IContainer::~IContainer() noexcept
{
}

inline IContainer::IContainer(bool t_includeSize) noexcept :
	m_includeSize{ t_includeSize }
{
}

inline bool IContainer::IncludeSize() const noexcept
{
	return m_includeSize;
}
}
