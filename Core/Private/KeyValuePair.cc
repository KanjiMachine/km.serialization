//!
//! @file   KM/Serialization/Interfaces/KeyValuePair.cc
//! @author KanjiMachine
//! @brief  Key-value pair serialization.
//!

#include "Interfaces/KeyValuePair.h"

#include "Archive.h"
#include "Section.h"

namespace km::serialization
{
void serialize(IArchive& t_archive, IKeyValuePair& t_keyValuePair)
{
	// Serialize the key and the value, each one inside its own section.
	{
		Section const keySection{ t_archive, "Key" };
		t_keyValuePair.SerializeKey(t_archive);
	}
	{
		Section const valueSection{ t_archive, "Value" };
		t_keyValuePair.SerializeValue(t_archive);
	}
}
}
