//!
//! \file   km/serialization/types/km_string_view.h
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for km::basic_string_view.
//!

#pragma once

// km.common
#include <km/string_view.h>

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! \brief Serialize a string view through the string interface (km::serialization::basic_string).
//! \param t_archive The archive to serialize through.
//! \param t_object The string view object to serialize.
template<typename T, typename Traits>
void serialize(archive& t_archive, basic_string_view<T, Traits>& t_object);

//! \brief Create a decorator object that serializes a km::string_view omitting size information.
//! \details This is useful in case the size of the string is stored in a different way or not stored at all, making this information redundant.
//! \param t_object The string view to serialize without size information.
//! \return An implementation-defined decorator object that must be passed to archive::operator().
template<typename T, typename Traits>
auto without_size(basic_string_view<T, Traits> t_object) noexcept;

}

#include "km_string_view.inl"
