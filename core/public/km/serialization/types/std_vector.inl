//!
//! @file   km/serialization/types/std_vector.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::vector.
//!

#pragma once

#include "std_vector.h"

#include "../archive.h"
#include "../context.h"
#include "../contexts/factory.h"
#include "../error_helpers.h"
#include "../interfaces/container.h"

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
	explicit StdVector(Type& t_container, std::size_t t_size, IArchive& t_archive, bool t_includeSize) :
		IContainer{ EFeature::IncludeSize * t_includeSize },
		m_container{ t_container },
		m_canResize{ t_includeSize && t_archive.IsInput() },
		m_it{ t_container.begin() },
		m_factoryContext{},
		m_pFactory{}
	{
		if (t_archive.IsInput())
		{
			if constexpr (!std::is_default_constructible_v<TElement>)
			{
				// We need a factory context in order to construct the new elements upon resize.
				m_factoryContext.emplace(t_archive);
				if (!m_factoryContext.has_value())
				{
					throw error_helpers::missingContainerElementFactoryContext<Type, TElement>();
				}

				// Ensure that we got a valid factory context. We won't check this again.
				m_pFactory = (*m_factoryContext).GetContext();
				if ((m_pFactory == nullptr) || !m_pFactory->IsValid())
				{
					throw error_helpers::invalidContainerElementFactoryContext<Type, TElement>();
				}
			}

			// Apply the requested size.
			SetSize(t_size);
		}
	}

	void SetSize(std::size_t t_newSize)
	{
		// Skip if the vector has the correct size.
		if (m_container.size() != t_newSize)
		{
			if constexpr (std::is_default_constructible_v<TElement>)
			{
				m_container.resize(t_newSize);
			}
			else
			{
				m_container.resize(t_newSize, m_pFactory->Create());
			}

			// The iterator might have been invalidated, so get a fresh one.
			m_it = m_container.begin();
		}
	}

	// IContainer
	virtual std::size_t GetSize() const noexcept override
	{
		return m_container.size();
	}

	virtual void Resize(std::size_t t_newSize) override
	{
		if (!m_canResize)
		{
			throw error_helpers::instanceCannotBeResized<Type>();
		}

		SetSize(t_newSize);
	}

	virtual void SerializeNextElement(IArchive& t_archive) override
	{
		if (m_it == m_container.end())
		{
			throw error_helpers::tooManyElements<Type>(m_container.size());
		}

		t_archive(*(m_it++));
	}
	// ~IContainer

private:
	Type& m_container;
	bool m_canResize;
	Iterator m_it;
	std::optional<ExclusiveContextAccess<Factory<TElement> const>> m_factoryContext;
	Factory<TElement> const* m_pFactory;
};

template<typename TElement, typename TAllocator, bool KIsConst>
class StdVectorNoSize
{
	using ContainerType = std::vector<TElement, TAllocator>;

public:
	using Type = std::conditional_t<KIsConst, ContainerType const, ContainerType>;

public:
	explicit StdVectorNoSize(Type& t_container, std::size_t t_expectedSize) noexcept :
		m_container{ t_container },
		m_expectedSize{ t_expectedSize }
	{
	}

	void Serialize(IArchive& t_archive)
	{
		if constexpr (KIsConst)
		{
			// Prevent input serialization of const vector.
			if (t_archive.IsInput())
			{
				throw error_helpers::cannotRestoreConstObject<Type>();
			}
		}

		t_archive(StdVector{ const_cast<ContainerType&>(m_container), m_expectedSize, t_archive, false });
	}

private:
	Type& m_container;
	std::size_t m_expectedSize;
};
}

template<typename TElement, typename TAllocator>
void serialize(IArchive& t_archive, std::vector<TElement, TAllocator>& t_object)
{
	t_archive(detail_serialization::StdVector{ t_object, t_object.size(), t_archive, true });
}

template<typename TElement, typename TAllocator>
auto omitSize(std::vector<TElement, TAllocator>& t_object, std::size_t t_size) noexcept
{
	return detail_serialization::StdVectorNoSize<TElement, TAllocator, false>{ t_object, t_size };
}

template<typename TElement, typename TAllocator>
auto omitSize(std::vector<TElement, TAllocator> const& t_object, std::size_t t_size) noexcept
{
	return detail_serialization::StdVectorNoSize<TElement, TAllocator, true>{ t_object, t_size };
}

template<typename TElement, typename TAllocator>
auto omitSize(std::vector<TElement, TAllocator>&& t_object, std::size_t t_size) noexcept
{
	return omitSize(t_object, t_size);
}
}

template<typename TElement, typename TAllocator>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_serialization::StdVector<TElement, TAllocator>), (km::serialization::IContainer))
