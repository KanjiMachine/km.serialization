//!
//! @file   KM/Serialization/Types/StringView.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::BasicStringView.
//!

#pragma once

#include "StringView.h"

#include "../IArchive.h"
#include "../IString.h"

namespace km::serialization
{
namespace detail_serialization
{
template<typename TChar, typename TCharTraits>
class StringView : public IBasicString<TChar, TCharTraits>
{
	using Base = IBasicString<TChar, TCharTraits>;

public:
	using typename Base::CharType;
	using StringViewType = BasicStringView<TChar, TCharTraits>;

public:
	StringView(StringViewType t_object) :
		m_object{ t_object }
	{
	}

	// IBasicString
	virtual CharType* GetData() const noexcept override
	{
		return m_object.GetData();
	}

	virtual std::size_t GetLength() const noexcept override
	{
		return m_object.GetLength();
	}

	virtual bool Resize(std::size_t t_newSize) override
	{
		// String views cannot be resized.
		return false;
	}
	// ~IBasicString

private:
	StringViewType m_object;
};
}

template<typename TChar, typename TCharTraits>
bool serialize(IArchive& t_archive, BasicStringView<TChar, TCharTraits>& t_object)
{
	detail_serialization::StringView<TChar, TCharTraits> decorator{ t_object };
	return t_archive(static_cast<IBasicString<TChar, TCharTraits>&>(decorator));
}
}
