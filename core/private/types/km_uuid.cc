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
#include "interfaces/blob.h"
#include "primitive_types.h"
#include "types/std_string.h"

namespace km::serialization
{

namespace detail_km_uuid
{

//! @brief Create an error object denoting that the parsed string is not a valid UUID.
//! @param t_uuid_string The parsed string.
//! @return A run-time error object to throw.
static runtime_error _invalid_uuid_string(const_string_view t_uuid_string)
{
	throw runtime_error{
		format_string(
			"'" KM_FMT_STRING_VIEW "' is not a valid UUID.",
			KM_FMTARG_STRING_VIEW(t_uuid_string)
		)
	};
}

//! @brief Create a serialization error object denoting a fault in the serialization logic for km::uuid (wrong buffer size).
//! @param t_size The size of the buffer as assumed by the serialization logic.
//! @return A logic error object to throw.
static logic_error _wrong_uuid_buffer_size(std::size_t t_size)
{
	throw logic_error{
		format_string(
			"Serialization logic for km::uuid uses a buffer with wrong size (%zu).",
			t_size
		)
	};
}

}

void serialize(archive& t_archive, uuid& t_object)
{
	if (t_archive.is_raw())
	{
		// Save as fixed-size blob.
		std::byte uuid_bytes[uuid::byte_array_length()];
		span<std::byte> uuid_bytes_span{ uuid_bytes };
		if (!t_object.to_byte_array(uuid_bytes_span))
		{
			throw detail_km_uuid::_wrong_uuid_buffer_size(uuid_bytes_span.get_size());
		}

		t_archive(as_fixed_size_blob(uuid_bytes_span));

		if (t_archive.is_input())
		{
			// Restore from fixed-size blob.
			try
			{
				t_object = uuid::from_byte_array(uuid_bytes_span).value();
			}
			catch (std::bad_optional_access const&)
			{
				throw detail_km_uuid::_wrong_uuid_buffer_size(uuid_bytes_span.get_size());
			}
		}
	}
	else
	{
		// Save as string.
		std::string uuid_string = t_object.to_string();

		t_archive(uuid_string);

		if (t_archive.is_input())
		{
			// Restore from string.
			const_string_view const trimmed_uuid_string = trim(uuid_string);
			try
			{
				t_object = uuid::from_string(trimmed_uuid_string).value();
			}
			catch (std::bad_optional_access const&)
			{
				throw detail_km_uuid::_invalid_uuid_string(trimmed_uuid_string);
			}
		}
	}
}

}
