//!
//! @file   km/serialization/types/km_mac_address.h
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::MacAddress.
//!

#pragma once

// KM.Common
#include <KM/MacAddress.h>

namespace km::serialization
{
struct IArchive;
}

namespace km::serialization
{
KM_SERIALIZATION_API void serialize(IArchive& t_archive, MacAddress& t_object);
}
