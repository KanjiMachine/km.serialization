//!
//! @file   KM/Serialization/Types/StdString.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::basic_string.
//!

#pragma once

#include "StdString.h"

#include "../IArchive.h"
#include "../IString.h"

namespace km::serialization
{
namespace detail_serialization
{
template<typename TChar, typename TCharTraits, typename TAllocator>
class StdString : public IBasicString<TChar, TCharTraits>
{
	using Base = IBasicString<TChar, TCharTraits>;

public:
	using typename Base::CharType;
	using StringType = std::basic_string<TChar, TCharTraits, TAllocator>;

public:
	StdString(StringType& t_object) :
		m_object{ t_object }
	{
	}

	// IBasicString
	virtual CharType* GetData() const noexcept override
	{
		return m_object.data();
	}

	virtual std::size_t GetLength() const noexcept override
	{
		return m_object.length();
	}

	virtual bool Resize(std::size_t t_newSize) override
	{
		m_object.resize(t_newSize);
		return true;
	}
	// ~IBasicString

private:
	StringType& m_object;
};
}

template<typename TChar, typename TCharTraits, typename TAllocator>
bool serialize(IArchive& t_archive, std::basic_string<TChar, TCharTraits, TAllocator>& t_object)
{
	detail_serialization::StdString<TChar, TCharTraits, TAllocator> decorator{ t_object };
	return t_archive(static_cast<IBasicString<TChar, TCharTraits>&>(decorator));
}
}
