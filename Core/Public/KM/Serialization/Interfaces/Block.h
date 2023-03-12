//!
//! @file   KM/Serialization/Interfaces/Block.h
//! @author KanjiMachine
//! @brief  Serialization of contiguous blocks of data.
//!

#pragma once

#include "../Traits.h"

// KM.Common
#include <KM/BitMask.h>

// C++
#include <cstddef>

namespace km::serialization
{
struct IArchive;
}

namespace km::serialization
{
//! @brief Non-templated base class for IBlock that provides shared functionality.
struct BlockFeatures
{
protected:
	//! @brief Enum describing available features for data block serialization.
	enum class EFeature
	{
		//! @brief No additional features.
		None = 0,
		//! @brief The data block requires the archive to serialize size information.
		IncludeSize = bit(0)
	};
	KM_DEFINE_CLASS_BITMASK_TYPE(Features, EFeature)
};

//! @brief Interface for serializing contiguous blocks of data.
//! @tparam TElement The element type.
template<typename TElement>
struct IBlock : protected BlockFeatures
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
	//! This method will be called ONLY during input serialization if size info is included and the restored size doesn't match the current size.
	//! If the data block cannot be resized to the specified size (e.g. operation not supported), then the method MUST throw an appropriate serialization exception.
	//! @param t_newSize The new size of the data block.
	virtual void Resize(std::size_t t_newSize) = 0;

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
	//! @brief Initialize the data block interface with the given features.
	//! @param t_features The data block's features.
	explicit IBlock(Features t_features) noexcept;

private:
	Features m_features;
};

template<typename TElement>
void serialize(IArchive& t_archive, IBlock<TElement>& t_block);
}

template<typename TElement>
KM_SERIALIZATION_DISABLE_CONST_TEMPLATE((km::serialization::IBlock<TElement>))

#include "Block.inl"
