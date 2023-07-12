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

void serialize(archive& t_archive, key_value_pair& t_object)
{
	// Serialize the key and the value, each one inside its own section.
	{
		section const key_section{ t_archive, "key" };
		t_object.serialize_key(t_archive);
	}
	{
		section const value_section{ t_archive, "value" };
		t_object.serialize_value(t_archive);
	}
}

}
