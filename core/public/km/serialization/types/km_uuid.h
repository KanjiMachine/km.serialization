//!
//! \file   km/serialization/types/km_uuid.h
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for km::uuid.
//!

#pragma once

// km.common
#include <km/uuid.h>

namespace km::serialization
{
class archive;
}

namespace km::serialization
{
KM_SERIALIZATION_API void serialize(archive& t_archive, uuid& t_object);
}
