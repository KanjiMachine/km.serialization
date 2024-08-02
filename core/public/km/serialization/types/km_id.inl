//!
//! \file   km/serialization/types/km_span.inl
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for km::span.
//!

#pragma once

#include "km_id.h"

#include "../archive.h"

namespace km::serialization
{

template<typename TagType, TagType TagValue, typename ValueType, ValueType InvalidValue>
void serialize(archive& t_archive, id<TagType, TagValue, ValueType, InvalidValue>& t_object)
{
	ValueType underlying_value = t_object.get_value();
	t_archive(underlying_value);
	if (t_archive.is_input())
	{
		t_object = id<TagType, TagValue, ValueType, InvalidValue>{ underlying_value };
	}
}

}
