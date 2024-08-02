//!
//! \file   km/serialization/streams/hash_stream.h
//! \author KanjiMachine
//! \brief  Serialization stream that computes the hash of the data written to it.
//!

#pragma once

// C++
#include <cstddef>

// km.common
#include <km/hashing/traits.h>

#include "../stream.h"

namespace km::serialization
{

//! \brief Output stream that computes the hash of the serialized data using a specific hashing algorithm.
//! \details The data written to this stream is not stored unless the hash algorith keeps it inside its internal state.
//! Flushing this stream is a no-op.
//! \tparam Hash The hash algorithm to use.
template<typename Hash>
class hash_stream final : public stream
{
	static_assert(hashing::traits::is_hash_v<Hash>, "km::serialization::hash_stream: Hash must be an hash class.");

public:
	using hash_type = Hash;
	using digest_type = typename hash_type::digest_type;

public:
	//! \brief Construct an hash stream.
	template<typename ...Args>
	explicit hash_stream(Args&& ...t_hash_args) noexcept;

	//! \brief Finalize the hashing algorithm and compute the digest.
	//! \details This stream cannot be re-used after it's been finalized.
	//! \return The computed digest.
	digest_type finalize() noexcept;

	// stream
	virtual stream_size write(span<std::byte const> t_buffer) noexcept override;
	virtual bool flush() noexcept override;
	// ~stream

private:
	hash_type m_hash;
};

}

#include "hash_stream.inl"
