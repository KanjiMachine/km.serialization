//!
//! \file   km/serialization/interfaces/key_value_pair.h
//! \author KanjiMachine
//! \brief  Key-value pair serialization.
//!

#pragma once

// C++
#include <cstddef>

#include "../traits.h"

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! \brief Key-value pair serialization interface.
//! \details Archives MAY implement native support for this interface in order to customize and/or optimize the serialization of key-value pairs.
//! This interface must always be serialized as non-const object, because serialize_key() and serialize_value() might change the internal state of the object.
class key_value_pair
{
public:
	virtual ~key_value_pair() noexcept {}

	//! \brief Serialize the key part of this pair.
	//! \param t_archive The archive that will process the key's data; usually it's the same archive processing this object, but it's not mandatory.
	virtual void serialize_key(archive& t_archive) = 0;

	//! \brief Serialize the value part of this pair.
	//! \param t_archive The archive that will process the value's data; usually it's the same archive processing this object, but it's not mandatory.
	virtual void serialize_value(archive& t_archive) = 0;
};

KM_SERIALIZATION_API void serialize(archive& t_archive, key_value_pair& t_object);

//! \brief Bind two objects together into a decorator that serializes them as a single key-value pair.
//! \param t_key The object that will be serialized as key.
//! \param t_value The object that will be serialized as value.
//! \return An implementation-defined object that serializes t_key as key and t_value as value.
template<typename Key, typename Value>
auto as_key_value_pair(Key&& t_key, Value&& t_value) noexcept;

}

KM_SERIALIZATION_DISABLE_CONST((km::serialization::key_value_pair))

#include "key_value_pair.inl"
