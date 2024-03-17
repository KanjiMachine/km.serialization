//!
//! \file   km/serialization/interfaces/variant.h
//! \author KanjiMachine
//! \brief  Serialization of variant types.
//!

#pragma once

#include "../traits.h"

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! \brief Interface for serialization of variant types.
class variant
{
public:
	virtual ~variant() noexcept {}

	//! \brief Check if this variant holds a value or not.
	//! \details Whether a variant holds a value or not depends on the type information stored within.
	//! \return true if it contains a value; false otherwise.
	virtual bool has_value() const noexcept = 0;

	//! \brief Serialize the type information stored in this variant.
	//! \param t_archive The archive that will process the type information's data; usually it's the same archive processing this object, but it's not mandatory.
	virtual void serialize_type(archive& t_archive) = 0;

	//! \brief Serialize the value stored in this variant.
	//! \details This method must be called only if the variant holds a value.
	//! On input serialization, type information must be serialized (with 'serialize_type()') before determining if the variant holds a value or not.
	//! \param t_archive The archive that will process the value's data; usually it's the same archive processing this object, but it's not mandatory.
	virtual void serialize_value(archive& t_archive) = 0;
};

//! \brief Fallback serialization functions used if the archive doesn't handle 'variant'.
//! \param t_archive The archive to serialize through.
//! \param t_object The variant to serialize.
KM_SERIALIZATION_API void serialize(archive& t_archive, variant& t_object);

}

KM_SERIALIZATION_DISABLE_CONST((km::serialization::variant))
