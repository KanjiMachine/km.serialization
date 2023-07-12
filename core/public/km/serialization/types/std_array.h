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
class archive;
}

namespace km::serialization
{

template<typename T, std::size_t Size>
void serialize(archive& t_archive, std::array<T, Size>& t_object);

//! @brief Create a decorator object that serializes an std::array omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! @param t_object The array to serialize without size information.
//! @return An implementation-defined decorator object that must be passed to archive::operator().
template<typename T, std::size_t Size>
auto without_size(std::array<T, Size>& t_object) noexcept;

//! @brief Create a decorator object that serializes a const std::array omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! @param t_object The array to serialize without size information.
//! @return An implementation-defined decorator object that must be passed to archive::operator().
template<typename T, std::size_t Size>
auto without_size(std::array<T, Size> const& t_object) noexcept;

//! @brief Create a decorator object that serializes a temporary std::array omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! The returned decorator refers to the temporary object passed as argument, so don't store it in a local variable.
//! @param t_object The array to serialize without size information.
//! @return An implementation-defined decorator object that must be passed immediately to archive::operator().
template<typename T, std::size_t Size>
auto without_size(std::array<T, Size>&& t_object) noexcept;

}

#include "std_array.inl"
