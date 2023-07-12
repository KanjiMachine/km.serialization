//!
//! @file   km/serialization/types/km_bit_mask.h
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::bit_mask.
//!

#pragma once

// km.common
#include <km/bit_mask.h>

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

template<typename T>
void save(archive& t_archive, bit_mask<T> const& t_object);

template<typename T>
void restore(archive& t_archive, bit_mask<T>& t_object);

}

#include "km_bit_mask.inl"
