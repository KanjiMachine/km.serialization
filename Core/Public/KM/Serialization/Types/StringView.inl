//!
//! @file   KM/Serialization/Types/StringView.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::BasicStringView.
//!

#pragma once

#include "StringView.h"

#include "../Archive.h"
#include "../Interfaces/String.h"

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
	StringView(Type t_object, bool t_includeSize) :
		Base{ t_includeSize },
		m_object{ t_object }
	{
	}

	// IBlock
	virtual std::size_t GetSize() const noexcept override
	{
		return m_object.GetLength();
	}

	virtual bool Resize(std::size_t t_newSize) override
	{
		// String views cannot be resized.
		return false;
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
	// ~IBlock

private:
	Type m_object;
};
}

template<typename TChar, typename TCharTraits>
bool serialize(IArchive& t_archive, BasicStringView<TChar, TCharTraits>& t_object)
{
	return t_archive(static_cast<IBasicString<TChar, TCharTraits>&&>(detail_serialization::StringView{ t_object, true }));
}
}
