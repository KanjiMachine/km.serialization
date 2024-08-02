//!
//! \file   km/serialization/streams/buffer_view_stream.h
//! \author KanjiMachine
//! \brief  Serialization stream using an external non-resizable buffer as backing storage.
//!

#pragma once

// C++
#include <cstddef>

// km.common
#include <km/span.h>

#include "../stream.h"

namespace km::serialization
{

//! \brief Serialization stream using an external non-resizable buffer as backing storage.
//! \details Mixing stream operations and mmio operations is safe on this stream; flushing this stream is a no-op.
class buffer_view_stream final : public stream
{
public:
	//! \brief Create a buffer_view_stream from a buffer.
	//! \param t_buffer The buffer.
	KM_SERIALIZATION_API explicit buffer_view_stream(span<std::byte> t_buffer) noexcept;

	//! \brief Access the buffer's content.
	//! \return A span of the internal buffer.
	KM_SERIALIZATION_API span<std::byte> get_buffer() const noexcept;

	//! \brief Assign a new buffer to this stream.
	//! \param t_buffer The new buffer.
	KM_SERIALIZATION_API void set_buffer(span<std::byte> t_buffer) noexcept;

	// stream
	KM_SERIALIZATION_API virtual stream_size read(span<std::byte> t_buffer) noexcept override;
	KM_SERIALIZATION_API virtual stream_size write(span<std::byte const> t_buffer) noexcept override;
	KM_SERIALIZATION_API virtual stream_size tell() const noexcept override;
	KM_SERIALIZATION_API virtual stream_size seek(std::ptrdiff_t t_offset, seek_mode t_mode) noexcept override;
	KM_SERIALIZATION_API virtual span<std::byte> map(stream_size t_offset, stream_size t_length) noexcept override;
	KM_SERIALIZATION_API virtual span<std::byte const> map_read_only(stream_size t_offset, stream_size t_length) noexcept override;
	KM_SERIALIZATION_API virtual bool unmap(span<std::byte const> t_buffer) noexcept override;
	KM_SERIALIZATION_API virtual bool flush() noexcept override;
	// ~stream

private:
	span<std::byte> m_buffer;
	stream_size m_cursor;
};

//! \brief Serialization stream using an external non-resizable read-only buffer as backing storage.
//! \details Mixing stream operations and mmio operations is safe on this stream; flushing this stream is a no-op.
class const_buffer_view_stream final : public stream
{
public:
	//! \brief Create a const_buffer_view_stream from a buffer.
	//! \param t_buffer The buffer.
	KM_SERIALIZATION_API explicit const_buffer_view_stream(span<std::byte const> t_buffer) noexcept;

	//! \brief Access the buffer's content.
	//! \return A span of the internal buffer.
	KM_SERIALIZATION_API span<std::byte const> get_buffer() const noexcept;

	//! \brief Assign a new buffer to this stream.
	//! \param t_buffer The new buffer.
	KM_SERIALIZATION_API void set_buffer(span<std::byte const> t_buffer) noexcept;

	// stream
	KM_SERIALIZATION_API virtual stream_size read(span<std::byte> t_buffer) noexcept override;
	KM_SERIALIZATION_API virtual stream_size tell() const noexcept override;
	KM_SERIALIZATION_API virtual stream_size seek(std::ptrdiff_t t_offset, seek_mode t_mode) noexcept override;
	KM_SERIALIZATION_API virtual span<std::byte const> map_read_only(stream_size t_offset, stream_size t_length) noexcept override;
	KM_SERIALIZATION_API virtual bool unmap(span<std::byte const> t_buffer) noexcept override;
	KM_SERIALIZATION_API virtual bool flush() noexcept override;
	// ~stream

private:
	span<std::byte const> m_buffer;
	stream_size m_cursor;
};

}
