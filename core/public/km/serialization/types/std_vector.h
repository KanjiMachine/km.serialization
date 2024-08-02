//!
//! \file   km/serialization/types/std_vector.h
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for std::vector.
//!

#pragma once

// C++
#include <vector>

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! \brief Serialize a vector of elements.
//! \details Vectors are serialized using different serialization interfaces, depending on the element type:
//! - Vector of bool is serialized as bit set (km::serialization::bit_set).
//! - Vector of std::byte is serialized as blob (km::serialization::blob).
//! - Vector of any other type is serialized as generic container (km::serialization::container).
//!   If the vector's element type is not default-constructible, then a factory context (km::serialization::factory) for that type is required.
//! \param t_archive The archive to serialize through.
//! \param t_object The vector object to serialize.
template<typename T, typename Allocator>
void serialize(archive& t_archive, std::vector<T, Allocator>& t_object);

//! \brief Create a decorator object that serializes an std::vector omitting size information.
//! \details This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! It's not required to resize the container beforehand when restoring; the expected size must be provided explicitly, and the serialization logic will take care of resizing when necessary.
//! Using this decorator doesn't remove the requirement of a factory context (km::serialization::factory) for the container's element type when necessary.
//! \param t_object The vector to serialize without size information.
//! \param t_size The expected size of the vector.
//! \return An implementation-defined decorator object that must be passed to archive::operator().
template<typename T, typename Allocator>
auto without_size(std::vector<T, Allocator>& t_object, std::size_t t_size) noexcept;

//! \brief Create a decorator object that serializes a const std::vector omitting size information.
//! \details This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! It's not required to resize the container beforehand when restoring; the expected size must be provided explicitly, and the serialization logic will take care of resizing when necessary.
//! Using this decorator doesn't remove the requirement of a factory context (km::serialization::factory) for the container's element type when necessary.
//! \param t_object The vector to serialize without size information.
//! \param t_size The expected size of the vector.
//! \return An implementation-defined decorator object that must be passed to archive::operator().
template<typename T, typename Allocator>
auto without_size(std::vector<T, Allocator> const& t_object, std::size_t t_size) noexcept;

//! \brief Create a decorator object that serializes a temporary std::vector omitting size information.
//! \details This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! It's not required to resize the container beforehand when restoring; the expected size must be provided explicitly, and the serialization logic will take care of resizing when necessary.
//! Using this decorator doesn't remove the requirement of a factory context (km::serialization::factory) for the container's element type when necessary.
//! \param t_object The vector to serialize without size information.
//! \param t_size The expected size of the vector.
//! \return An implementation-defined decorator object that must be passed immediately to archive::operator().
//! \note The returned decorator refers to the temporary object passed as argument, so don't store it in a local variable.
template<typename T, typename Allocator>
auto without_size(std::vector<T, Allocator>&& t_object, std::size_t t_size) noexcept;

}

#include "std_vector.inl"
