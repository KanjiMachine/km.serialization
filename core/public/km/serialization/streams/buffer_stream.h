//!
//! \file   km/serialization/streams/buffer_stream.h
//! \author KanjiMachine
//! \brief  Serialization stream that keeps data in an internal buffer.
//!

#pragma once

// C++
#include <cstddef>
#include <vector>

#include "../stream.h"

namespace km::serialization
{

//! \brief Serialization stream using an internal resizable memory buffer as backing storage.
//! \details This stream can be seeked past the end of its buffer; the gap will be filled with 0.
//! Mixing stream operations and mmio operations is safe on this stream; flushing this stream is a no-op.
class buffer_stream final : public stream
{
public:
	//! \brief Create a buffer_stream and set the internal buffer's initial size.
	//! \param t_initial_size The initial size of the internal buffer.
	KM_SERIALIZATION_API explicit buffer_stream(stream_size t_initial_size = 0);

	KM_SERIALIZATION_API ~buffer_stream();

	//! \brief Access the internal buffer's content.
	//! \return A span of the internal buffer.
	KM_SERIALIZATION_API span<std::byte> get_buffer() noexcept;

	//! \brief Access the internal buffer's content.
	//! \return A span of the internal buffer.
	KM_SERIALIZATION_API span<std::byte const> get_buffer() const noexcept;

	//! \brief resize the internal buffer.
	//! \param t_size The new size.
	KM_SERIALIZATION_API void resize_buffer(stream_size t_size);

	//! \brief Clear the internal buffer.
	KM_SERIALIZATION_API void clear_buffer() noexcept;

	//! \brief Steal the buffer owned by this object.
	//! \details The object's state after this method returns will be as if clear_buffer() was called.
	//! \note Don't use this method if the calling code doesn't share the memory allocator with this library.
	//! \return The internal buffer previously owned by this object.
	KM_SERIALIZATION_API std::vector<std::byte> take_buffer() noexcept;

	//! \brief Pass an external buffer to this stream.
	//! \details The stream will move the argument buffer to its internal one.
	//! \note Don't use this method if the calling code doesn't share the memory allocator with this library.
	//! \param t_buffer The buffer that this stream will "steal".
	KM_SERIALIZATION_API void use_buffer(std::vector<std::byte>&& t_buffer) noexcept;

	// stream
	KM_SERIALIZATION_API virtual stream_size read(span<std::byte> t_buffer) noexcept override;
	KM_SERIALIZATION_API virtual stream_size write(span<std::byte const> t_buffer) override;
	KM_SERIALIZATION_API virtual stream_size tell() const noexcept override;
	KM_SERIALIZATION_API virtual stream_size seek(stream_size t_offset, seek_mode t_mode) override;
	KM_SERIALIZATION_API virtual span<std::byte> map(stream_size t_offset, stream_size t_length) override;
	KM_SERIALIZATION_API virtual span<std::byte const> map_read_only(stream_size t_offset, stream_size t_length) noexcept override;
	KM_SERIALIZATION_API virtual bool unmap(span<std::byte const> t_buffer) noexcept override;
	KM_SERIALIZATION_API virtual bool flush() noexcept override;
	// ~stream

private:
	std::vector<std::byte> m_buffer;
	stream_size m_cursor;
};

}
