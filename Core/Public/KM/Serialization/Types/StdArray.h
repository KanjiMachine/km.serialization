//!
//! @file   KM/Serialization/Types/StdArray.h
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
//! @brief Serialize an std::array through an archive.
//! @param t_archive The archive to serialize through.
//! @param t_object The array to serialize.
//! @return true on success; false otherwise.
template<typename TElement, std::size_t KSize>
bool serialize(IArchive& t_archive, std::array<TElement, KSize>& t_object);

//! @brief Create a decorator object that serializes an std::array omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! @param t_object The array to serialize without size information.
//! @return An implementation-defined decorator object that must be passed to IArchive::operator().
template<typename TElement, std::size_t KSize>
auto omitSize(std::array<TElement, KSize>& t_object);

//! @brief Create a decorator object that serializes a const std::array omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! @param t_object The array to serialize without size information.
//! @return An implementation-defined decorator object that must be passed to IArchive::operator().
template<typename TElement, std::size_t KSize>
auto omitSize(std::array<TElement, KSize> const& t_object);

//! @brief Create a decorator object that serializes a temporary std::array omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! @param t_object The array to serialize without size information.
//! @return An implementation-defined decorator object that must be passed to IArchive::operator().
template<typename TElement, std::size_t KSize>
auto omitSize(std::array<TElement, KSize>&& t_object);
}

#include "StdArray.inl"
