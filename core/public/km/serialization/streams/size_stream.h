//!
//! @file   km/serialization/streams/size_stream.h
//! @author KanjiMachine
//! @brief  Serialization stream that keeps track only of the size of the data written to it.
//!

#pragma once

// C++
#include <cstddef>

#include "../stream.h"

namespace km::serialization
{

//! @brief Seekable output stream that computes the size of the serialized data.
//! The data written to this stream is not stored.
//! Flushing this stream is a no-op.
class size_stream final : public stream
{
public:
	//! @brief Construct a stream with a total size of 0.
	KM_SERIALIZATION_API explicit size_stream() noexcept;

	//! @brief Get the total size computed by this object.
	//! @return The total size computed.
	KM_SERIALIZATION_API std::size_t get_total_size() const noexcept;

	//! @brief reset the stream's counters to 0.
	KM_SERIALIZATION_API void reset() noexcept;

	// stream
	KM_SERIALIZATION_API virtual std::size_t write(span<std::byte const> t_buffer) noexcept override;
	KM_SERIALIZATION_API virtual std::size_t tell() const noexcept override;
	KM_SERIALIZATION_API virtual std::size_t seek(std::ptrdiff_t t_offset, seek_mode t_mode) noexcept override;
	KM_SERIALIZATION_API virtual bool flush() noexcept override;
	// ~stream

private:
	//! @brief Set the new cursor position.
	//! The total size is updated if necessary.
	//! @param t_cursor The new cursor position.
	void set_cursor(std::size_t t_cursor) noexcept;

private:
	std::size_t m_cursor;
	std::size_t m_total_size;
};

}
