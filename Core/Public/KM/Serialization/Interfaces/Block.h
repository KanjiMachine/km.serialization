//!
//! @file   KM/Serialization/Interfaces/Block.h
//! @author KanjiMachine
//! @brief  Serialization of contiguous blocks of data.
//!

#pragma once

#include "../Traits.h"

// C++
#include <cstddef>

namespace km::serialization
{
struct IArchive;
}

namespace km::serialization
{
//! @brief Interface for serializing contiguous blocks of data.
//! @tparam TElement The element type.
template<typename TElement>
struct IBlock
{
public:
	virtual ~IBlock() noexcept;

	//! @brief Check whether size information should be serialized or not.
	//! @return true if the size should be serialized; false otherwise.
	bool IncludeSize() const noexcept;

	//! @brief Get the size of the data block.
	//! @return The size of the data block.
	virtual std::size_t GetSize() const noexcept = 0;

	//! @brief Resize the data block.
	//! Implementations are not required to support resizing, so this operation might fail.
	//! @param t_newSize The new size of the data block.
	//! @return true if the operation succeeded; false otherwise.
	virtual bool Resize(std::size_t t_newSize) = 0;

	//! @brief Access the beginning of the data block.
	//! This method will return nullptr if the data block cannot be modified; use GetConstData() in such case.
	//! @return A pointer to the beginning of the data block.
	virtual TElement* GetData() noexcept = 0;

	//! @brief Access the beginning of the data block.
	//! This method returns a const pointer, thus modifying the pointed data is not allowed.
	//! @return A const pointer to the beginning data block.
	TElement const* GetData() const noexcept;

	//! @brief Access the beginning of the data block.
	//! This method returns a const pointer, thus modifying the pointed data is not allowed.
	//! @return A const pointer to the beginning data block.
	virtual TElement const* GetConstData() const noexcept = 0;

protected:
	explicit IBlock(bool t_includeSize) noexcept;

private:
	bool m_includeSize;
};

//! @brief Fallback serialization function used if the archive doesn't handle IBlock<TElement> or any of its specializations.
//! @param t_archive The archive to serialize through.
//! @param t_block The data block to serialize.
//! @return true on success; false otherwise.
template<typename TElement>
bool serialize(IArchive& t_archive, IBlock<TElement>& t_block);
}

template<typename TElement>
KM_SERIALIZATION_DISABLE_CONST_TEMPLATE(km::serialization::IBlock, TElement)

#include "Block.inl"
