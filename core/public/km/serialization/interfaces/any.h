//!
//! @file   km/serialization/interfaces/any.h
//! @author KanjiMachine
//! @brief  Serialization of objects carrying type information.
//!

#pragma once

#include "../traits.h"

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! @brief Interface for serialization of objects carrying type information.
class any
{
public:
	virtual ~any() noexcept {}

	//! @brief Check if this any holds a value of a valid type.
	//! @return true if it contains a value of a valid type; false otherwise.
	virtual bool is_empty() const noexcept = 0;

	//! @brief Serialize the type information stored in this any.
	//! @param t_archive The archive that will process the type information's data; usually it's the same archive processing this object, but it's not mandatory.
	virtual void serialize_type(archive& t_archive) = 0;

	//! @brief Serialize the value stored in this any.
	//! This method must be called only if the any is not empty.
	//! On input serialization, type information must be serialized (with serialize_type()) before determining if the any is empty or not.
	//! @param t_archive The archive that will process the value's data; usually it's the same archive processing this object, but it's not mandatory.
	virtual void serialize_value(archive& t_archive) = 0;
};

//! @brief Fallback serialization functions used if the archive doesn't handle any.
//! @param t_archive The archive to serialize through.
//! @param t_object The any to serialize.
KM_SERIALIZATION_API void serialize(archive& t_archive, any& t_object);

}

KM_SERIALIZATION_DISABLE_CONST((km::serialization::any))
