//!
//! @file   interfaces/any.cc
//! @author KanjiMachine
//! @brief  Serialization of objects carrying type information.
//!

#include "interfaces/any.h"

#include "archive.h"
#include "section.h"

namespace km::serialization
{

void serialize(archive& t_archive, any& t_object)
{
	// Serialize the type information.
	{
		section const type_section{ t_archive, "type" };
		t_object.serialize_type(t_archive);
	}

	if (!t_object.is_empty())
	{
		// Serialize the contained value.
		section const value_section{ t_archive, "value" };
		t_object.serialize_value(t_archive);
	}
}

}
