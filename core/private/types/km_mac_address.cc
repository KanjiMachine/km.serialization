//!
//! @file   types/km_mac_address.cc
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::MacAddress.
//!

#include "types/km_mac_address.h"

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
//! @brief Create an error object denoting that the parsed string is not a valid MAC address.
//! @param t_macAddressString The parsed string.
//! @return A run-time error object to throw.
static RuntimeError invalidMacAddressString(ConstStringView t_macAddressString)
{
	throw RuntimeError{
		formatString(
			"'" KM_FMT_STRINGVIEW "' is not a valid MAC address.",
			KM_FMTARG_STRINGVIEW(t_macAddressString)
		)
	};
}
}

void serialize(IArchive& t_archive, MacAddress& t_object)
{
	if (t_archive.IsRaw())
	{
		// Save as fixed-size blob.
		static_assert(sizeof(std::uint8_t) == 1, "Blob-based serialization assumes 1 byte is 8 bits.");
		static_assert(MacAddress::kOctetsCount == 6, "Blob-based serialization assumes MacAddress has 6 octets.");
		std::byte macAddressBytes[] = {
			static_cast<std::byte>(t_object.GetOctet(0)),
			static_cast<std::byte>(t_object.GetOctet(1)),
			static_cast<std::byte>(t_object.GetOctet(2)),
			static_cast<std::byte>(t_object.GetOctet(3)),
			static_cast<std::byte>(t_object.GetOctet(4)),
			static_cast<std::byte>(t_object.GetOctet(5))
		};

		t_archive(fixedSizeBlob(Span{ macAddressBytes }));

		if (t_archive.IsInput())
		{
			// Restore from fixed-size blob.
			t_object = MacAddress{
				static_cast<std::uint8_t>(macAddressBytes[0]),
				static_cast<std::uint8_t>(macAddressBytes[1]),
				static_cast<std::uint8_t>(macAddressBytes[2]),
				static_cast<std::uint8_t>(macAddressBytes[3]),
				static_cast<std::uint8_t>(macAddressBytes[4]),
				static_cast<std::uint8_t>(macAddressBytes[5])
			};
		}
	}
	else
	{
		// Save as string.
		std::string macAddressString = t_object.ToString();

		t_archive(macAddressString);

		if (t_archive.IsInput())
		{
			// Restore from string.
			ConstStringView const trimmedMacAddressString = trim(macAddressString);
			try
			{
				t_object = MacAddress::FromString(trimmedMacAddressString).value();
			}
			catch (std::bad_optional_access const&)
			{
				throw detail_serialization::invalidMacAddressString(trimmedMacAddressString);
			}
		}
	}
}
}
