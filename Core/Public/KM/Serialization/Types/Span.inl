//!
//! @file   KM/Serialization/Types/Span.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::Span.
//!

#pragma once

#include "Span.h"

#include "../Archive.h"
#include "../Error.h"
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
	explicit Span(Type& t_container, bool t_includeSize) noexcept :
		IContainer{ EFeature::IncludeSize * t_includeSize },
		m_container{ t_container },
		m_it{ t_container.GetBeginIterator() }
	{
	}

	// IContainer
	virtual std::size_t GetSize() const noexcept override
	{
		return m_container.GetSize();
	}

	virtual void Resize(std::size_t /*t_newSize*/) override
	{
		throw LogicError{ "km::Span cannot be resized." };
	}

	virtual void SerializeNextElement(IArchive& t_archive) override
	{
		if (m_it == m_container.GetEndIterator())
		{
			throw RuntimeError{ "Attempting to serialize more elements than available in the span." };
		}

		t_archive(*(m_it++));
	}
	// ~IContainer

private:
	Type& m_container;
	Iterator m_it;
};

template<typename TElement, bool KIsConst>
class SpanNoSize
{
	using ContainerType = km::Span<TElement>;

public:
	using Type = std::conditional_t<KIsConst, ContainerType const, ContainerType>;

public:
	explicit SpanNoSize(Type& t_container) noexcept :
		m_container{ t_container }
	{
	}

	void Serialize(IArchive& t_archive)
	{
		if constexpr (KIsConst)
		{
			// Prevent input serialization of const span.
			if (t_archive.IsInput())
			{
				throw LogicError{ "Const span cannot be restored." };
			}
		}

		t_archive(Span{ const_cast<ContainerType&>(m_container), false });
	}

private:
	Type& m_container;
};
}

template<typename TElement>
void serialize(IArchive& t_archive, Span<TElement>& t_object)
{
	t_archive(detail_serialization::Span{ t_object, true });
}

template<typename TElement>
auto omitSize(Span<TElement>& t_object) noexcept
{
	return detail_serialization::SpanNoSize<TElement, false>{ t_object };
}

template<typename TElement>
auto omitSize(Span<TElement> const& t_object) noexcept
{
	return detail_serialization::SpanNoSize<TElement, true>{ t_object };
}

template<typename TElement>
auto omitSize(Span<TElement>&& t_object) noexcept
{
	return omitSize(t_object);
}
}

template<typename TElement>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_serialization::Span<TElement>), (km::serialization::IContainer))
