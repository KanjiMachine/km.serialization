//!
//! @file   interfaces/optional.cc
//! @author KanjiMachine
//! @brief  Optional value serialization.
//!

#include "interfaces/optional.h"

#include "archive.h"
#include "section.h"

namespace km::serialization
{

void serialize(archive& t_archive, optional& t_object)
{
	bool has_value = t_object.has_value();
	t_archive(has_value, "has_value");
	if (has_value)
	{
		// Serialize the optional's value.
		section const value_section{ t_archive, "value" };
		t_object.serialize_value(t_archive);
	}
	else if (t_archive.is_input())
	{
		// Clear the optional.
		t_object.clear_value();
	}
}

}
