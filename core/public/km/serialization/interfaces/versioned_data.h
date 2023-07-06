//!
//! @file   km/serialization/interfaces/versioned_data.h
//! @author KanjiMachine
//! @brief  Serialization of data with version information.
//!

#pragma once

#include "../traits.h"

// C++
#include <cstddef>
#include <type_traits>

namespace km::serialization
{
struct IArchive;
}

namespace km::serialization
{
//! @brief Interface for serialization of versioned data.
//! Archives MAY implement native support for this interface in order to customize and/or optimize the serialization of versioned data.
struct IVersionedData
{
	virtual ~IVersionedData() noexcept;

	//! @brief Serialize version information.
	//! Version information MUST be serialized BEFORE the data.
	//! @param t_archive The archive that will process the version information; usually it's the same archive processing this object, but it's not mandatory.
	virtual void SerializeVersion(IArchive& t_archive) = 0;

	//! @brief Serialize the versioned data.
	//! The versioned data MUST be serialized AFTER version information.
	//! @param t_archive The archive that will process the versioned data; usually it's the same archive processing this object, but it's not mandatory.
	virtual void SerializeData(IArchive& t_archive) = 0;
};

KM_SERIALIZATION_API void serialize(IArchive& t_archive, IVersionedData& t_object);

//! @brief Generate a decorator that serializes versioned data.
//! @param t_currentVersion The current data version, used for output serialization.
//! @param t_fnSerializeData A callable object that serializes the versioned data and receives the actual version info as additional parameter (the current version on output;
//!        the restored version on input); the callable will be invoked with the archive as first parameter and the version value as the second one.
//! @return An implementation-defined object to pass to IArchive::operator().
template<typename TVersion, typename TFnSerializeData, typename = std::enable_if_t<std::is_invocable_v<TFnSerializeData, IArchive&, TVersion>>>
auto versionedData(TVersion t_currentVersion, TFnSerializeData&& t_fnSerializeData);
}

KM_SERIALIZATION_DISABLE_CONST((km::serialization::IVersionedData))

#include "versioned_data.inl"
