//!
//! @file   km/serialization/types/std_string.h
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::basic_string.
//!

#pragma once

// C++
#include <string>

namespace km::serialization
{
struct IArchive;
}

namespace km::serialization
{
template<typename TChar, typename TCharTraits, typename TAllocator>
void serialize(IArchive& t_archive, std::basic_string<TChar, TCharTraits, TAllocator>& t_object);
}

#include "std_string.inl"
