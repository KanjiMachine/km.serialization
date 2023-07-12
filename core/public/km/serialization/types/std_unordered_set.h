//!
//! @file   km/serialization/types/std_unordered_set.h
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::unordered_set.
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

template<typename T, typename Hash, typename KeyEqual, typename Allocator>
void save(archive& t_archive, std::unordered_set<T, Hash, KeyEqual, Allocator> const& t_object);

template<typename T, typename Hash, typename KeyEqual, typename Allocator>
void restore(archive& t_archive, std::unordered_set<T, Hash, KeyEqual, Allocator>& t_object);

//! @brief Create a decorator object that serializes an std::unordered_set omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! On input it's not possible to "resize" the set before serializing, so the container cannot carry that information; the expected size must be provided explicitly.
//! @param t_object The set to serialize without size information.
//! @param t_size The expected size of the set.
//! @return An implementation-defined decorator object that must be passed to archive::operator().
template<typename T, typename Hash, typename KeyEqual, typename Allocator>
auto without_size(std::unordered_set<T, Hash, KeyEqual, Allocator>& t_object, std::size_t t_size) noexcept;

//! @brief Create a decorator object that serializes a const std::unordered_set omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! On input it's not possible to "resize" the set before serializing, so the container cannot carry that information; the expected size must be provided explicitly.
//! @param t_object The set to serialize without size information.
//! @param t_size The expected size of the set.
//! @return An implementation-defined decorator object that must be passed to archive::operator().
template<typename T, typename Hash, typename KeyEqual, typename Allocator>
auto without_size(std::unordered_set<T, Hash, KeyEqual, Allocator> const& t_object, std::size_t t_size) noexcept;

//! @brief Create a decorator object that serializes a temporary std::unordered_set omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! On input it's not possible to "resize" the set before serializing, so the container cannot carry that information; the expected size must be provided explicitly.
//! The returned decorator refers to the temporary object passed as argument, so don't store it in a local variable.
//! @param t_object The set to serialize without size information.
//! @param t_size The expected size of the set.
//! @return An implementation-defined decorator object that must be passed immediately to archive::operator().
template<typename T, typename Hash, typename KeyEqual, typename Allocator>
auto without_size(std::unordered_set<T, Hash, KeyEqual, Allocator>&& t_object, std::size_t t_size) noexcept;

}

#include "std_unordered_set.inl"
