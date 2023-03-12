//!
//! @file   KM/Serialization/Interfaces/KeyValuePair.inl
//! @author KanjiMachine
//! @brief  Key-value pair serialization.
//!

#pragma once

#include "KeyValuePair.h"

#include "../Archive.h"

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

	void Serialize(IArchive& t_archive)
	{
		t_archive(static_cast<IKeyValuePair&>(*this));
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
