//!
//! @file   KM/Serialization/Interfaces/String.inl
//! @author KanjiMachine
//! @brief  String serialization.
//!

#pragma once

#include "String.h"

namespace km::serialization
{
template<typename TChar, typename TCharTraits>
std::size_t IBasicString<TChar, TCharTraits>::GetLength() const noexcept
{
	return this->GetSize();
}
}
