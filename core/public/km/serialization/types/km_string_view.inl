//!
//! @file   km/serialization/types/km_string_view.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::BasicStringView.
//!

#pragma once

#include "km_string_view.h"

#include "../archive.h"
#include "../error_helpers.h"
#include "../interfaces/string.h"

namespace km::serialization
{
namespace detail_serialization
{
template<typename TChar, typename TCharTraits>
class StringView : public IBasicString<std::remove_const_t<TChar>, TCharTraits>
{
	using Base = IBasicString<std::remove_const_t<TChar>, TCharTraits>;

public:
	using Type = BasicStringView<TChar, TCharTraits>;
	using Char = typename Base::Char;

public:
	explicit StringView(Type t_object, bool t_includeSize) noexcept :
		Base{ Base::EFeature::IncludeSize * t_includeSize },
		m_object{ t_object }
	{
	}

	// IBasicString
	virtual std::size_t GetSize() const noexcept override
	{
		return m_object.GetLength();
	}

	virtual void Resize(std::size_t /*t_newSize*/) override
	{
		throw error_helpers::cannotResize<Type>();
	}

	virtual Char* GetData() noexcept override
	{
		if constexpr (std::is_const_v<TChar>)
		{
			// Cannot get non-const pointer for const string views.
			return nullptr;
		}
		else
		{
			return m_object.GetData();
		}
	}

	virtual Char const* GetConstData() const noexcept override
	{
		return m_object.GetData();
	}
	// ~IBasicString

private:
	Type m_object;
};
}

template<typename TChar, typename TCharTraits>
void serialize(IArchive& t_archive, BasicStringView<TChar, TCharTraits>& t_object)
{
	t_archive(detail_serialization::StringView{ t_object, true });
}
}

template<typename TChar, typename TCharTraits>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_serialization::StringView<TChar, TCharTraits>), (km::serialization::IBasicString<std::remove_const_t<TChar>, TCharTraits>))
