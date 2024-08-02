//!
//! \file   km/serialization/interfaces/key_value_pair.inl
//! \author KanjiMachine
//! \brief  Key-value pair serialization.
//!

#pragma once

#include "key_value_pair.h"

#include "../archive.h"

namespace km::serialization
{

namespace detail_key_value_pair
{

template<typename Key, typename Value>
class _impl : public key_value_pair
{
public:
	explicit _impl(Key& t_key, Value& t_value) noexcept :
		m_key{ t_key },
		m_value{ t_value }
	{
	}

	// key_value_pair
	virtual void serialize_key(archive& t_archive) override
	{
		t_archive(m_key);
	}

	virtual void serialize_value(archive& t_archive) override
	{
		t_archive(m_value);
	}
	// ~key_value_pair

private:
	Key& m_key;
	Value& m_value;
};

}

template<typename Key, typename Value>
auto as_key_value_pair(Key&& t_key, Value&& t_value) noexcept
{
	return detail_key_value_pair::_impl{ t_key, t_value };
}

}

template<typename Key, typename Value>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_key_value_pair::_impl<Key, Value>), (km::serialization::key_value_pair))
