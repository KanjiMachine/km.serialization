//!
//! @file   KM/Serialization/Types/Array.h
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for C-style arrays.
//!

#pragma once

namespace km::serialization
{
struct IArchive;
}

namespace km::serialization
{
//! @brief Serialize a C-style array through an archive.
//! @param t_archive The archive to serialize through.
//! @param t_object The array to serialize.
//! @return true on success; false otherwise.
template<typename TElement, std::size_t KSize>
bool serialize(IArchive& t_archive, TElement (&t_object)[KSize]);

//! @brief Create a decorator object that serializes a C-style array omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! @param t_object The array to serialize without size information.
//! @return An implementation-defined decorator object that must be passed to IArchive::operator().
template<typename TElement, std::size_t KSize>
auto omitSize(TElement(&t_object)[KSize]);
}

#include "Array.inl"
