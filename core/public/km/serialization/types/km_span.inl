//!
//! @file   km/serialization/types/km_span.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::Span.
//!

#pragma once

#include "km_span.h"

#include "../archive.h"
#include "../error_helpers.h"
#include "../interfaces/container.h"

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
		throw error_helpers::cannotResize<Type>();
	}

	virtual void SerializeNextElement(IArchive& t_archive) override
	{
		if (m_it == m_container.GetEndIterator())
		{
			throw error_helpers::tooManyElements<Type>(m_container.GetSize());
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
				throw error_helpers::cannotRestoreConstObject<Type>();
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
