//!
//! @file   Types/Enum.cc
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for enumeration types.
//!

#include "Types/Enum.h"

// C++
#include <cctype>
#include <unordered_map>

namespace km::serialization
{
namespace detail_serialization
{
struct EnumeratorProviderInfo
{
	std::unique_ptr<IEnumeratorProvider> pProvider;
	std::size_t priority;
};

static auto& GetEnumeratorProvidersMap()
{
	static std::unordered_map<TypeId, EnumeratorProviderInfo> s_enumeratorProviders;
	return s_enumeratorProviders;
}
}

bool EnumeratorInfo::IsValid() const
{
	if ((pValue == nullptr) || name.IsEmpty())
	{
		return false;
	}

	char c = name[0];
	if (!std::isalpha(c) && (c != '_'))
	{
		return false;
	}

	for (std::size_t i = 1, count = name.GetSize(); i < count; ++i)
	{
		c = name[i];
		if (!std::isalnum(c) && (c != '_'))
		{
			return false;
		}
	}

	return true;
}

EnumeratorProviderRegistration::EnumeratorProviderRegistration(TypeId t_enumTypeId, std::unique_ptr<IEnumeratorProvider> t_pProvider, std::size_t t_priority) :
	m_enumTypeId{},
	m_priority{}
{
	if (t_enumTypeId.IsValid() && t_pProvider)
	{
		auto it = detail_serialization::GetEnumeratorProvidersMap().find(t_enumTypeId);
		bool const notFound = (it == detail_serialization::GetEnumeratorProvidersMap().end());
		if (notFound || (it->second.priority < t_priority))
		{
			// Register the provider.
			if (notFound)
			{
				it = detail_serialization::GetEnumeratorProvidersMap().emplace(t_enumTypeId, detail_serialization::EnumeratorProviderInfo{}).first;
			}
			it->second.pProvider = std::move(t_pProvider);
			it->second.priority = t_priority;
			m_enumTypeId = t_enumTypeId;
			m_priority = t_priority;
		}
	}
}

EnumeratorProviderRegistration::~EnumeratorProviderRegistration()
{
	if (m_enumTypeId.IsValid())
	{
		auto const it = detail_serialization::GetEnumeratorProvidersMap().find(m_enumTypeId);
		if ((it != detail_serialization::GetEnumeratorProvidersMap().end()) && (it->second.priority == m_priority))
		{
			// Unregister the provider.
			detail_serialization::GetEnumeratorProvidersMap().erase(it);
		}
	}
}

IEnumeratorProvider const* EnumeratorProviderProxyFeatures::QueryProvider(TypeId t_enumTypeId) noexcept
{
	auto const it = detail_serialization::GetEnumeratorProvidersMap().find(t_enumTypeId);
	if (it != detail_serialization::GetEnumeratorProvidersMap().end())
	{
		return it->second.pProvider.get();
	}

	return nullptr;
}
}
