//!
//! @file   types/enum.cc
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for enumeration types.
//!

#include "types/enum.h"

// C++
#include <cctype>
#include <unordered_map>

namespace km::serialization
{

namespace detail_enum
{

struct _enumerator_provider_info
{
	std::unique_ptr<enumerator_provider> provider;
	std::size_t priority;
};

static auto& _get_enumerator_providers_map()
{
	static std::unordered_map<type_id, _enumerator_provider_info> enumerator_providers_map;
	return enumerator_providers_map;
}

}

bool enumerator_info::is_valid() const
{
	if ((value == nullptr) || name.is_empty())
	{
		return false;
	}

	char c = name[0];
	if (!std::isalpha(c) && (c != '_'))
	{
		return false;
	}

	for (std::size_t i = 1, count = name.get_size(); i < count; ++i)
	{
		c = name[i];
		if (!std::isalnum(c) && (c != '_'))
		{
			return false;
		}
	}

	return true;
}

enumerator_provider_registration::enumerator_provider_registration(type_id t_enum_type_id, std::unique_ptr<enumerator_provider> t_provider, std::size_t t_priority) :
	m_enum_type_id{},
	m_priority{}
{
	if (t_enum_type_id.is_valid() && t_provider)
	{
		auto it = detail_enum::_get_enumerator_providers_map().find(t_enum_type_id);
		bool const not_found = (it == detail_enum::_get_enumerator_providers_map().end());
		if (not_found || (it->second.priority < t_priority))
		{
			// Register the provider.
			if (not_found)
			{
				it = detail_enum::_get_enumerator_providers_map().emplace(t_enum_type_id, detail_enum::_enumerator_provider_info{}).first;
			}
			it->second.provider = std::move(t_provider);
			it->second.priority = t_priority;
			m_enum_type_id = t_enum_type_id;
			m_priority = t_priority;
		}
	}
}

enumerator_provider_registration::~enumerator_provider_registration()
{
	if (m_enum_type_id.is_valid())
	{
		auto const it = detail_enum::_get_enumerator_providers_map().find(m_enum_type_id);
		if ((it != detail_enum::_get_enumerator_providers_map().end()) && (it->second.priority == m_priority))
		{
			// Unregister the provider.
			detail_enum::_get_enumerator_providers_map().erase(it);
		}
	}
}

enumerator_provider const* _enumerator_provider_proxy_features::query_provider(type_id t_enum_type_id) noexcept
{
	auto const it = detail_enum::_get_enumerator_providers_map().find(t_enum_type_id);
	if (it != detail_enum::_get_enumerator_providers_map().end())
	{
		return it->second.provider.get();
	}

	return nullptr;
}

}
