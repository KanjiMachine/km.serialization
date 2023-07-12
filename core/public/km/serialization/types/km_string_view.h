//!
//! @file   km/serialization/types/km_string_view.h
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::basic_string_view.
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
template<typename T, typename Traits>
void serialize(archive& t_archive, basic_string_view<T, Traits>& t_object);
}

#include "km_string_view.inl"
