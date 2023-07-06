//!
//! @file   km/serialization/interfaces/versioned_data.h
//! @author KanjiMachine
//! @brief  Serialization of data with version information.
//!

#pragma once

#include "versioned_data.h"

#include "../archive.h"

namespace km::serialization
{
namespace detail_serialization
{
template<typename TVersion, typename TFnSerializeData>
class VersionedData : public IVersionedData
{
public:
	explicit VersionedData(TVersion&& t_currentVersion, TFnSerializeData&& t_fnSerializeData) noexcept(std::is_nothrow_move_assignable_v<TVersion> && std::is_nothrow_move_assignable_v<TFnSerializeData>) :
		m_version{ std::move(t_currentVersion) },
		m_fnSerializeData{ std::move(t_fnSerializeData) }
	{
	}

	// IVersionedData
	virtual void SerializeVersion(IArchive& t_archive) override
	{
		t_archive(m_version);
	}

	virtual void SerializeData(IArchive& t_archive) override
	{
		m_fnSerializeData(t_archive, m_version);
	}
	// ~IVersionedData

private:
	TVersion m_version;
	TFnSerializeData m_fnSerializeData;
};
}

inline IVersionedData::~IVersionedData() noexcept
{
}

template<typename TVersion, typename TFnSerializeData, typename>
auto versionedData(TVersion t_currentVersion, TFnSerializeData&& t_fnSerializeData)
{
	return detail_serialization::VersionedData{ std::move(t_currentVersion), std::move(t_fnSerializeData) };
}
}

template<typename TVersion, typename TFnSerializeData>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_serialization::VersionedData<TVersion, TFnSerializeData>), (km::serialization::IVersionedData))
