//!
//! \file   km/serialization/interfaces/container.h
//! \author KanjiMachine
//! \brief  Container serialization.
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

//! \brief Available features for container serialization.
enum class container_feature
{
	//! \brief No additional features.
	none = 0,
	//! \brief The container requests the archive to serialize size information.
	include_size = bit(0),
	//! \brief The container elements might have different types (C-style arrays and all the STL containers are homogeneous).
	heterogeneous = bit(1),
	//! \brief The container is key-based instead of index-based; serialize_next_element() will serialize a single value of type km::serialization::key_value_pair.
	key_based = bit(2)
};
KM_DEFINE_BIT_MASK_TYPE(container_features, (container_feature))

//! \brief Interface for container serialization.
//! \details Archives MAY implement native support for this interface in order to customize and/or optimize the serialization of containers.
//! This interface must always be serialized as non-const object, because serialize_next_element() might change the internal state of the object (e.g. internal iterators).
class container
{
public:
	virtual ~container() noexcept;

	//! \brief Check whether size information should be serialized or not.
	//! \return true if the size should be serialized; false otherwise.
	bool include_size() const noexcept;

	//! \brief Check whether this container is heterogeneous or not.
	//! \details The elements of an heterogeneous container might have different types.
	//! \return true if this container is heterogeneous; false otherwise.
	bool is_heterogeneous() const noexcept;

	//! \brief Check whether this container is key-based instead of index-based.
	//! \details Key-based containers are containers whose elements are always key-value pairs (km::serialization::key_value_pair).
	//! \return true if this container is key-based; false otherwise.
	bool is_key_based() const noexcept;

	//! \brief Get the container size.
	//! \return The container size.
	virtual std::size_t get_size() const noexcept = 0;

	//! \brief Resize the container.
	//! \details This method will be called ONLY during input serialization if size info is included and the restored size doesn't match the current size.
	//! If the container cannot be resized to the specified size (e.g. operation not supported), then the method MUST throw an appropriate serialization exception.
	//! \param t_new_size The new size of the container.
	virtual void resize(std::size_t t_new_size) = 0;

	//! \brief Serialize the next element in the container.
	//! \details This method should serialize the next element's data through the archive.
	//! If the next element cannot be serialized, then a serialization exception (runtime_error or logic_error) is thrown.
	//! \param t_archive The archive that will process the next element; usually it's the same archive processing this object, but it's not mandatory.
	virtual void serialize_next_element(archive& t_archive) = 0;

protected:
	//! \brief Initialize the container interface with the given features.
	//! \param t_features The container's features.
	explicit container(container_features t_features) noexcept;

private:
	container_features m_features;
};

//! \brief Fallback serialization function used if the archive doesn't handle the container interface.
//! \param t_archive The archive to serialize through.
//! \param t_container The container to serialize.
KM_SERIALIZATION_API void serialize(archive& t_archive, container& t_container);

}

KM_SERIALIZATION_DISABLE_CONST((km::serialization::container))

#include "container.inl"
