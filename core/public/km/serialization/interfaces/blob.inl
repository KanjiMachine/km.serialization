//!
//! \file   km/serialization/interfaces/blob.inl
//! \author KanjiMachine
//! \brief  Serialization of byte blocks.
//!

#pragma once

#include "blob.h"

namespace km::serialization
{

inline blob::blob(blob_features t_features) noexcept :
	m_features{ t_features }
{
}

inline blob::~blob() noexcept
{
}

inline bool blob::include_size() const noexcept
{
	return m_features.has(blob_feature::include_size);
}

inline std::byte const* blob::get_data() const noexcept
{
	return get_const_data();
}

}
