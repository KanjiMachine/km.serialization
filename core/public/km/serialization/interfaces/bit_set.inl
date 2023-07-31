//!
//! @file   km/serialization/interfaces/bit_set.inl
//! @author KanjiMachine
//! @brief  Serialization of a collection of bits.
//!

#pragma once

#include "bit_set.h"

namespace km::serialization
{

inline bit_set::bit_set(bit_set_features t_features) noexcept :
	m_features{ t_features }
{
}

inline bit_set::~bit_set() noexcept
{
}

inline bool bit_set::include_size() const noexcept
{
	return m_features.has(bit_set_feature::include_size);
}

}
