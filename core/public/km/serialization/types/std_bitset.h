//!
//! \file   km/serialization/types/std_bitset.h
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for std::bitset.
//!

#pragma once

// C++
#include <bitset>

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! \brief Serialize a bit set through the bit set interface (km::serialization::bit_set).
//! \param t_archive The archive to serialize through.
//! \param t_object The bit set object to serialize.
template<std::size_t Size>
void serialize(archive& t_archive, std::bitset<Size>& t_object);

//! \brief Create a decorator object that serializes an std::bitset omitting size information.
//! \details This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! \param t_object The array to serialize without size information.
//! \return An implementation-defined decorator object that must be passed to archive::operator().
template<std::size_t Size>
auto without_size(std::bitset<Size>& t_object) noexcept;

//! \brief Create a decorator object that serializes a const std::bitset omitting size information.
//! \details This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! \param t_object The array to serialize without size information.
//! \return An implementation-defined decorator object that must be passed to archive::operator().
template<std::size_t Size>
auto without_size(std::bitset<Size> const& t_object) noexcept;

//! \brief Create a decorator object that serializes a temporary std::bitset omitting size information.
//! \details This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! \param t_object The array to serialize without size information.
//! \return An implementation-defined decorator object that must be passed immediately to archive::operator().
//! \note The returned decorator refers to the temporary object passed as argument, so don't store it in a local variable.
template<std::size_t Size>
auto without_size(std::bitset<Size>&& t_object) noexcept;

}

#include "std_bitset.inl"
