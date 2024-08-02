//!
//! \file   km/serialization/types/std_unordered_set.h
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for std::unordered_set.
//!

#pragma once

// C++
#include <unordered_set>

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! \brief Save an unordered set through the generic container interface (km::serialization::container).
//! \details If the unordered set's element type is not default-constructible, then a factory context (km::serialization::factory) for that type is required.
//! \param t_archive The archive to serialize through.
//! \param t_object The unordered set object to save.
template<typename T, typename Hash, typename KeyEqual, typename Allocator>
void save(archive& t_archive, std::unordered_set<T, Hash, KeyEqual, Allocator> const& t_object);

//! \brief Restore an unordered set through the generic container interface (km::serialization::container).
//! \details If the unordered set's element type is not default-constructible, then a factory context (km::serialization::factory) for that type is required.
//! \param t_archive The archive to serialize through.
//! \param t_object The unordered set object to restore.
template<typename T, typename Hash, typename KeyEqual, typename Allocator>
void restore(archive& t_archive, std::unordered_set<T, Hash, KeyEqual, Allocator>& t_object);

//! \brief Create a decorator object that serializes an std::unordered_set omitting size information.
//! \details This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! On input it's not possible to "resize" the set before serializing, so the container cannot carry that information; the expected size must be provided explicitly.
//! Using this decorator doesn't remove the requirement of a factory context (km::serialization::factory) for the container's element type when necessary.
//! \param t_object The set to serialize without size information.
//! \param t_size The expected size of the set.
//! \return An implementation-defined decorator object that must be passed to archive::operator().
template<typename T, typename Hash, typename KeyEqual, typename Allocator>
auto without_size(std::unordered_set<T, Hash, KeyEqual, Allocator>& t_object, std::size_t t_size) noexcept;

//! \brief Create a decorator object that serializes a const std::unordered_set omitting size information.
//! \details This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! On input it's not possible to "resize" the set before serializing, so the container cannot carry that information; the expected size must be provided explicitly.
//! Using this decorator doesn't remove the requirement of a factory context (km::serialization::factory) for the container's element type when necessary.
//! \param t_object The set to serialize without size information.
//! \param t_size The expected size of the set.
//! \return An implementation-defined decorator object that must be passed to archive::operator().
template<typename T, typename Hash, typename KeyEqual, typename Allocator>
auto without_size(std::unordered_set<T, Hash, KeyEqual, Allocator> const& t_object, std::size_t t_size) noexcept;

//! \brief Create a decorator object that serializes a temporary std::unordered_set omitting size information.
//! \details This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! On input it's not possible to "resize" the set before serializing, so the container cannot carry that information; the expected size must be provided explicitly.
//! Using this decorator doesn't remove the requirement of a factory context (km::serialization::factory) for the container's element type when necessary.
//! \param t_object The set to serialize without size information.
//! \param t_size The expected size of the set.
//! \return An implementation-defined decorator object that must be passed immediately to archive::operator().
//! \note The returned decorator refers to the temporary object passed as argument, so don't store it in a local variable.
template<typename T, typename Hash, typename KeyEqual, typename Allocator>
auto without_size(std::unordered_set<T, Hash, KeyEqual, Allocator>&& t_object, std::size_t t_size) noexcept;

}

#include "std_unordered_set.inl"
