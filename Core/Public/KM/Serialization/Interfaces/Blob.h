//!
//! @file   KM/Serialization/Interfaces/Blob.h
//! @author KanjiMachine
//! @brief  Opaque byte blocks serialization.
//!

#pragma once

#include "Block.h"
#include "../Traits.h"

// C++
#include <cstddef>

namespace km::serialization
{
//! @brief Interface for opaque byte blocks serialization.
struct IBlob : IBlock<std::byte>
{
	using IBlock<std::byte>::IBlock;
};
}

KM_SERIALIZATION_DISABLE_CONST((km::serialization::IBlob))
