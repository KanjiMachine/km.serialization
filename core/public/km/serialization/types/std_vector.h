//!
//! @file   km/serialization/types/std_vector.h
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
template<typename TElement, typename TAllocator>
void serialize(IArchive& t_archive, std::vector<TElement, TAllocator>& t_object);

//! @brief Create a decorator object that serializes an std::vector omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! It's not required to resize the container beforehand when restoring; the expected size must be provided explicitly, and the serialization logic will take care of resizing when necessary.
//! @param t_object The vector to serialize without size information.
//! @param t_size The expected size of the vector.
//! @return An implementation-defined decorator object that must be passed to IArchive::operator().
template<typename TElement, typename TAllocator>
auto omitSize(std::vector<TElement, TAllocator>& t_object, std::size_t t_size) noexcept;

//! @brief Create a decorator object that serializes a const std::vector omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! It's not required to resize the container beforehand when restoring; the expected size must be provided explicitly, and the serialization logic will take care of resizing when necessary.
//! @param t_object The vector to serialize without size information.
//! @param t_size The expected size of the vector.
//! @return An implementation-defined decorator object that must be passed to IArchive::operator().
template<typename TElement, typename TAllocator>
auto omitSize(std::vector<TElement, TAllocator> const& t_object, std::size_t t_size) noexcept;

//! @brief Create a decorator object that serializes a temporary std::vector omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! It's not required to resize the container beforehand when restoring; the expected size must be provided explicitly, and the serialization logic will take care of resizing when necessary.
//! The returned decorator refers to the temporary object passed as argument, so don't store it in a local variable.
//! @param t_object The vector to serialize without size information.
//! @param t_size The expected size of the vector.
//! @return An implementation-defined decorator object that must be passed immediately to IArchive::operator().
template<typename TElement, typename TAllocator>
auto omitSize(std::vector<TElement, TAllocator>&& t_object, std::size_t t_size) noexcept;
}

#include "std_vector.inl"
