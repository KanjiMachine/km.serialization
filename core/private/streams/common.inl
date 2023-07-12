//!
//! @file   streams/common.inl
//! @author KanjiMachine
//! @brief  Shared functionality between default streams.
//!

#pragma once

#include "common.h"

// km.common
#include <km/math_utils.h>

namespace km::serialization::streams_utils
{

constexpr std::size_t sum(std::size_t t_a, std::ptrdiff_t t_b) noexcept
{
	if (t_b < 0)
	{
		return diff_no_overflow(t_a, static_cast<std::size_t>(-t_b));
	}
	else
	{
		return sum_no_overflow(t_a, static_cast<std::size_t>(t_b));
	}
}

}
