//!
//! @file   km/serialization/interfaces/block.h
//! @author KanjiMachine
//! @brief  Serialization of contiguous blocks of data.
//!

#pragma once

// C++
#include <cstddef>

// km.common
#include <km/bit_mask.h>

#include "../traits.h"

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! @brief Available features for data block serialization.
enum class block_feature
{
	//! @brief No additional features.
	none = 0,
	//! @brief The data block requires the archive to serialize size information.
	include_size = bit(0)
};
KM_DEFINE_BIT_MASK_TYPE(block_features, block_feature)

//! @brief Interface for serializing contiguous blocks of data.
//! @tparam T The element type.
template<typename T>
class block
{
	static_assert(!std::is_reference_v<T> && std::is_same_v<std::remove_cv_t<T>, T>, "Type T must not be cvr-qualified.");

public:
	virtual ~block() noexcept;

	//! @brief Check whether size information should be serialized or not.
	//! @return true if the size should be serialized; false otherwise.
	bool include_size() const noexcept;

	//! @brief Get the size of the data block.
	//! @return The size of the data block.
	virtual std::size_t get_size() const noexcept = 0;

	//! @brief Resize the data block.
	//! This method will be called ONLY during input serialization if size info is included and the restored size doesn't match the current size.
	//! If the data block cannot be resized to the specified size (e.g. operation not supported), then the method MUST throw an appropriate serialization exception.
	//! @param t_new_size The new size of the data block.
	virtual void resize(std::size_t t_new_size) = 0;

	//! @brief Access the beginning of the data block.
	//! This method will return nullptr if the data block cannot be modified; use get_const_data() in such case.
	//! @return A pointer to the beginning of the data block.
	virtual T* get_data() noexcept = 0;

	//! @brief Access the beginning of the data block.
	//! This method returns a const pointer, thus modifying the pointed data is not allowed.
	//! @return A const pointer to the beginning data block.
	T const* get_data() const noexcept;

	//! @brief Access the beginning of the data block.
	//! This method returns a const pointer, thus modifying the pointed data is not allowed.
	//! @return A const pointer to the beginning data block.
	virtual T const* get_const_data() const noexcept = 0;

protected:
	//! @brief Initialize the data block interface with the given features.
	//! @param t_features The data block's features.
	explicit block(block_features t_features) noexcept;

private:
	block_features m_features;
};

//! @brief Interface for opaque byte block serialization.
using blob = block<std::byte>;

//! @brief Fallback serialization function used if the archive doesn't handle the block interface.
//! The block will be serialized as a generic container (km::serialization::container).
//! @param t_archive The archive to serialize through.
//! @param t_object The block object to serialize.
template<typename T>
void serialize(archive& t_archive, block<T>& t_object);

}

template<typename T>
KM_SERIALIZATION_DISABLE_CONST_TEMPLATE((km::serialization::block<T>))

#include "block.inl"
