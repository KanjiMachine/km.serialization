//!
//! \file   types/enum.cc
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for enumeration types.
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
	enumerator_provider const* provider = nullptr;
	std::size_t priority = 0;
};

static auto& _get_enumerator_providers_map()
{
	static std::unordered_map<type_id, _enumerator_provider_info> enumerator_providers_map;
	return enumerator_providers_map;
}

}

enumerator_provider const* find_enumerator_provider(type_id t_enum_type_id) noexcept
{
	auto& providers_map = detail_enum::_get_enumerator_providers_map();
	auto const it = providers_map.find(t_enum_type_id);
	if (it != providers_map.cend())
	{
		return it->second.provider;
	}
	return nullptr;
}

bool register_enumerator_provider(type_id t_enum_type_id, std::size_t t_priority, enumerator_provider const* t_provider)
{
	if (t_enum_type_id.is_valid() && t_provider)
	{
		auto& providers_map = detail_enum::_get_enumerator_providers_map();
		auto const it = providers_map.try_emplace(t_enum_type_id).first;
		if ((it->second.provider == nullptr) || (it->second.priority < t_priority))
		{
			// Register the provider.
			it->second.provider = t_provider;
			it->second.priority = t_priority;
			return true;
		}
	}
	return false;
}

void unregister_enumerator_provider(type_id t_enum_type_id, enumerator_provider const* t_provider)
{
	if (t_enum_type_id.is_valid())
	{
		auto& providers_map = detail_enum::_get_enumerator_providers_map();
		auto const it = providers_map.find(t_enum_type_id);
		if ((it != providers_map.cend()) && (it->second.provider == t_provider))
		{
			providers_map.erase(it);
		}
	}
}

}
