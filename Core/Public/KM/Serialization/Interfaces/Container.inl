//!
//! @file   KM/Serialization/Interfaces/Container.inl
//! @author KanjiMachine
//! @brief  Container serialization.
//!

#pragma once

#include "Container.h"

namespace km::serialization
{
inline IContainer::IContainer(Features t_features) noexcept :
	m_features{ t_features }
{
}

inline IContainer::~IContainer() noexcept
{
}

inline bool IContainer::IncludeSize() const noexcept
{
	return m_features & EFeature::IncludeSize;
}

inline bool IContainer::IsHeterogeneous() const noexcept
{
	return m_features & EFeature::Heterogeneous;
}

inline bool IContainer::IsKeyBased() const noexcept
{
	return m_features & EFeature::KeyBased;
}
}
