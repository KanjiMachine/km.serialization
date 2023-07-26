//!
//! @file   km/serialization/interfaces/blob.h
//! @author KanjiMachine
//! @brief  Opaque byte blocks serialization.
//!

#pragma once

// C++
#include <cstddef>
#include <vector>

// km.common
#include <km/span.h>

#include "block.h"
#include "../traits.h"

namespace km::serialization
{

//! @brief Available features for blob serialization.
using blob_feature = block_feature;

using blob_features = block_features;

//! @brief Interface for opaque byte blocks serialization.
class blob : public block<std::byte>
{
protected:
	//! @brief Initialize the blob interface with the given features.
	//! @param t_features The blob's features.
	explicit blob(blob_features t_features) noexcept;
};

//! @brief Serialize a vector of bytes using the blob interface.
//! This function generates a decorator that will serialize the vector through the blob interface.
//! The blob is resizable; if you need a fixed size blob, then use as_fixed_size_blob().
//! @param t_blob The vector of bytes to serialize.
//! @return An implementation-defined decorator object to pass to archive::operator().
template<typename Allocator>
auto as_blob(std::vector<std::byte, Allocator>& t_blob) noexcept;

//! @brief Serialize a vector of bytes using the blob interface.
//! This function generates a decorator that will serialize the vector through the blob interface.
//! The blob is resizable; if you need a fixed size blob, then use as_fixed_size_blob().
//! @param t_blob The vector of bytes to serialize.
//! @return An implementation-defined decorator object to pass to archive::operator().
template<typename Allocator>
auto as_blob(std::vector<std::byte, Allocator>&& t_blob) noexcept;

//! @brief Serialize a vector of bytes using the blob interface.
//! This function generates a decorator that will serialize the vector through the blob interface.
//! The blob is resizable; if you need a fixed size blob, then use as_fixed_size_const_blob().
//! The resulting decorator can be used only with output archives.
//! @param t_blob The vector of bytes to serialize.
//! @return An implementation-defined decorator object to pass to archive::operator().
template<typename Allocator>
auto as_const_blob(std::vector<std::byte, Allocator> const& t_blob) noexcept;

//! @brief Serialize a span of bytes using the blob interface.
//! This function generates a decorator that will serialize the span through the blob interface.
//! @param t_blob The span of bytes to serialize.
//! @return An implementation-defined decorator object to pass to archive::operator().
auto as_fixed_size_blob(span<std::byte> t_blob) noexcept;

//! @brief Serialize a const span of bytes using the blob interface.
//! This function generates a decorator that will serialize the span through the blob interface.
//! The resulting decorator can be used only with output archives.
//! @param t_blob The span of bytes to serialize.
//! @return An implementation-defined decorator object to pass to archive::operator().
auto as_fixed_size_const_blob(span<std::byte const> t_blob) noexcept;

}

KM_SERIALIZATION_DISABLE_CONST((km::serialization::blob))

#include "blob.inl"
