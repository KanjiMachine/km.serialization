//!
//! @file   KM/Serialization/Types/StdArray.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::array.
//!

#pragma once

#include "StdArray.h"

#include "../Archive.h"
#include "../Interfaces/Container.h"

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
	explicit StdArray(Type& t_container, IArchive& t_archive, bool t_includeSize) :
		IContainer{ t_includeSize },
		m_container{ t_container },
		m_archive{ t_archive },
		m_it{ t_container.begin() }
	{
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

		// std::array cannot be resized, so we expect the new size to match the current one.
		return m_container.size() == t_newSize;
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
};

template<typename TElement, std::size_t KSize, bool KIsConst>
class StdArrayNoSize
{
	using ContainerType = std::array<TElement, KSize>;

public:
	using Type = std::conditional_t<KIsConst, ContainerType const, ContainerType>;

public:
	explicit StdArrayNoSize(Type& t_container) :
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

		return t_archive(static_cast<IContainer&&>(StdArray{ const_cast<ContainerType&>(m_container), t_archive, false }));
	}

private:
	Type& m_container;
};
}

template<typename TElement, std::size_t KSize>
bool serialize(IArchive& t_archive, std::array<TElement, KSize>& t_object)
{
	return t_archive(static_cast<IContainer&&>(detail_serialization::StdArray{ t_object, t_archive, true }));
}

template<typename TElement, std::size_t KSize>
auto omitSize(std::array<TElement, KSize>& t_object)
{
	return detail_serialization::StdArrayNoSize<TElement, KSize, false>{ t_object };
}

template<typename TElement, std::size_t KSize>
auto omitSize(std::array<TElement, KSize> const& t_object)
{
	return detail_serialization::StdArrayNoSize<TElement, KSize, true>{ t_object };
}

template<typename TElement, std::size_t KSize>
auto omitSize(std::array<TElement, KSize>&& t_object)
{
	return omitSize(t_object);
}
}
