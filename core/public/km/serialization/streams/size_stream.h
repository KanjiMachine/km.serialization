//!
//! @file   km/serialization/streams/size_stream.h
//! @author KanjiMachine
//! @brief  Serialization stream that keeps track only of the size of the data written to it.
//!

#pragma once

#include "../stream.h"

// C++
#include <cstddef>

namespace km::serialization
{
//! @brief Seekable output stream that computes the size of the serialized data, without storing it.
class KM_SERIALIZATION_API SizeStream final : public IStream
{
public:
	//! @brief Construct a stream with a total size of 0.
	explicit SizeStream() noexcept;

	//! @brief Get the total size computed by this object.
	//! @return The total size computed.
	std::size_t GetTotalSize() const noexcept;

	//! @brief Reset the stream's counters to 0.
	void Reset() noexcept;

	// ~IStream
	virtual std::size_t Write(Span<std::byte const> t_buffer) noexcept override;
	virtual std::size_t Tell() const noexcept override;
	virtual std::size_t Seek(std::ptrdiff_t t_offset, ESeekMode t_mode) override;
	// ~IStream

private:
	//! @brief Set the new cursor position.
	//! The total size is updated if necessary.
	//! @param t_cursor The new cursor position.
	void SetCursor(std::size_t t_cursor) noexcept;

private:
	std::size_t m_cursor;
	std::size_t m_totalSize;
};
}
