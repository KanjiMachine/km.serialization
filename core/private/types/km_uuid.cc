//!
//! @file   types/km_uuid.cc
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::Uuid.
//!

#include "types/km_uuid.h"

#include "archive.h"
#include "error.h"
#include "interfaces/blob.h"
#include "primitive_types.h"
#include "types/std_string.h"

// KM.Common
#include <KM/FormatString.h>
#include <KM/Span.h>
#include <KM/StringView.h>
#include <KM/StringViewUtils.h>

namespace km::serialization
{
namespace detail_serialization
{
//! @brief Create an error object denoting that the parsed string is not a valid UUID.
//! @param t_uuidString The parsed string.
//! @return A run-time error object to throw.
static RuntimeError invalidUuidString(ConstStringView t_uuidString)
{
	throw RuntimeError{
		formatString(
			"'" KM_FMT_STRINGVIEW "' is not a valid UUID.",
			KM_FMTARG_STRINGVIEW(t_uuidString)
		)
	};
}

//! @brief Create a serialization error object denoting a fault in the serialization logic for km::Uuid (wrong buffer size).
//! @param t_size The size of the buffer as assumed by the serialization logic.
//! @return A logic error object to throw.
static LogicError wrongUuidBufferSize(std::size_t t_size)
{
	throw LogicError{
		formatString(
			"Serialization logic for km::Uuid uses a buffer with wrong size (%zu).",
			t_size
		)
	};
}
}

void serialize(IArchive& t_archive, Uuid& t_object)
{
	if (t_archive.IsRaw())
	{
		// Save as fixed-size blob.
		std::byte uuidBytes[Uuid::ByteArrayLength()];
		Span<std::byte> uuidBytesSpan{ uuidBytes };
		if (!t_object.ToByteArray(uuidBytesSpan))
		{
			throw detail_serialization::wrongUuidBufferSize(uuidBytesSpan.GetSize());
		}

		t_archive(fixedSizeBlob(uuidBytesSpan));

		if (t_archive.IsInput())
		{
			// Restore from fixed-size blob.
			try
			{
				t_object = Uuid::FromByteArray(uuidBytesSpan).value();
			}
			catch (std::bad_optional_access const&)
			{
				throw detail_serialization::wrongUuidBufferSize(uuidBytesSpan.GetSize());
			}
		}
	}
	else
	{
		// Save as string.
		std::string uuidString = t_object.ToString();

		t_archive(uuidString);

		if (t_archive.IsInput())
		{
			// Restore from string.
			ConstStringView const trimmedUuidString = trim(uuidString);
			try
			{
				t_object = Uuid::FromString(trimmedUuidString).value();
			}
			catch (std::bad_optional_access const&)
			{
				throw detail_serialization::invalidUuidString(trimmedUuidString);
			}
		}
	}
}
}
