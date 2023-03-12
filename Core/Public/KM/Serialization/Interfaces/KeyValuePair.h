//!
//! @file   KM/Serialization/Interfaces/KeyValuePair.h
//! @author KanjiMachine
//! @brief  Key-value pair serialization.
//!

#pragma once

#include "../Traits.h"

// C++
#include <cstddef>

namespace km::serialization
{
struct IArchive;
}

namespace km::serialization
{
//! @brief Key-value pair serialization interface.
//! Archives MAY implement native support for this interface in order to customize and/or optimize the serialization of key-value pairs.
//! This interface must always be serialized as non-const object, because SerializeKey() and SerializeValue() might change the internal state of the object.
struct IKeyValuePair
{
public:
	virtual ~IKeyValuePair() noexcept;

	//! @brief Serialize the key part of this pair.
	//! @param t_archive The archive that will process the key's data; usually it's the same archive processing this object, but it's not mandatory.
	virtual void SerializeKey(IArchive& t_archive) = 0;

	//! @brief Serialize the value part of this pair.
	//! @param t_archive The archive that will process the value's data; usually it's the same archive processing this object, but it's not mandatory.
	virtual void SerializeValue(IArchive& t_archive) = 0;
};

//! @brief Fallback serialization function used if the archive doesn't handle IKeyValuePair.
//! @param t_archive The archive to serialize through.
//! @param t_keyValuePair The key-value pair to serialize.
KM_SERIALIZATION_API void serialize(IArchive& t_archive, IKeyValuePair& t_keyValuePair);

//! @brief Bind two objects together into a decorator that serializes them as a single key-value pair.
//! The returned object can be casted via static_cast to IKeyValuePair&& before passing it to the archive in order to save an additional serialization step, but it's not required.
//! @param t_key The object that will be serialized as key.
//! @param t_value The object that will be serialized as value.
//! @return An implementation-defined decorator object that implements IKeyValuePair and that serializes t_key as key and t_value as value.
template<typename TKey, typename TValue>
auto bindKeyValuePair(TKey&& t_key, TValue&& t_value) noexcept;
}

KM_SERIALIZATION_DISABLE_CONST(km::serialization::IKeyValuePair)

#include "KeyValuePair.inl"
