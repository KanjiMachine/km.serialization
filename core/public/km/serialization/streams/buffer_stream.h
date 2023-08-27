//!
//! @file   km/serialization/streams/buffer_stream.h
//! @author KanjiMachine
//! @brief  Serialization stream that keeps data in an internal buffer.
//!

#pragma once

// C++
#include <cstddef>
#include <vector>

#include "../stream.h"

namespace km::serialization
{

//! @brief Serialization stream using an internal resizable memory buffer as backing storage.
//! Mixing stream operations and mmio operations is safe on this stream; flushing this stream is a no-op.
class KM_SERIALIZATION_API buffer_stream final : public stream
{
public:
	//! @brief Create a buffer_stream and set the internal buffer's initial size.
	//! @param t_initial_size The initial size of the internal buffer.
	explicit buffer_stream(std::size_t t_initial_size = 0);
	~buffer_stream();

	//! @brief Access the internal buffer's content.
	//! @return A span of the internal buffer.
	span<std::byte> get_buffer() noexcept;

	//! @brief Access the internal buffer's content.
	//! @return A span of the internal buffer.
	span<std::byte const> get_buffer() const noexcept;

	//! @brief resize the internal buffer.
	//! @param t_size The new size.
	void resize_buffer(std::size_t t_size);

	//! @brief Clear the internal buffer.
	void clear_buffer() noexcept;

	//! @brief Steal the buffer owned by this object.
	//! The object's state after this method returns will be as if clear_buffer() was called.
	//! @note Don't use this method if the calling code doesn't share the memory allocator with this library.
	//! @return The internal buffer previously owned by this object.
	std::vector<std::byte> take_buffer() noexcept;

	//! @brief Pass an external buffer to this stream.
	//! The stream will move the argument buffer to its internal one.
	//! @note Don't use this method if the calling code doesn't share the memory allocator with this library.
	//! @param t_buffer The buffer that this stream will "steal".
	void use_buffer(std::vector<std::byte>&& t_buffer) noexcept;

	// stream
	virtual std::size_t read(span<std::byte> t_buffer) noexcept override;
	virtual std::size_t write(span<std::byte const> t_buffer) override;
	virtual std::size_t tell() const noexcept override;
	virtual std::size_t seek(std::ptrdiff_t t_offset, seek_mode t_mode) override;
	virtual span<std::byte> map(std::size_t t_offset, std::size_t t_length) override;
	virtual span<std::byte const> map_read_only(std::size_t t_offset, std::size_t t_length) noexcept override;
	virtual bool unmap(span<std::byte const> t_buffer) noexcept override;
	virtual bool flush() noexcept override;
	// ~stream

private:
	std::vector<std::byte> m_buffer;
	std::size_t m_cursor;
};

}
