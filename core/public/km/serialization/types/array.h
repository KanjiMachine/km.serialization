//!
//! @file   km/serialization/types/array.h
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for C-style arrays.
//!

#pragma once

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

template<typename T, std::size_t Size>
void serialize(archive& t_archive, T (&t_object)[Size]);

//! @brief Create a decorator object that serializes a C-style array omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! @param t_object The array to serialize without size information.
//! @return An implementation-defined decorator object that must be passed to archive::operator().
template<typename T, std::size_t Size>
auto without_size(T (&t_object)[Size]) noexcept;

}

#include "array.inl"
