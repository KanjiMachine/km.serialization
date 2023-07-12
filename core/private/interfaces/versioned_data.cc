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

void serialize(archive& t_archive, versioned_data& t_object)
{
	// Serialize version information.
	{
		section const version_section{ t_archive, "version" };
		t_object.serialize_version(t_archive);
	}

	// Serialize the actual data.
	{
		section const data_section{ t_archive, "data" };
		t_object.serialize_data(t_archive);
	}
}

}
