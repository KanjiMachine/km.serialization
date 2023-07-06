//!
//! @file   km/serialization/interfaces/key_value_pair.inl
//! @author KanjiMachine
//! @brief  Key-value pair serialization.
//!

#pragma once

#include "key_value_pair.h"

#include "../archive.h"

namespace km::serialization
{
namespace detail_serialization
{
template<typename TKey, typename TValue>
class KeyValuePair : public IKeyValuePair
{
public:
	explicit KeyValuePair(TKey& t_key, TValue& t_value) noexcept :
		m_key{ t_key },
		m_value{ t_value }
	{
	}

	// IKeyValuePair
	virtual void SerializeKey(IArchive& t_archive) override
	{
		t_archive(m_key);
	}

	virtual void SerializeValue(IArchive& t_archive) override
	{
		t_archive(m_value);
	}
	// ~IKeyValuePair

private:
	TKey& m_key;
	TValue& m_value;
};
}

inline IKeyValuePair::~IKeyValuePair() noexcept
{
}

template<typename TKey, typename TValue>
auto bindKeyValuePair(TKey&& t_key, TValue&& t_value) noexcept
{
	return detail_serialization::KeyValuePair{ t_key, t_value };
}
}

template<typename TKey, typename TValue>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_serialization::KeyValuePair<TKey, TValue>), (km::serialization::IKeyValuePair))
