//!
//! \file   km/serialization/types/array.h
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for C-style arrays.
//!

#pragma once

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! \brief Serialize a C-style array of elements.
//! \details Arrays are serialized using different serialization interfaces, depending on the element type:
//! - Array of bool is serialized as bit set (km::serialization::bit_set).
//! - Array of std::byte is serialized as blob (km::serialization::blob).
//! - Array of any other type is serialized as generic container (km::serialization::container).
//! \param t_archive The archive to serialize through.
//! \param t_object The C-style array object to serialize.
template<typename T, std::size_t Size>
void serialize(archive& t_archive, T (&t_object)[Size]);

//! \brief Create a decorator object that serializes a C-style array omitting size information.
//! \details This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! \param t_object The array to serialize without size information.
//! \return An implementation-defined decorator object that must be passed to archive::operator().
template<typename T, std::size_t Size>
auto without_size(T (&t_object)[Size]) noexcept;

}

#include "array.inl"
