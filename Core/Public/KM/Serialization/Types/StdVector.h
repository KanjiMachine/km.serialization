//!
//! @file   KM/Serialization/Types/StdVector.h
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::vector.
//!

#pragma once

// C++
#include <vector>

namespace km::serialization
{
struct IArchive;
}

namespace km::serialization
{
//! @brief Serialize an std::vector through an archive.
//! Only with input archives, if the vector's element type T is not default constructible, then a context object of type Factory<T> is required;
//! the factory context is accessed in exclusive mode.
//! @param t_archive The archive to serialize through.
//! @param t_object The vector to serialize.
//! @return true on success; false otherwise.
template<typename TElement, typename TAllocator>
bool serialize(IArchive& t_archive, std::vector<TElement, TAllocator>& t_object);
}

#include "StdVector.inl"
