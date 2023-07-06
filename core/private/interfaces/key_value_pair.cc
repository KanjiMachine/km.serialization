//!
//! @file   interfaces/key_value_pair.cc
//! @author KanjiMachine
//! @brief  Key-value pair serialization.
//!

#include "interfaces/key_value_pair.h"

#include "archive.h"
#include "section.h"

namespace km::serialization
{
void serialize(IArchive& t_archive, IKeyValuePair& t_object)
{
	// Serialize the key and the value, each one inside its own section.
	{
		Section const keySection{ t_archive, "Key" };
		t_object.SerializeKey(t_archive);
	}
	{
		Section const valueSection{ t_archive, "Value" };
		t_object.SerializeValue(t_archive);
	}
}
}
