//!
//! @file   km/serialization/streams/hash_stream.inl
//! @author KanjiMachine
//! @brief  Serialization stream that computes the hash of the data written to it.
//!

#pragma once

#include "hash_stream.h"

// km.common
#include <km/hashing/functions.h>

namespace km::serialization
{

template<typename Hash>
template<typename ...Args>
hash_stream<Hash>::hash_stream(Args&& ...t_hash_args) noexcept :
	stream{ stream_capability::output },
	m_hash{ std::forward<Args>(t_hash_args)... }
{
}

template<typename Hash>
typename hash_stream<Hash>::digest_type hash_stream<Hash>::finalize() noexcept
{
	return m_hash.finalize();
}

template<typename Hash>
stream_size hash_stream<Hash>::write(span<std::byte const> t_buffer) noexcept
{
	hashing::process(m_hash, t_buffer);
	return static_cast<stream_size>(t_buffer.get_size());
}

template<typename Hash>
bool hash_stream<Hash>::flush() noexcept
{
	// Nothing to do.
	return true;
}

}
