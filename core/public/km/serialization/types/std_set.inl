//!
//! @file   km/serialization/types/std_set.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::set.
//!

#pragma once

#include "std_set.h"

#include "../archive.h"
#include "../context.h"
#include "../contexts/factory.h"
#include "../error_helpers.h"
#include "../interfaces/container.h"

// KM.Common
#include <KM/Traits.h>

// C++
#include <optional>
#include <type_traits>

namespace km::serialization
{
namespace detail_serialization
{
template<typename TElement, typename TComparator, typename TAllocator>
class StdSetSave : public IContainer
{
public:
	using Type = std::set<TElement, TComparator, TAllocator>;
	using ConstIterator = typename Type::const_iterator;

public:
	explicit StdSetSave(Type const& t_container, bool t_includeSize) noexcept :
		IContainer{ EFeature::IncludeSize * t_includeSize },
		m_container{ t_container },
		m_it{ t_container.cbegin() }
	{
	}

	// IContainer
	virtual std::size_t GetSize() const noexcept override
	{
		return m_container.size();
	}

	virtual void Resize(std::size_t t_newSize) override
	{
		throw error_helpers::cannotResize<Type>();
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
	Type const& m_container;
	ConstIterator m_it;
};

template<typename TElement, typename TComparator, typename TAllocator>
class StdSetRestore : public IContainer
{
public:
	using Type = std::set<TElement, TComparator, TAllocator>;
	using Iterator = typename Type::iterator;

public:
	explicit StdSetRestore(Type& t_container, std::size_t t_size, IArchive& t_archive, bool t_includeSize) :
		IContainer{ EFeature::IncludeSize * t_includeSize },
		m_container{ t_container },
		m_size{},
		m_currentIndex{},
		m_canResize{ t_includeSize },
		m_it{},
		m_factoryContext{},
		m_pFactory{}
	{
		SetSize(t_size);
		if constexpr (!std::is_default_constructible_v<TElement>)
		{
			// We need a factory context in order to construct the new elements.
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
	}

	//! @brief Set the size of the container.
	//! It also resets the internal state.
	//! @param t_newSize The new size.
	void SetSize(std::size_t t_newSize)
	{
		m_size = t_newSize;
		m_currentIndex = 0;
		// The container is cleared. The elements will be created on the fly and then placed in the container.
		m_container.clear();
		m_it = m_container.begin();
	}

	//! @brief Create a new element to be serialized and placed in the set.
	//! @return A new element.
	TElement CreateElement()
	{
		if constexpr (std::is_default_constructible_v<TElement>)
		{
			return TElement{};
		}
		else
		{
			return m_pFactory->Create();
		}
	}

	// IContainer
	virtual std::size_t GetSize() const noexcept override
	{
		return m_size;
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
		if (m_currentIndex >= m_size)
		{
			throw error_helpers::tooManyElements<Type>(m_size);
		}
		++m_currentIndex;

		// Restore the element.
		TElement newElement = CreateElement();
		t_archive(newElement);

		// Add it to the set.
		std::size_t const beforeInsert = m_container.size();
		if constexpr (std::is_move_constructible_v<TElement>)
		{
			m_it = m_container.insert(m_it, std::move(newElement));
		}
		else if constexpr (std::is_copy_constructible_v<TElement>)
		{
			m_it = m_container.insert(m_it, newElement);
		}
		else
		{
			static_assert(traits::kStaticError<TElement>, "Restoring std::set<TElement, ...> requires TElement to be move- or copy-constructible.");
		}
		std::size_t const afterInsert = m_container.size();
		if (afterInsert != (beforeInsert + 1))
		{
			// Insertion failed.
			throw error_helpers::duplicateElement<Type>();
		}
	}
	// ~IContainer

private:
	Type& m_container;
	std::size_t m_size;
	std::size_t m_currentIndex;
	bool m_canResize;
	Iterator m_it;
	std::optional<ExclusiveContextAccess<Factory<TElement> const>> m_factoryContext;
	Factory<TElement> const* m_pFactory;
};

template<typename TElement, typename TComparator, typename TAllocator, bool KIsConst>
class StdSetNoSize
{
	using ContainerType = std::set<TElement, TComparator, TAllocator>;

public:
	using Type = std::conditional_t<KIsConst, ContainerType const, ContainerType>;

public:
	explicit StdSetNoSize(Type& t_container, std::size_t t_size) noexcept :
		m_container{ t_container },
		m_size{ t_size }
	{
	}

	void Save(IArchive& t_archive) const
	{
		if (m_size != m_container.size())
		{
			throw error_helpers::wrongSizeOnSave<Type>(m_container.size(), m_size);
		}

		t_archive(detail_serialization::StdSetSave{ m_container, false });
	}

	void Restore(IArchive& t_archive)
	{
		if constexpr (KIsConst)
		{
			throw error_helpers::cannotRestoreConstObject<Type>();
		}
		else
		{
			t_archive(detail_serialization::StdSetRestore{ m_container, m_size, t_archive, false });
		}
	}

private:
	Type& m_container;
	std::size_t m_size;
};
}

template<typename TElement, typename TComparator, typename TAllocator>
void save(IArchive& t_archive, std::set<TElement, TComparator, TAllocator> const& t_object)
{
	t_archive(detail_serialization::StdSetSave{ t_object, true });
}

template<typename TElement, typename TComparator, typename TAllocator>
void restore(IArchive& t_archive, std::set<TElement, TComparator, TAllocator>& t_object)
{
	t_archive(detail_serialization::StdSetRestore{ t_object, t_object.size(), t_archive, true });
}

template<typename TElement, typename TComparator, typename TAllocator>
auto omitSize(std::set<TElement, TComparator, TAllocator>& t_object, std::size_t t_size) noexcept
{
	return detail_serialization::StdSetNoSize<TElement, TComparator, TAllocator, false>{ t_object, t_size };
}

template<typename TElement, typename TComparator, typename TAllocator>
auto omitSize(std::set<TElement, TComparator, TAllocator> const& t_object, std::size_t t_size) noexcept
{
	return detail_serialization::StdSetNoSize<TElement, TComparator, TAllocator, true>{ t_object, t_size };
}

template<typename TElement, typename TComparator, typename TAllocator>
auto omitSize(std::set<TElement, TComparator, TAllocator>&& t_object, std::size_t t_size) noexcept
{
	return omitSize(t_object, t_size);
}
}

template<typename TElement, typename TComparator, typename TAllocator>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_serialization::StdSetSave<TElement, TComparator, TAllocator>), (km::serialization::IContainer))

template<typename TElement, typename TComparator, typename TAllocator>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_serialization::StdSetRestore<TElement, TComparator, TAllocator>), (km::serialization::IContainer))
