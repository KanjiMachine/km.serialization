//!
//! \file   km/serialization/narrow_cast.inl
//! \author KanjiMachine
//! \brief  Narrow cast for integral types that throws a run-time serialization error if the cast fails.
//!

#pragma once

#include "narrow_cast.h"

// km.common
#include <km/format_string.h>
#include <km/traits.h>

// km.type_id
#include <km/type_id.h>

#include "error.h"

namespace km::serialization
{

template<typename T, typename U, std::enable_if_t<std::conjunction_v<std::is_arithmetic<T>, std::is_arithmetic<U>>>*>
constexpr T narrow_cast(U t_value, archive const& t_archive)
{
	if constexpr (traits::is_non_narrowing_conversion_v<T, U>)
	{
		// The cast is non-narrowing, so there's no risk of losing data.
		return static_cast<T>(t_value);
	}
	else
	{
		// The cast is narrowing, so we must check that data wasn't lost during the cast.
		T result = static_cast<T>(t_value);
		if (static_cast<U>(result) != t_value)
		{
			const_string_view const source_type_name = type_id::of<U>().to_string();
			const_string_view const destination_type_name = type_id::of<T>().to_string();

			if constexpr (std::is_signed_v<U>)
			{
				throw runtime_error{
					t_archive,
					"km::serialization::narrow_cast() from '" KM_FMT_STRING_VIEW  "' to '" KM_FMT_STRING_VIEW  "' failed for value %jd.",
					KM_FMTARG_STRING_VIEW(source_type_name),
					KM_FMTARG_STRING_VIEW(destination_type_name),
					static_cast<std::intmax_t>(t_value)
				};
			}
			else
			{
				throw runtime_error{
					t_archive,
					"km::serialization::narrow_cast() from '" KM_FMT_STRING_VIEW  "' to '" KM_FMT_STRING_VIEW  "' failed for value %ju.",
					KM_FMTARG_STRING_VIEW(source_type_name),
					KM_FMTARG_STRING_VIEW(destination_type_name),
					static_cast<std::uintmax_t>(t_value)
				};
			}
		}

		return result;
	}
}

}
