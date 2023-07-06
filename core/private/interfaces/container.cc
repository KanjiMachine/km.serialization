//!
//! @file   interfaces/container.cc
//! @author KanjiMachine
//! @brief  Container serialization.
//!

#include "interfaces/container.h"

#include "archive.h"
#include "primitive_types.h"
#include "section.h"

// KM.Common
#include <KM/ConstexprUtils.h>

// C++
#include <cstring>

namespace km::serialization
{
namespace detail_serialization
{
static constexpr char kszSizeName[] = "Size";
static constexpr char kszItemNamePrefix[] = "Item";
}

void serialize(IArchive& t_archive, IContainer& t_container)
{
	// If we don't serialize the container's size, then on restore we assume that the container has the correct size already.
	std::size_t size = t_container.GetSize();
	if (t_container.IncludeSize())
	{
		if (t_archive.IsInput())
		{
			// Restore the size and resize the container if necessary.
			std::size_t newSize{ size };
			t_archive(newSize, detail_serialization::kszSizeName);
			if (newSize != size)
			{
				t_container.Resize(newSize);
				size = newSize;
			}
		}
		else
		{
			t_archive(size, detail_serialization::kszSizeName);
		}
	}

	if (size > 0)
	{
		// The element's name is built by concatenating a fixed prefix with the item's number, starting from 1.
		constexpr std::size_t kPrefixLength = strlen(detail_serialization::kszItemNamePrefix);
		char elementNameBuffer[kPrefixLength + std::numeric_limits<std::size_t>::digits10 + 2];
		constexpr std::size_t kSuffixLength = arraySize(elementNameBuffer) - kPrefixLength;
		std::strncpy(elementNameBuffer, detail_serialization::kszItemNamePrefix, kPrefixLength);
		for (std::size_t i = 0; i < size;)
		{
			// Enclose each element inside a section, each with a different name.
			std::snprintf(elementNameBuffer + kPrefixLength, kSuffixLength, "%zu", ++i);
			Section const elementSection{ t_archive, elementNameBuffer };
			t_container.SerializeNextElement(t_archive);
		}
	}
}
}
