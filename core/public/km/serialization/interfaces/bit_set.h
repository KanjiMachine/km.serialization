//!
//! \file   km/serialization/interfaces/bit_set.h
//! \author KanjiMachine
//! \brief  Serialization of a collection of bits.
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

//! \brief Available features for bit sets serialization.
enum class bit_set_feature
{
	//! \brief No additional features.
	none = 0,
	//! \brief The bit set requires the archive to serialize size information.
	include_size = bit(0)
};
KM_DEFINE_BIT_MASK_TYPE(bit_set_features, (bit_set_feature))

//! \brief Interface for serializing collections of bits.
//! \details This interface lets archives adopt a custom solution for storing a collection of bits (e.g. packing bits together and save space).
class bit_set
{
public:
	virtual ~bit_set() noexcept;

	//! \brief Check whether size information should be serialized or not.
	//! \return true if the size should be serialized; false otherwise.
	bool include_size() const noexcept;

	//! \brief Get the amount of bits in this bit set.
	//! \return The amount of bits.
	virtual std::size_t get_size() const noexcept = 0;

	//! \brief Resize the bit set.
	//! \details This method will be called ONLY during input serialization if size info is included and the restored size doesn't match the current size.
	//! If the bit set cannot be resized to the specified size (e.g. operation not supported), then the method MUST throw an appropriate serialization exception.
	//! \param t_new_size The new size of the bit set.
	virtual void resize(std::size_t t_new_size) = 0;

	//! \brief Get the value of the next bit.
	//! \details Calling this function should not affect calls to set_next_bit().
	//! \return The value of the next bit.
	virtual bool get_next_bit() = 0;

	//! \brief Set the value of the next bit.
	//! \details If the bit's value cannot be set, then a serialization exception (runtime_error or logic_error) is thrown.
	//! Calling this function should not affect calls to get_next_bit().
	//! \param t_value The next bit's new value.
	virtual void set_next_bit(bool t_value) = 0;

protected:
	//! \brief Initialize the bit set interface with the given features.
	//! \param t_features The bit set's features.
	explicit bit_set(bit_set_features t_features) noexcept;

private:
	bit_set_features m_features;
};

//! \brief Fallback serialization function used if the archive doesn't handle the bit set interface.
//! \details The bit set will be serialized as a generic container (km::serialization::container).
//! \param t_archive The archive to serialize through.
//! \param t_object The bit set object to serialize.
KM_SERIALIZATION_API void serialize(archive& t_archive, bit_set& t_object);

}

KM_SERIALIZATION_DISABLE_CONST((km::serialization::bit_set))

#include "bit_set.inl"
