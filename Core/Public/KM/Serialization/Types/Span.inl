//!
//! @file   KM/Serialization/Types/Span.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::Span.
//!

#pragma once

#include "Span.h"

#include "../Archive.h"
#include "../Interfaces/Container.h"

namespace km::serialization
{
namespace detail_serialization
{
template<typename TElement>
class Span : public IContainer
{
public:
	using Type = km::Span<TElement>;
	using Iterator = typename Type::iterator;

public:
	explicit Span(Type& t_container, IArchive& t_archive, bool t_includeSize) :
		IContainer{ t_includeSize },
		m_container{ t_container },
		m_archive{ t_archive },
		m_it{ t_container.GetBeginIterator() }
	{
	}

	// IContainer
	virtual std::size_t GetSize() const noexcept
	{
		return m_container.GetSize();
	}

	virtual bool Resize(std::size_t t_newSize)
	{
		if (!IncludeSize() || !m_archive.IsInput())
		{
			return false;
		}

		// Spans cannot be resized, so we expect the new size to match the current one.
		return m_container.GetSize() == t_newSize;
	}

	virtual bool SerializeNextElement()
	{
		if (m_it == m_container.GetEndIterator())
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
};

template<typename TElement, bool KIsConst>
class SpanNoSize
{
	using ContainerType = km::Span<TElement>;

public:
	using Type = std::conditional_t<KIsConst, ContainerType const, ContainerType>;

public:
	explicit SpanNoSize(Type& t_container) :
		m_container{ t_container }
	{
	}

	bool Serialize(IArchive& t_archive)
	{
		if constexpr (KIsConst)
		{
			// Prevent input serialization of const array.
			if (t_archive.IsInput())
			{
				return false;
			}
		}

		return t_archive(static_cast<IContainer&&>(Span{ const_cast<ContainerType&>(m_container), t_archive, false }));
	}

private:
	Type& m_container;
};
}

template<typename TElement>
bool serialize(IArchive& t_archive, Span<TElement>& t_object)
{
	return t_archive(static_cast<IContainer&&>(detail_serialization::Span{ t_object, t_archive, true }));
}

template<typename TElement>
auto omitSize(Span<TElement>& t_object)
{
	return detail_serialization::SpanNoSize<TElement, false>{ t_object };
}

template<typename TElement>
auto omitSize(Span<TElement> const& t_object)
{
	return detail_serialization::SpanNoSize<TElement, true>{ t_object };
}

template<typename TElement>
auto omitSize(Span<TElement>&& t_object)
{
	return omitSize(t_object);
}
}
