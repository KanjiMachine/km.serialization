//!
//! @file   KM/Serialization/Interfaces/Block.inl
//! @author KanjiMachine
//! @brief  Serialization of contiguous blocks of data.
//!

#pragma once

#include "Block.h"

#include "Container.h"
#include "../Archive.h"
#include "../Error.h"

// C++
#include <type_traits>

namespace km::serialization
{
template<typename TElement>
IBlock<TElement>::IBlock(bool t_includeSize) noexcept :
	m_includeSize{ t_includeSize }
{
}

template<typename TElement>
IBlock<TElement>::~IBlock() noexcept
{
}

template<typename TElement>
bool IBlock<TElement>::IncludeSize() const noexcept
{
	return m_includeSize;
}

template<typename TElement>
TElement const* IBlock<TElement>::GetData() const noexcept
{
	return GetConstData();
}

namespace detail_serialization
{
template<typename TElement, bool KIsConst>
class BlockAsContainer : public IContainer
{
public:
	using Type = IBlock<TElement>;
	using Element = std::conditional_t<KIsConst, TElement const, TElement>;

private:
	static Element* GetData(Type& t_block) noexcept
	{
		if constexpr (KIsConst)
		{
			return t_block.GetConstData();
		}
		else
		{
			return t_block.GetData();
		}
	}

public:
	explicit BlockAsContainer(Type& t_block, std::bool_constant<KIsConst>) noexcept :
		IContainer{ t_block.IncludeSize() },
		m_block{ t_block },
		m_pData{ GetData(t_block) },
		m_size{ t_block.GetSize() },
		m_index{ 0 }
	{
	}

	// IContainer
	virtual std::size_t GetSize() const noexcept override
	{
		return m_size;
	}

	virtual void Resize(std::size_t t_newSize) override
	{
		m_block.Resize(t_newSize);
		// The data block might have been reallocated; refresh the cached pointer.
		m_pData = GetData(m_block);
		m_size = t_newSize;
	}

	virtual void SerializeNextElement(IArchive& t_archive) override
	{
		if (m_index >= m_size)
		{
			throw RuntimeError{ "Attempting to serialize more elements than available in the block." };
		}

		t_archive(m_pData[m_index++]);
	}
	// ~IContainer

private:
	Type& m_block;
	Element* m_pData;
	std::size_t m_size;
	std::size_t m_index;
};
}

template<typename TElement>
void serialize(IArchive& t_archive, IBlock<TElement>& t_block)
{
	if (t_block.GetData())
	{
		t_archive(detail_serialization::BlockAsContainer{ t_block, std::false_type{} });
	}
	else
	{
		// This data block is read-only.
		t_archive(detail_serialization::BlockAsContainer{ t_block, std::true_type{} });
	}
}
}

template<typename TElement, bool KIsConst>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_serialization::BlockAsContainer<TElement, KIsConst>), (km::serialization::IContainer))
