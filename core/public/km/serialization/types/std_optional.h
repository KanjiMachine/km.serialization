//!
//! \file   km/serialization/types/std_optional.h
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for std::optional.
//!

#pragma once

// C++
#include <optional>

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! \brief Serialize an optional through the optional interface (km::serialization::optional).
//! \details If the optional's value type is not default-constructible, then a factory context (km::serialization::factory) for that type is required.
//! \param t_archive The archive to serialize through.
//! \param t_object The optional object to serialize.
template<typename T>
void serialize(archive& t_archive, std::optional<T>& t_object);

}

#include "std_optional.inl"
