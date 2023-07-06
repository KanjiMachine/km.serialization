//!
//! @file   km/serialization/types/std_array.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::array.
//!

#pragma once

#include "std_array.h"

#include "../archive.h"
#include "../error_helpers.h"
#include "../interfaces/container.h"

namespace km::serialization
{
namespace detail_serialization
{
template<typename TElement, std::size_t KSize>
class StdArray : public IContainer
{
public:
	using Type = std::array<TElement, KSize>;
	using Iterator = typename Type::iterator;

public:
	explicit StdArray(Type& t_container, bool t_includeSize) noexcept :
		IContainer{ EFeature::IncludeSize * t_includeSize },
		m_container{ t_container },
		m_it{ t_container.begin() }
	{
	}

	// IContainer
	virtual std::size_t GetSize() const noexcept override
	{
		return m_container.size();
	}

	virtual void Resize(std::size_t /*t_newSize*/) override
	{
		throw error_helpers::cannotResize<Type>();
	}

	virtual void SerializeNextElement(IArchive& t_archive) override
	{
		if (m_it == m_container.end())
		{
			throw error_helpers::tooManyElements<Type>(m_container.size());
		}

		return t_archive(*(m_it++));
	}
	// ~IContainer

private:
	Type& m_container;
	Iterator m_it;
};

template<typename TElement, std::size_t KSize, bool KIsConst>
class StdArrayNoSize
{
	using ContainerType = std::array<TElement, KSize>;

public:
	using Type = std::conditional_t<KIsConst, ContainerType const, ContainerType>;

public:
	explicit StdArrayNoSize(Type& t_container) noexcept :
		m_container{ t_container }
	{
	}

	void Serialize(IArchive& t_archive)
	{
		if constexpr (KIsConst)
		{
			// Prevent input serialization of const array.
			if (t_archive.IsInput())
			{
				throw error_helpers::cannotRestoreConstObject<Type>();
			}
		}

		t_archive(StdArray{ const_cast<ContainerType&>(m_container), false });
	}

private:
	Type& m_container;
};
}

template<typename TElement, std::size_t KSize>
void serialize(IArchive& t_archive, std::array<TElement, KSize>& t_object)
{
	t_archive(detail_serialization::StdArray{ t_object, true });
}

template<typename TElement, std::size_t KSize>
auto omitSize(std::array<TElement, KSize>& t_object) noexcept
{
	return detail_serialization::StdArrayNoSize<TElement, KSize, false>{ t_object };
}

template<typename TElement, std::size_t KSize>
auto omitSize(std::array<TElement, KSize> const& t_object) noexcept
{
	return detail_serialization::StdArrayNoSize<TElement, KSize, true>{ t_object };
}

template<typename TElement, std::size_t KSize>
auto omitSize(std::array<TElement, KSize>&& t_object) noexcept
{
	return omitSize(t_object);
}
}

template<typename TElement, std::size_t KSize>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_serialization::StdArray<TElement, KSize>), (km::serialization::IContainer))
