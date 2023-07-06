//!
//! @file   km/serialization/types/std_string.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::basic_string.
//!

#pragma once

#include "std_string.h"

#include "../archive.h"
#include "../error_helpers.h"
#include "../interfaces/string.h"

namespace km::serialization
{
namespace detail_serialization
{
template<typename TChar, typename TCharTraits, typename TAllocator>
class StdString : public IBasicString<TChar, TCharTraits>
{
	using Base = IBasicString<TChar, TCharTraits>;

public:
	using Type = std::basic_string<TChar, TCharTraits, TAllocator>;
	using Char = typename Base::Char;

public:
	explicit StdString(Type& t_object, IArchive& t_archive, bool t_includeSize) noexcept :
		Base{ Base::EFeature::IncludeSize * t_includeSize },
		m_object{ t_object },
		m_canResize{ t_includeSize && t_archive.IsInput() }
	{
	}

	// IBasicString
	virtual std::size_t GetSize() const noexcept override
	{
		return m_object.length();
	}

	virtual void Resize(std::size_t t_newSize) override
	{
		if (!m_canResize)
		{
			throw error_helpers::instanceCannotBeResized<Type>();
		}

		m_object.resize(t_newSize);
	}

	virtual Char* GetData() noexcept override
	{
		return m_object.data();
	}

	virtual Char const* GetConstData() const noexcept override
	{
		return m_object.data();
	}
	// ~IBasicString

private:
	Type& m_object;
	bool m_canResize;
};
}

template<typename TChar, typename TCharTraits, typename TAllocator>
void serialize(IArchive& t_archive, std::basic_string<TChar, TCharTraits, TAllocator>& t_object)
{
	t_archive(detail_serialization::StdString{ t_object, t_archive, true });
}
}

template<typename TChar, typename TCharTraits, typename TAllocator>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_serialization::StdString<TChar, TCharTraits, TAllocator>), (km::serialization::IBasicString<TChar, TCharTraits>))
