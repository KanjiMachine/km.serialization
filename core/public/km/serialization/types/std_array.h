//!
//! @file   km/serialization/types/std_array.h
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::array.
//!

#pragma once

// C++
#include <array>

namespace km::serialization
{
struct IArchive;
}

namespace km::serialization
{
template<typename TElement, std::size_t KSize>
void serialize(IArchive& t_archive, std::array<TElement, KSize>& t_object);

//! @brief Create a decorator object that serializes an std::array omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! @param t_object The array to serialize without size information.
//! @return An implementation-defined decorator object that must be passed to IArchive::operator().
template<typename TElement, std::size_t KSize>
auto omitSize(std::array<TElement, KSize>& t_object) noexcept;

//! @brief Create a decorator object that serializes a const std::array omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! @param t_object The array to serialize without size information.
//! @return An implementation-defined decorator object that must be passed to IArchive::operator().
template<typename TElement, std::size_t KSize>
auto omitSize(std::array<TElement, KSize> const& t_object) noexcept;

//! @brief Create a decorator object that serializes a temporary std::array omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! The returned decorator refers to the temporary object passed as argument, so don't store it in a local variable.
//! @param t_object The array to serialize without size information.
//! @return An implementation-defined decorator object that must be passed immediately to IArchive::operator().
template<typename TElement, std::size_t KSize>
auto omitSize(std::array<TElement, KSize>&& t_object) noexcept;
}

#include "std_array.inl"
