//!
//! @file   interfaces/versioned_data.cc
//! @author KanjiMachine
//! @brief  Serialization of data with version information.
//!

#include "interfaces/versioned_data.h"

#include "archive.h"
#include "primitive_types.h"
#include "section.h"

namespace km::serialization
{
void serialize(IArchive& t_archive, IVersionedData& t_object)
{
	// Serialize version information.
	{
		Section const versionSection{ t_archive, "Version" };
		t_object.SerializeVersion(t_archive);
	}

	// Serialize the actual data.
	{
		Section const dataSection{ t_archive, "Data" };
		t_object.SerializeData(t_archive);
	}
}
}
