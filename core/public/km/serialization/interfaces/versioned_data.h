//!
//! \file   km/serialization/interfaces/versioned_data.h
//! \author KanjiMachine
//! \brief  Serialization of data with version information.
//!

#pragma once

// C++
#include <cstddef>
#include <type_traits>

#include "../traits.h"

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! \brief Interface for serialization of versioned data.
//! \details Archives MAY implement native support for this interface in order to customize and/or optimize the serialization of versioned data.
class versioned_data
{
public:
	virtual ~versioned_data() noexcept {}

	//! \brief Serialize version information.
	//! \details Version information MUST be serialized BEFORE the data.
	//! \param t_archive The archive that will process the version information; usually it's the same archive processing this object, but it's not mandatory.
	virtual void serialize_version(archive& t_archive) = 0;

	//! \brief Serialize the versioned data.
	//! \details The versioned data MUST be serialized AFTER version information.
	//! \param t_archive The archive that will process the versioned data; usually it's the same archive processing this object, but it's not mandatory.
	virtual void serialize_data(archive& t_archive) = 0;
};

//! \brief Fallback serialization function used if the archive doesn't handle the versioned data interface.
//! \param t_archive The archive to serialize through.
//! \param t_data The versioned data to serialize.
KM_SERIALIZATION_API void serialize(archive& t_archive, versioned_data& t_data);

//! \brief Generate a decorator that serializes versioned data.
//! \param t_current_version The current data version, used for output serialization.
//! \param t_serialize_data_callback A callable object that serializes the versioned data and receives the actual version info as additional parameter (the current version on output;
//!        the restored version on input); the callable will be invoked with the archive as first parameter and the version value as the second one.
//! \return An implementation-defined object to pass to archive::operator().
template<typename Version, typename SerializeDataCallback, std::enable_if_t<std::is_invocable_v<SerializeDataCallback, archive&, Version>>* = nullptr>
auto as_versioned_data(Version t_current_version, SerializeDataCallback&& t_serialize_data_callback);

}

KM_SERIALIZATION_DISABLE_CONST((km::serialization::versioned_data))

#include "versioned_data.inl"
