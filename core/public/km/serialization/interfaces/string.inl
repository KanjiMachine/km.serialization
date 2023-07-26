//!
//! @file   km/serialization/interfaces/string.inl
//! @author KanjiMachine
//! @brief  String serialization.
//!

#pragma once

#include "string.h"

namespace km::serialization
{

template<typename T, typename Traits>
basic_string<T, Traits>::basic_string(string_features t_features) noexcept :
	block<T>{ t_features }
{
}

template<typename T, typename Traits>
std::size_t basic_string<T, Traits>::get_length() const noexcept
{
	return this->get_size();
}

}
