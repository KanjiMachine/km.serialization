//!
//! @file   km/serialization/streams/buffer_view_stream.h
//! @author KanjiMachine
//! @brief  Serialization stream that keeps data in an external, non-resizable buffer.
//!

#pragma once

// C++
#include <cstddef>

// km.common
#include <km/span.h>

#include "../stream.h"

namespace km::serialization
{

//! @brief Mappable I/O stream that stores the data using an external fixed-size buffer.
class KM_SERIALIZATION_API buffer_view_stream final : public stream
{
public:
	//! @brief Create a buffer_view_stream from a buffer.
	//! @param t_buffer The buffer.
	explicit buffer_view_stream(span<std::byte> t_buffer) noexcept;

	//! @brief Access the buffer's content.
	//! @return A span of the internal buffer.
	span<std::byte> get_buffer() const noexcept;

	//! @brief Assign a new buffer to this stream.
	//! @param t_buffer The new buffer.
	void set_buffer(span<std::byte> t_buffer) noexcept;

	// stream
	virtual std::size_t read(span<std::byte> t_buffer) noexcept override;
	virtual std::size_t write(span<std::byte const> t_buffer) noexcept override;
	virtual std::size_t tell() const noexcept override;
	virtual std::size_t seek(std::ptrdiff_t t_offset, seek_mode t_mode) noexcept override;
	virtual span<std::byte> map(std::size_t t_offset, std::size_t t_length) noexcept override;
	virtual span<std::byte const> map_read_only(std::size_t t_offset, std::size_t t_length) noexcept override;
	virtual bool unmap(span<std::byte const> t_buffer) noexcept override;
	// ~stream

private:
	span<std::byte> m_buffer;
	std::size_t m_cursor;
};

//! @brief Mappable input stream that exposes an immutable buffer via the serialization stream API.
class KM_SERIALIZATION_API const_buffer_view_stream final : public stream
{
public:
	//! @brief Create a const_buffer_view_stream from a buffer.
	//! @param t_buffer The buffer.
	explicit const_buffer_view_stream(span<std::byte const> t_buffer) noexcept;

	//! @brief Access the buffer's content.
	//! @return A span of the internal buffer.
	span<std::byte const> get_buffer() const noexcept;

	//! @brief Assign a new buffer to this stream.
	//! @param t_buffer The new buffer.
	void set_buffer(span<std::byte const> t_buffer) noexcept;

	// stream
	virtual std::size_t read(span<std::byte> t_buffer) noexcept override;
	virtual std::size_t tell() const noexcept override;
	virtual std::size_t seek(std::ptrdiff_t t_offset, seek_mode t_mode) noexcept override;
	virtual span<std::byte const> map_read_only(std::size_t t_offset, std::size_t t_length) noexcept override;
	virtual bool unmap(span<std::byte const> t_buffer) noexcept override;
	// ~stream

private:
	span<std::byte const> m_buffer;
	std::size_t m_cursor;
};

}
