//!
//! \file   km/serialization/narrow_cast.h
//! \author KanjiMachine
//! \brief  Narrow cast for arithmetic types that throws a run-time serialization error if the cast fails.
//!

#pragma once

// C++
#include <type_traits>

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! \brief Perform a potentially narrowing conversion from a value of one arithmetic type to another.
//! \details If the cast results in actual loss of data, then a run-time serialization exception is thrown.
//! Use this function when performing potentially narrowing conversions inside a serialization function.
//! \tparam T The type to cast to; it must be an arithmetic type.
//! \param t_value The value to cast; it must be of arithmetic type.
//! \param t_archive The archive used for serialization.
//! \return t_value as a value of type T unless the cast fails; an exception of type km::serialization::runtime_error is thrown on failure.
template<typename T, typename U, std::enable_if_t<std::conjunction_v<std::is_arithmetic<T>, std::is_arithmetic<U>>>* = nullptr>
constexpr T narrow_cast(U t_value, archive const& t_archive);

}

#include "narrow_cast.inl"
