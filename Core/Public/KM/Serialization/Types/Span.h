//!
//! @file   KM/Serialization/Types/Span.h
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::Span.
//!

#pragma once

// KM.Common
#include <KM/Span.h>

namespace km::serialization
{
struct IArchive;
}

namespace km::serialization
{
//! @brief Serialize a km::Span through an archive.
//! @param t_archive The archive to serialize through.
//! @param t_object The span to serialize.
//! @return true on success; false otherwise.
template<typename TElement>
bool serialize(IArchive& t_archive, Span<TElement>& t_object);

//! @brief Create a decorator object that serializes a km::Span omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! @param t_object The span to serialize without size information.
//! @return An implementation-defined decorator object that must be passed to IArchive::operator().
template<typename TElement>
auto omitSize(Span<TElement>& t_object);

//! @brief Create a decorator object that serializes a const km::Span omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! @param t_object The span to serialize without size information.
//! @return An implementation-defined decorator object that must be passed to IArchive::operator().
template<typename TElement>
auto omitSize(Span<TElement> const& t_object);

//! @brief Create a decorator object that serializes a temporary km::Span omitting size information.
//! This is useful in case the size of the container is stored in a different way or not stored at all, making this information redundant.
//! @param t_object The span to serialize without size information.
//! @return An implementation-defined decorator object that must be passed to IArchive::operator().
template<typename TElement>
auto omitSize(Span<TElement>&& t_object);
}

#include "Span.inl"
