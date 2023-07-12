//!
//! @file   streams/common.h
//! @author KanjiMachine
//! @brief  Shared functionality between default streams.
//!

#pragma once

// C++
#include <cstddef>

namespace km::serialization::streams_utils
{

//! @brief Sum an std::size_t (unsigned quantity) with an std::ptrdiff_t (signed quantity).
//! In case of overflow, the sum is truncated to std::numeric_limits<std::size_t>::max().
//! In case of underflow, the sum is truncated to std::numeric_limits<std::size_t>::min().
//! @param t_a The unsigned value.
//! @param t_b The signed value.
//! @return The sum, as unsigned value.
constexpr std::size_t sum(std::size_t t_a, std::ptrdiff_t t_b) noexcept;

}

#include "common.inl"
