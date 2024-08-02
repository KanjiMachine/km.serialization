//!
//! \file   km/serialization/types/km_id.h
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for km::id.
//!

#pragma once

// km.common
#include <km/id.h>

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! \brief Serialize an ID object.
//! \details The ID object's underlying type must be serializable as well.
//! \param t_archive The archive to use.
//! \param t_object The ID object to serialize.
template<typename TagType, TagType TagValue, typename ValueType, ValueType InvalidValue>
void serialize(archive& t_archive, id<TagType, TagValue, ValueType, InvalidValue>& t_object);

}

#include "km_id.inl"
