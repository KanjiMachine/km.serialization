//!
//! @file   km/serialization/contexts/factory.inl
//! @author KanjiMachine
//! @brief  Factory context object for containers.
//!

#pragma once

#include "factory.h"

namespace km::serialization
{
template<typename T>
constexpr Factory<T>::Factory(Function t_function) noexcept :
	m_function{ t_function }
{
}

template<typename T>
constexpr bool Factory<T>::IsValid() const noexcept
{
	return bool(m_function);
}

template<typename T>
T Factory<T>::Create() const
{
	return m_function();
}
}
