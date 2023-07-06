//!
//! @file   km/serialization/types/std_unordered_map.h
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::unordered_map.
//!

#pragma once

// C++
#include <unordered_map>

namespace km::serialization
{
struct IArchive;
}

namespace km::serialization
{
template<typename TKey, typename TValue, typename TKeyHasher, typename TKeyEqual, typename TAllocator>
void save(IArchive& t_archive, std::unordered_map<TKey, TValue, TKeyHasher, TKeyEqual, TAllocator> const& t_object);

template<typename TKey, typename TValue, typename TKeyHasher, typename TKeyEqual, typename TAllocator>
void restore(IArchive& t_archive, std::unordered_map<TKey, TValue, TKeyHasher, TKeyEqual, TAllocator>& t_object);

//! @brief Create a decorator object that serializes an std::unordered_map omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! On input it's not possible to "resize" the map before serializing, so the container cannot carry that information; the expected size must be provided explicitly.
//! @param t_object The map to serialize without size information.
//! @param t_size The expected size of the map.
//! @return An implementation-defined decorator object that must be passed to IArchive::operator().
template<typename TKey, typename TValue, typename TKeyHasher, typename TKeyEqual, typename TAllocator>
auto omitSize(std::unordered_map<TKey, TValue, TKeyHasher, TKeyEqual, TAllocator>& t_object, std::size_t t_size) noexcept;

//! @brief Create a decorator object that serializes a const std::unordered_map omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! On input it's not possible to "resize" the map before serializing, so the container cannot carry that information; the expected size must be provided explicitly.
//! @param t_object The map to serialize without size information.
//! @param t_size The expected size of the map.
//! @return An implementation-defined decorator object that must be passed to IArchive::operator().
template<typename TKey, typename TValue, typename TKeyHasher, typename TKeyEqual, typename TAllocator>
auto omitSize(std::unordered_map<TKey, TValue, TKeyHasher, TKeyEqual, TAllocator> const& t_object, std::size_t t_size) noexcept;

//! @brief Create a decorator object that serializes a temporary std::unordered_map omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! On input it's not possible to "resize" the map before serializing, so the container cannot carry that information; the expected size must be provided explicitly.
//! The returned decorator refers to the temporary object passed as argument, so don't store it in a local variable.
//! @param t_object The map to serialize without size information.
//! @param t_size The expected size of the map.
//! @return An implementation-defined decorator object that must be passed immediately to IArchive::operator().
template<typename TKey, typename TValue, typename TKeyHasher, typename TKeyEqual, typename TAllocator>
auto omitSize(std::unordered_map<TKey, TValue, TKeyHasher, TKeyEqual, TAllocator>&& t_object, std::size_t t_size) noexcept;
}

#include "std_unordered_map.inl"
