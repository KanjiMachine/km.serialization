//!
//! \file   km/serialization/interfaces/versioned_data.h
//! \author KanjiMachine
//! \brief  Serialization of data with version information.
//!

#pragma once

#include "versioned_data.h"

#include "../archive.h"

namespace km::serialization
{

namespace detail_versioned_data
{

template<typename Version, typename SerializeDataCallback>
class _impl : public versioned_data
{
public:
	explicit _impl(Version&& t_current_version, SerializeDataCallback&& t_serialize_data_callback) noexcept(std::is_nothrow_move_assignable_v<Version> && std::is_nothrow_move_assignable_v<SerializeDataCallback>) :
		m_version{ std::move(t_current_version) },
		m_serialize_data_callback{ std::move(t_serialize_data_callback) }
	{
	}

	// versioned_data
	virtual void serialize_version(archive& t_archive) override
	{
		t_archive(m_version);
	}

	virtual void serialize_data(archive& t_archive) override
	{
		m_serialize_data_callback(t_archive, m_version);
	}
	// ~versioned_data

private:
	Version m_version;
	SerializeDataCallback m_serialize_data_callback;
};

}

template<typename Version, typename SerializeDataCallback, std::enable_if_t<std::is_invocable_v<SerializeDataCallback, archive&, Version>>*>
auto as_versioned_data(Version t_current_version, SerializeDataCallback&& t_serialize_data_callback)
{
	return detail_versioned_data::_impl{ std::move(t_current_version), std::move(t_serialize_data_callback) };
}

}

template<typename Version, typename SerializeDataCallback>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_versioned_data::_impl<Version, SerializeDataCallback>), (km::serialization::versioned_data))
