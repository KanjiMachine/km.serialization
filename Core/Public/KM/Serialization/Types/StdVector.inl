//!
//! @file   KM/Serialization/Types/StdVector.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::vector.
//!

#pragma once

#include "StdVector.h"

#include "../IArchive.h"
#include "../Container.h"
#include "../Context.h"
#include "../Factory.h"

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
	using Vector = std::vector<TElement, TAllocator>;
	using Iterator = typename Vector::iterator;

public:
	explicit StdVector(Vector& t_vector, IArchive& t_archive, bool t_includeSize) :
		IContainer{ t_includeSize },
		m_vector{ t_vector },
		m_archive{ t_archive },
		m_it{ t_vector.begin() },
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
		return m_vector.size();
	}

	virtual bool Resize(std::size_t t_newSize)
	{
		if (!IncludeSize() || !m_archive.IsInput())
		{
			return false;
		}

		if constexpr (std::is_default_constructible_v<TElement>)
		{
			m_vector.resize(t_newSize);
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

			m_vector.resize(t_newSize, pFactory->Create());
		}

		// The iterator might have been invalidated, so get a fresh one.
		m_it = m_vector.begin();
		return true;
	}

	virtual bool SerializeNextElement()
	{
		if (m_it == m_vector.end())
		{
			// No more elements.
			return false;
		}

		return m_archive(*(m_it++));
	}
	// ~IContainer

private:
	Vector& m_vector;
	IArchive& m_archive;
	Iterator m_it;
	std::optional<ExclusiveContextAccess<Factory<TElement> const>> m_factoryContext;
};

template<typename TElement, typename TAllocator>
class StdVectorNoSize
{
public:
	using Vector = std::vector<TElement, TAllocator>;

public:
	explicit StdVectorNoSize(Vector& t_object) :
		m_object{ t_object },
		m_isConst{ false }
	{
	}

	explicit StdVectorNoSize(Vector const& t_object) :
		m_object{ const_cast<Vector&>(t_object) },
		m_isConst{ true }
	{
	}

	bool Serialize(IArchive& t_archive)
	{
		// Prevent input serialization of const vector.
		if (m_isConst && t_archive.IsInput())
		{
			return false;
		}

		return t_archive(static_cast<IContainer&&>(StdVector{ m_object, t_archive, false }));
	}

private:
	Vector& m_object;
	bool m_isConst;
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
	return detail_serialization::StdVectorNoSize{ t_object };
}

template<typename TElement, typename TAllocator>
auto omitSize(std::vector<TElement, TAllocator> const& t_object)
{
	return detail_serialization::StdVectorNoSize{ t_object };
}
}
