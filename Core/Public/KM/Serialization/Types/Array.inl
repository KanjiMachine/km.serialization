//!
//! @file   KM/Serialization/Types/Array.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for C-style arrays.
//!

#pragma once

#include "Array.h"

#include "../Archive.h"
#include "../Interfaces/Container.h"

namespace km::serialization
{
namespace detail_serialization
{
template<typename TElement, std::size_t KSize>
class Array : public IContainer
{
public:
	explicit Array(TElement (&t_container)[KSize], IArchive& t_archive, bool t_includeSize) :
		IContainer{ t_includeSize },
		m_pData{ t_container },
		m_pEnd{ t_container + KSize },
		m_archive{ t_archive }
	{
	}

	explicit Array(TElement* t_pContainer, std::integral_constant<std::size_t, KSize>, IArchive& t_archive, bool t_includeSize) :
		IContainer{ t_includeSize },
		m_pData{ t_pContainer },
		m_pEnd{ t_pContainer + KSize },
		m_archive{ t_archive }
	{
	}

	// IContainer
	virtual std::size_t GetSize() const noexcept
	{
		return KSize;
	}

	virtual bool Resize(std::size_t t_newSize)
	{
		if (!IncludeSize() || !m_archive.IsInput())
		{
			return false;
		}

		// C-style arrays cannot be resized, so we expect the new size to match the current one.
		return KSize == t_newSize;
	}

	virtual bool SerializeNextElement()
	{
		if (m_pData == m_pEnd)
		{
			// No more elements.
			return false;
		}

		return m_archive(*(m_pData++));
	}
	// ~IContainer

private:
	TElement* m_pData;
	TElement* m_pEnd;
	IArchive& m_archive;
};

template<typename TElement, std::size_t KSize>
class ArrayNoSize
{
public:
	explicit ArrayNoSize(TElement (&t_container)[KSize]) :
		m_pData{ t_container }
	{
	}

	bool Serialize(IArchive& t_archive)
	{
		if constexpr (std::is_const_v<TElement>)
		{
			// Prevent input serialization of const array.
			if (t_archive.IsInput())
			{
				return false;
			}
		}

		return t_archive(static_cast<IContainer&&>(Array{ const_cast<std::remove_const_t<TElement>*>(m_pData), std::integral_constant<std::size_t, KSize>{}, t_archive, false }));
	}

private:
	TElement* m_pData;
};
}

template<typename TElement, std::size_t KSize>
bool serialize(IArchive& t_archive, TElement(&t_object)[KSize])
{
	return t_archive(static_cast<IContainer&&>(detail_serialization::Array{ t_object, t_archive, true }));
}

template<typename TElement, std::size_t KSize>
auto omitSize(TElement(&t_object)[KSize])
{
	return detail_serialization::ArrayNoSize{ t_object };
}
}
