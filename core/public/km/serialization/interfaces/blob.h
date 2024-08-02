//!
//! \file   km/serialization/interfaces/blob.h
//! \author KanjiMachine
//! \brief  Serialization of byte blocks.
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

//! \brief Available features for blob serialization.
enum class blob_feature
{
	//! \brief No additional features.
	none = 0,
	//! \brief The blob requires the archive to serialize size information.
	include_size = bit(0)
};
KM_DEFINE_BIT_MASK_TYPE(blob_features, (blob_feature))

//! \brief Interface for byte block (blob) serialization.
class blob
{
public:
	virtual ~blob() noexcept;

	//! \brief Check whether size information should be serialized or not.
	//! \return true if the size should be serialized; false otherwise.
	bool include_size() const noexcept;

	//! \brief Get the size of the blob.
	//! \return The size of the blob.
	virtual std::size_t get_size() const noexcept = 0;

	//! \brief Resize the blob.
	//! \details This method will be called ONLY during input serialization if size info is included and the restored size doesn't match the current size.
	//! If the data block cannot be resized to the specified size (e.g. operation not supported), then the method MUST throw an appropriate serialization exception.
	//! \param t_new_size The new size of the data block.
	virtual void resize(std::size_t t_new_size) = 0;

	//! \brief Access the beginning of the blob.
	//! \details If it's not possible to modify the blob, then a serialization exception must be thrown.
	//! \return A pointer to the beginning of the data block.
	virtual std::byte* get_data() = 0;

	//! \brief Access the beginning of the blob.
	//! \return A const pointer to the beginning of the data block.
	std::byte const* get_data() const noexcept;

	//! \brief Access the beginning of the blob.
	//! \return A const pointer to the beginning data block.
	virtual std::byte const* get_const_data() const noexcept = 0;

protected:
	//! \brief Initialize the blob interface with the given features.
	//! \param t_features The blob's features.
	explicit blob(blob_features t_features) noexcept;

private:
	blob_features m_features;
};

//! \brief Fallback serialization function used if the archive doesn't handle the blob interface.
//! \details The blob will be serialized as a generic container (km::serialization::container).
//! \param t_archive The archive to serialize through.
//! \param t_object The blob object to serialize.
KM_SERIALIZATION_API void serialize(archive& t_archive, blob& t_object);

}

KM_SERIALIZATION_DISABLE_CONST((km::serialization::blob))

#include "blob.inl"
