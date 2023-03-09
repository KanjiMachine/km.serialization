//!
//! @file   KM/Serialization/Types/StdString.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::basic_string.
//!

#pragma once

#include "StdString.h"

#include "../Archive.h"
#include "../Interfaces/String.h"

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
	StdString(Type& t_object, IArchive& t_archive, bool t_includeSize) :
		Base{ t_includeSize },
		m_object{ t_object },
		m_canResize{ t_includeSize && t_archive.IsInput() }
	{
	}

	// IBlock
	virtual std::size_t GetSize() const noexcept override
	{
		return m_object.length();
	}

	virtual bool Resize(std::size_t t_newSize) override
	{
		if (!m_canResize)
		{
			return false;
		}

		m_object.resize(t_newSize);
		return true;
	}

	virtual Char* GetData() noexcept override
	{
		return m_object.data();
	}

	virtual Char const* GetConstData() const noexcept override
	{
		return m_object.data();
	}
	// ~IBlock

private:
	Type& m_object;
	bool m_canResize;
};
}

template<typename TChar, typename TCharTraits, typename TAllocator>
bool serialize(IArchive& t_archive, std::basic_string<TChar, TCharTraits, TAllocator>& t_object)
{
	return t_archive(static_cast<IBasicString<TChar, TCharTraits>&&>(detail_serialization::StdString{ t_object, t_archive, true }));
}
}
