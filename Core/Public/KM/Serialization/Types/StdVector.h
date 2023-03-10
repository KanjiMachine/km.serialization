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

//! @brief Create a decorator object that serializes an std::vector omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! Objects serialized this way are responsible of restoring the size on their own before the object is input serialized.
//! @param t_object The vector to serialize without size information.
//! @return An implementation-defined decorator object that must be passed to IArchive::operator().
template<typename TElement, typename TAllocator>
auto omitSize(std::vector<TElement, TAllocator>& t_object);

//! @brief Create a decorator object that serializes a const std::vector omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! @param t_object The vector to serialize without size information.
//! @return An implementation-defined decorator object that must be passed to IArchive::operator().
template<typename TElement, typename TAllocator>
auto omitSize(std::vector<TElement, TAllocator> const& t_object);

//! @brief Create a decorator object that serializes a temporary std::vector omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! Objects serialized this way are responsible of restoring the size on their own before the object is input serialized.
//! @param t_object The vector to serialize without size information.
//! @return An implementation-defined decorator object that must be passed to IArchive::operator().
template<typename TElement, typename TAllocator>
auto omitSize(std::vector<TElement, TAllocator>&& t_object);
}

#include "StdVector.inl"
