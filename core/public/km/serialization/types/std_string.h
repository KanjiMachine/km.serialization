//!
//! \file   km/serialization/types/std_string.h
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for std::basic_string.
//!

#pragma once

// C++
#include <string>

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! \brief Serialize a string through the string interface (km::serialization::basic_string).
//! \param t_archive The archive to serialize through.
//! \param t_object The string view object to serialize.
template<typename T, typename Traits, typename Allocator>
void serialize(archive& t_archive, std::basic_string<T, Traits, Allocator>& t_object);

//! \brief Create a decorator object that serializes a std::string omitting size information.
//! \details This is useful in case the size of the string is stored in a different way or not stored at all, making this information redundant.
//! It's not required to resize the string beforehand when restoring; the expected size must be provided explicitly, and the serialization logic will take care of resizing when necessary.
//! \param t_object The string view to serialize without size information.
//! \param t_length The expected string length.
//! \return An implementation-defined decorator object that must be passed to archive::operator().
template<typename T, typename Traits, typename Allocator>
auto without_size(std::basic_string<T, Traits, Allocator>& t_object, std::size_t t_length) noexcept;

//! \brief Create a decorator object that serializes a const std::string omitting size information.
//! \details This is useful in case the size of the string is stored in a different way or not stored at all, making this information redundant.
//! It's not required to resize the string beforehand when restoring; the expected size must be provided explicitly, and the serialization logic will take care of resizing when necessary.
//! \param t_object The string view to serialize without size information.
//! \param t_length The expected string length.
//! \return An implementation-defined decorator object that must be passed to archive::operator().
template<typename T, typename Traits, typename Allocator>
auto without_size(std::basic_string<T, Traits, Allocator> const& t_object, std::size_t t_length) noexcept;

//! \brief Create a decorator object that serializes a temporary std::string omitting size information.
//! \details This is useful in case the size of the string is stored in a different way or not stored at all, making this information redundant.
//! It's not required to resize the string beforehand when restoring; the expected size must be provided explicitly, and the serialization logic will take care of resizing when necessary.
//! \param t_object The string view to serialize without size information.
//! \param t_length The expected string length.
//! \return An implementation-defined decorator object that must be passed to archive::operator().
//! \note The returned decorator refers to the temporary object passed as argument, so don't store it in a local variable.
template<typename T, typename Traits, typename Allocator>
auto without_size(std::basic_string<T, Traits, Allocator>&& t_object, std::size_t t_length) noexcept;

}

#include "std_string.inl"
