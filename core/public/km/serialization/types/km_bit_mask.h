//!
//! @file   km/serialization/types/km_bit_mask.h
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::BitMask.
//!

#pragma once

// KM.Common
#include <KM/BitMask.h>

namespace km::serialization
{
struct IArchive;
}

namespace km::serialization
{
template<typename TEnum>
void save(IArchive& t_archive, BitMask<TEnum> const& t_object);

template<typename TEnum>
void restore(IArchive& t_archive, BitMask<TEnum>& t_object);
}

#include "km_bit_mask.inl"
