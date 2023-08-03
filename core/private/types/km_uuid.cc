//!
//! @file   types/km_uuid.cc
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::uuid.
//!

#include "types/km_uuid.h"

// km.common
#include <km/format_string.h>
#include <km/span.h>
#include <km/string_view.h>
#include <km/string_view_utils.h>

#include "archive.h"
#include "error.h"
#include "primitive_types.h"
#include "types/km_span.h"
#include "types/km_string_view.h"

namespace km::serialization
{

namespace detail_km_uuid
{

//! @brief Create an error object denoting that the parsed string is not a valid UUID.
//! @param t_archive The archive used for serialization.
//! @param t_uuid_string The parsed string.
//! @return A run-time error object to throw.
static runtime_error _invalid_uuid_string(archive& t_archive, const_string_view t_uuid_string)
{
	return runtime_error{
		t_archive,
		"'" KM_FMT_STRING_VIEW "' is not a valid UUID.",
		KM_FMTARG_STRING_VIEW(t_uuid_string)
	};
}

//! @brief Create a serialization error object denoting a fault in the serialization logic for km::uuid (wrong buffer size).
//! @param t_archive The archive used for serialization.
//! @param t_size The size of the buffer as assumed by the serialization logic.
//! @return A logic error object to throw.
static logic_error _wrong_uuid_buffer_size(archive& t_archive, std::size_t t_size)
{
	return logic_error{
		t_archive,
		"Serialization logic for km::uuid uses a buffer with wrong size (%zu).",
		t_size
	};
}

}

void serialize(archive& t_archive, uuid& t_object)
{
	if (t_archive.is_raw())
	{
		// Save as fixed-size blob.
		constexpr std::size_t uuid_length = uuid::byte_array_length();
		std::byte uuid_buffer[uuid_length];
		span<std::byte> uuid_span{ uuid_buffer };
		if (!t_object.to_byte_array(uuid_span))
		{
			throw detail_km_uuid::_wrong_uuid_buffer_size(t_archive, uuid_length);
		}

		t_archive(without_size(uuid_span));

		if (t_archive.is_input())
		{
			// Restore from fixed-size blob.
			try
			{
				t_object = uuid::from_byte_array(uuid_span).value();
			}
			catch (std::bad_optional_access const&)
			{
				throw detail_km_uuid::_wrong_uuid_buffer_size(t_archive, uuid_length);
			}
		}
	}
	else
	{
		// Save as string.
		constexpr std::size_t uuid_string_length = uuid::canonical_string_length();
		char uuid_string_buffer[uuid_string_length];
		string_view uuid_string{ uuid_string_buffer, uuid_string_length };
		if (!t_object.to_string(uuid_string))
		{
			throw detail_km_uuid::_wrong_uuid_buffer_size(t_archive, uuid_string_length);
		}

		t_archive(uuid_string);

		if (t_archive.is_input())
		{
			// Restore from string.
			try
			{
				t_object = uuid::from_string(uuid_string).value();
			}
			catch (std::bad_optional_access const&)
			{
				throw detail_km_uuid::_invalid_uuid_string(t_archive, uuid_string);
			}
		}
	}
}

}
