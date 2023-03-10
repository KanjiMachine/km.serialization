//!
//! @file   KM/Serialization/Types/StdVector.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::vector.
//!

#pragma once

#include "StdVector.h"

#include "../Archive.h"
#include "../Context.h"
#include "../Contexts/Factory.h"
#include "../Interfaces/Container.h"

// C++
#include <optional>

namespace km::serialization
{
namespace detail_serialization
{
template<typename TElement, typename TAllocator>
class StdVector : public IContainer
{
public:
	using Type = std::vector<TElement, TAllocator>;
	using Iterator = typename Type::iterator;

public:
	explicit StdVector(Type& t_container, IArchive& t_archive, bool t_includeSize) :
		IContainer{ t_includeSize },
		m_container{ t_container },
		m_archive{ t_archive },
		m_it{ t_container.begin() },
		m_factoryContext{}
	{
		if constexpr (!std::is_default_constructible_v<TElement>)
		{
			if (m_archive.IsInput())
			{
				m_factoryContext.emplace(m_archive);
			}
		}
	}

	// IContainer
	virtual std::size_t GetSize() const noexcept
	{
		return m_container.size();
	}

	virtual bool Resize(std::size_t t_newSize)
	{
		if (!IncludeSize() || !m_archive.IsInput())
		{
			return false;
		}

		if constexpr (std::is_default_constructible_v<TElement>)
		{
			m_container.resize(t_newSize);
		}
		else
		{
			if (!m_factoryContext.has_value())
			{
				return false;
			}

			Factory<TElement> const* const pFactory = (*m_factoryContext).GetContext();
			if ((pFactory == nullptr) || !pFactory->IsValid())
			{
				// No valid factory available.
				return false;
			}

			m_container.resize(t_newSize, pFactory->Create());
		}

		// The iterator might have been invalidated, so get a fresh one.
		m_it = m_container.begin();
		return true;
	}

	virtual bool SerializeNextElement()
	{
		if (m_it == m_container.end())
		{
			// No more elements.
			return false;
		}

		return m_archive(*(m_it++));
	}
	// ~IContainer

private:
	Type& m_container;
	IArchive& m_archive;
	Iterator m_it;
	std::optional<ExclusiveContextAccess<Factory<TElement> const>> m_factoryContext;
};

template<typename TElement, typename TAllocator, bool KIsConst>
class StdVectorNoSize
{
	using ContainerType = std::vector<TElement, TAllocator>;

public:
	using Type = std::conditional_t<KIsConst, ContainerType const, ContainerType>;

public:
	explicit StdVectorNoSize(Type& t_container) :
		m_container{ t_container }
	{
	}

	bool Serialize(IArchive& t_archive)
	{
		if constexpr (KIsConst)
		{
			// Prevent input serialization of const vector.
			if (t_archive.IsInput())
			{
				return false;
			}
		}

		return t_archive(static_cast<IContainer&&>(StdVector{ const_cast<ContainerType&>(m_container), t_archive, false }));
	}

private:
	Type& m_container;
};
}

template<typename TElement, typename TAllocator>
bool serialize(IArchive& t_archive, std::vector<TElement, TAllocator>& t_object)
{
	return t_archive(static_cast<IContainer&&>(detail_serialization::StdVector{ t_object, t_archive, true }));
}

template<typename TElement, typename TAllocator>
auto omitSize(std::vector<TElement, TAllocator>& t_object)
{
	return detail_serialization::StdVectorNoSize<TElement, TAllocator, false>{ t_object };
}

template<typename TElement, typename TAllocator>
auto omitSize(std::vector<TElement, TAllocator> const& t_object)
{
	return detail_serialization::StdVectorNoSize<TElement, TAllocator, true>{ t_object };
}

template<typename TElement, typename TAllocator>
auto omitSize(std::vector<TElement, TAllocator>&& t_object)
{
	return omitSize(t_object);
}
}
