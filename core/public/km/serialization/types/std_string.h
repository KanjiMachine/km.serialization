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
class archive;
}

namespace km::serialization
{
template<typename T, typename Traits, typename Allocator>
void serialize(archive& t_archive, std::basic_string<T, Traits, Allocator>& t_object);
}

#include "std_string.inl"
