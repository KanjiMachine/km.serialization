//!
//! @file   km/serialization/interfaces/blob.h
//! @author KanjiMachine
//! @brief  Opaque byte blocks serialization.
//!

#pragma once

#include "block.h"
#include "../traits.h"

// KM.Common
#include <KM/Span.h>

// C++
#include <cstddef>
#include <vector>

namespace km::serialization
{
//! @brief Interface for opaque byte blocks serialization.
struct IBlob : IBlock<std::byte>
{
	using IBlock<std::byte>::IBlock;
};

//! @brief Serialize a vector of bytes using the blob interface.
//! This function generates a decorator that will serialize the vector through the IBlob interface.
//! The blob is resizable; if you need a fixed size blob, then use fixedSizeBlob().
//! @param t_blob The vector of bytes to serialize.
//! @return An implementation-defined decorator object to pass to IArchive::operator().
template<typename TAllocator>
auto blob(std::vector<std::byte, TAllocator>& t_blob) noexcept;

//! @brief Serialize a vector of bytes using the blob interface.
//! This function generates a decorator that will serialize the vector through the IBlob interface.
//! The blob is resizable; if you need a fixed size blob, then use fixedSizeBlob().
//! @param t_blob The vector of bytes to serialize.
//! @return An implementation-defined decorator object to pass to IArchive::operator().
template<typename TAllocator>
auto blob(std::vector<std::byte, TAllocator>&& t_blob) noexcept;

//! @brief Serialize a vector of bytes using the blob interface.
//! This function generates a decorator that will serialize the vector through the IBlob interface.
//! The blob is resizable; if you need a fixed size blob, then use fixedSizeConstBlob().
//! The resulting decorator can be used only with output archives.
//! @param t_blob The vector of bytes to serialize.
//! @return An implementation-defined decorator object to pass to IArchive::operator().
template<typename TAllocator>
auto constBlob(std::vector<std::byte, TAllocator> const& t_blob) noexcept;

//! @brief Serialize a span of bytes using the blob interface.
//! This function generates a decorator that will serialize the span through the IBlob interface.
//! @param t_blob The span of bytes to serialize.
//! @return An implementation-defined decorator object to pass to IArchive::operator().
auto fixedSizeBlob(Span<std::byte> t_blob) noexcept;

//! @brief Serialize a const span of bytes using the blob interface.
//! This function generates a decorator that will serialize the span through the IBlob interface.
//! The resulting decorator can be used only with output archives.
//! @param t_blob The span of bytes to serialize.
//! @return An implementation-defined decorator object to pass to IArchive::operator().
auto fixedSizeConstBlob(Span<std::byte const> t_blob) noexcept;
}

KM_SERIALIZATION_DISABLE_CONST((km::serialization::IBlob))

#include "blob.inl"
