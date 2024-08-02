//!
//! \file   km/serialization/types/km_mac_address.h
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for km::mac_address.
//!

#pragma once

// km.common
#include <km/mac_address.h>

namespace km::serialization
{
class archive;
}

namespace km::serialization
{
KM_SERIALIZATION_API void serialize(archive& t_archive, mac_address& t_object);
}
