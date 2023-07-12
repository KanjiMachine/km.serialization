//!
//! @file   types/km_mac_address.cc
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::mac_address.
//!

#include "types/km_mac_address.h"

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

namespace detail_km_mac_address
{

//! @brief Create an error object denoting that the parsed string is not a valid MAC address.
//! @param t_mac_address_string The parsed string.
//! @return A run-time error object to throw.
static runtime_error _invalid_mac_address_string(const_string_view t_mac_address_string)
{
	throw runtime_error{
		format_string(
			"'" KM_FMT_STRING_VIEW "' is not a valid MAC address.",
			KM_FMTARG_STRING_VIEW(t_mac_address_string)
		)
	};
}

}

void serialize(archive& t_archive, mac_address& t_object)
{
	if (t_archive.is_raw())
	{
		// Save as fixed-size blob.
		static_assert(sizeof(std::uint8_t) == 1, "Blob-based serialization assumes 1 byte is 8 bits.");
		static_assert(mac_address::octets_count == 6, "Blob-based serialization assumes mac_address has 6 octets.");
		std::byte mac_address_bytes[] = {
			static_cast<std::byte>(t_object.get_octet(0)),
			static_cast<std::byte>(t_object.get_octet(1)),
			static_cast<std::byte>(t_object.get_octet(2)),
			static_cast<std::byte>(t_object.get_octet(3)),
			static_cast<std::byte>(t_object.get_octet(4)),
			static_cast<std::byte>(t_object.get_octet(5))
		};

		t_archive(as_fixed_size_blob(span{ mac_address_bytes }));

		if (t_archive.is_input())
		{
			// Restore from fixed-size blob.
			t_object = mac_address{
				static_cast<std::uint8_t>(mac_address_bytes[0]),
				static_cast<std::uint8_t>(mac_address_bytes[1]),
				static_cast<std::uint8_t>(mac_address_bytes[2]),
				static_cast<std::uint8_t>(mac_address_bytes[3]),
				static_cast<std::uint8_t>(mac_address_bytes[4]),
				static_cast<std::uint8_t>(mac_address_bytes[5])
			};
		}
	}
	else
	{
		// Save as string.
		std::string mac_address_string = t_object.to_string();

		t_archive(mac_address_string);

		if (t_archive.is_input())
		{
			// Restore from string.
			const_string_view const trimmed_mac_address_string = trim(mac_address_string);
			try
			{
				t_object = mac_address::from_string(trimmed_mac_address_string).value();
			}
			catch (std::bad_optional_access const&)
			{
				throw detail_km_mac_address::_invalid_mac_address_string(trimmed_mac_address_string);
			}
		}
	}
}

}
