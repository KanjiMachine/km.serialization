//!
//! @file   KM/Serialization/Types/Uuid.h
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::Uuid.
//!

#pragma once

// KM.Common
#include <KM/Uuid.h>

namespace km::serialization
{
struct IArchive;
}

namespace km::serialization
{
KM_SERIALIZATION_API void serialize(IArchive& t_archive, Uuid& t_object);
}
