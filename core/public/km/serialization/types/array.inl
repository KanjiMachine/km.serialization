//!
//! @file   km/serialization/types/array.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for C-style arrays.
//!

#pragma once

#include "array.h"

#include "../archive.h"
#include "../error_helpers.h"
#include "../interfaces/container.h"

namespace km::serialization
{
namespace detail_serialization
{
template<typename TElement, std::size_t KSize>
class Array : public IContainer
{
public:
	explicit Array(TElement (&t_container)[KSize], bool t_includeSize) noexcept :
		IContainer{ EFeature::IncludeSize * t_includeSize },
		m_pData{ t_container },
		m_pEnd{ t_container + KSize }
	{
	}

	explicit Array(TElement* t_pContainer, std::integral_constant<std::size_t, KSize>, bool t_includeSize) noexcept :
		IContainer{ EFeature::IncludeSize * t_includeSize },
		m_pData{ t_pContainer },
		m_pEnd{ t_pContainer + KSize }
	{
	}

	// IContainer
	virtual std::size_t GetSize() const noexcept override
	{
		return KSize;
	}

	virtual void Resize(std::size_t /*t_newSize*/) override
	{
		throw error_helpers::cannotResize<TElement[KSize]>();
	}

	virtual void SerializeNextElement(IArchive& t_archive) override
	{
		if (m_pData == m_pEnd)
		{
			throw error_helpers::tooManyElements<TElement[KSize]>(KSize);
		}

		t_archive(*(m_pData++));
	}
	// ~IContainer

private:
	TElement* m_pData;
	TElement* m_pEnd;
};

template<typename TElement, std::size_t KSize>
class ArrayNoSize
{
public:
	explicit ArrayNoSize(TElement (&t_container)[KSize]) noexcept :
		m_pData{ t_container }
	{
	}

	void Serialize(IArchive& t_archive)
	{
		if constexpr (std::is_const_v<TElement>)
		{
			// Prevent input serialization of const array.
			if (t_archive.IsInput())
			{
				throw error_helpers::cannotRestoreConstObject<TElement[KSize]>();
			}
		}

		t_archive(Array{ const_cast<std::remove_const_t<TElement>*>(m_pData), std::integral_constant<std::size_t, KSize>{}, false });
	}

private:
	TElement* m_pData;
};
}

template<typename TElement, std::size_t KSize>
void serialize(IArchive& t_archive, TElement(&t_object)[KSize])
{
	t_archive(detail_serialization::Array{ t_object, true });
}

template<typename TElement, std::size_t KSize>
auto omitSize(TElement(&t_object)[KSize]) noexcept
{
	return detail_serialization::ArrayNoSize{ t_object };
}
}

template<typename TElement, std::size_t KSize>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_serialization::Array<TElement, KSize>), (km::serialization::IContainer))
