//!
//! \file   km/serialization/interfaces/optional.h
//! \author KanjiMachine
//! \brief  Optional value serialization.
//!

#pragma once

#include "../traits.h"

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! \brief Optional value serialization interface.
class optional
{
public:
	virtual ~optional() noexcept {}

	//! \brief Check if this optional contains a value or not.
	//! \return true if it contains a value; false otherwise.
	virtual bool has_value() const noexcept = 0;

	//! \brief Clear the value stored in this optional.
	//! \details This method can be called ONLY by input archives.
	virtual void clear_value() = 0;

	//! \brief Serialize the value stored in this optional.
	//! \details On output serialization, this method must be called only if the optional contains a value.
	//! On input serialization, calling this method will store the serialized value on the optional.
	//! \param t_archive The archive that will process the value's data; usually it's the same archive processing this object, but it's not mandatory.
	virtual void serialize_value(archive& t_archive) = 0;
};

//! \brief Fallback serialization functions used if the archive doesn't handle optional.
//! \param t_archive The archive to serialize through.
//! \param t_object The optional to serialize.
KM_SERIALIZATION_API void serialize(archive& t_archive, optional& t_object);

}

KM_SERIALIZATION_DISABLE_CONST((km::serialization::optional))
