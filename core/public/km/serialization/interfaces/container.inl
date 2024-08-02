//!
//! \file   km/serialization/interfaces/container.inl
//! \author KanjiMachine
//! \brief  Container serialization.
//!

#pragma once

#include "container.h"

namespace km::serialization
{

inline container::container(container_features t_features) noexcept :
	m_features{ t_features }
{
}

inline container::~container() noexcept
{
}

inline bool container::include_size() const noexcept
{
	return m_features.has(container_feature::include_size);
}

inline bool container::is_heterogeneous() const noexcept
{
	return m_features.has(container_feature::heterogeneous);
}

inline bool container::is_key_based() const noexcept
{
	return m_features.has(container_feature::key_based);
}

}
