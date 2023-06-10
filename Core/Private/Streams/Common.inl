//!
//! @file   Streams/Common.inl
//! @author KanjiMachine
//! @brief  Shared functionality between default streams.
//!

#pragma once

#include "Common.h"

// KM.Common
#include <KM/MathUtils.h>

namespace km::serialization::streams_utils
{
constexpr std::size_t sum(std::size_t t_a, std::ptrdiff_t t_b) noexcept
{
	if (t_b < 0)
	{
		return diffNoOverflow(t_a, static_cast<std::size_t>(-t_b));
	}
	else
	{
		return sumNoOverflow(t_a, static_cast<std::size_t>(t_b));
	}
}
}
