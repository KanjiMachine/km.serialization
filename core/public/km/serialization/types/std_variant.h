//!
//! \file   km/serialization/types/std_variant.h
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for std::variant.
//!

#pragma once

// C++
#include <variant>

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! \brief Serialize a variant through the variant interface (km::serialization::variant).
//! \details If a type in the variant's type list is not default-constructible, then a factory context (km::serialization::factory) for that type is required.
//! \param t_archive The archive to serialize through.
//! \param t_object The variant object to serialize.
template<typename ...Types>
void serialize(archive& t_archive, std::variant<Types...>& t_object);

}

#include "std_variant.inl"
