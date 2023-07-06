//!
//! @file   km/serialization/types/km_string_view.h
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::BasicStringView.
//!

#pragma once

// KM.Common
#include <KM/StringView.h>

namespace km::serialization
{
struct IArchive;
}

namespace km::serialization
{
template<typename TChar, typename TCharTraits>
void serialize(IArchive& t_archive, BasicStringView<TChar, TCharTraits>& t_object);
}

#include "km_string_view.inl"
