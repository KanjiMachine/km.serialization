//!
//! @file   km/serialization/types/km_span.h
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::span.
//!

#pragma once

// km.common
#include <km/span.h>

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

template<typename T>
void serialize(archive& t_archive, span<T>& t_object);

//! @brief Create a decorator object that serializes a km::span omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! @param t_object The span to serialize without size information.
//! @return An implementation-defined decorator object that must be passed to archive::operator().
template<typename T>
auto without_size(span<T>& t_object) noexcept;

//! @brief Create a decorator object that serializes a const km::span omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! @param t_object The span to serialize without size information.
//! @return An implementation-defined decorator object that must be passed to archive::operator().
template<typename T>
auto without_size(span<T> const& t_object) noexcept;

//! @brief Create a decorator object that serializes a temporary km::span omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! The returned decorator refers to the temporary object passed as argument, so don't store it in a local variable.
//! @param t_object The span to serialize without size information.
//! @return An implementation-defined decorator object that must be passed immediately to archive::operator().
template<typename T>
auto without_size(span<T>&& t_object) noexcept;

}

#include "km_span.inl"
