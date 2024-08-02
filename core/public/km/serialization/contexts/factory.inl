//!
//! \file   km/serialization/contexts/factory.inl
//! \author KanjiMachine
//! \brief  Factory context object for containers.
//!

#pragma once

#include "factory.h"

namespace km::serialization
{

template<typename T>
constexpr factory<T>::factory(function_type t_function) noexcept :
	m_function{ t_function }
{
}

template<typename T>
constexpr bool factory<T>::is_valid() const noexcept
{
	return bool(m_function);
}

template<typename T>
T factory<T>::create() const
{
	return m_function();
}

}
