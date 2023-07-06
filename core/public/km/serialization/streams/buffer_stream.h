//!
//! @file   km/serialization/streams/buffer_stream.h
//! @author KanjiMachine
//! @brief  Serialization stream that keeps data in an internal buffer.
//!

#pragma once

#include "../stream.h"

// C++
#include <cstddef>
#include <vector>

namespace km::serialization
{
//! @brief Mappable I/O stream that stores the data using an internal resizable in-memory buffer.
//! The memory buffer grows automatically when data is written past its end.
class KM_SERIALIZATION_API BufferStream final : public IStream
{
public:
	//! @brief Create a BufferStream and set the internal buffer's initial size.
	//! @param t_initialSize The initial size of the internal buffer.
	explicit BufferStream(std::size_t t_initialSize = 0);
	~BufferStream();

	//! @brief Access the internal buffer's content.
	//! @return A span of the internal buffer.
	Span<std::byte> GetBuffer() noexcept;

	//! @brief Access the internal buffer's content.
	//! @return A span of the internal buffer.
	Span<std::byte const> GetBuffer() const noexcept;

	//! @brief Resize the internal buffer.
	//! @param t_size The new size.
	void ResizeBuffer(std::size_t t_size);

	//! @brief Clear the internal buffer.
	void ClearBuffer() noexcept;

	//! @brief Steal the buffer owned by this object.
	//! The object's state after this method returns will be as if ClearBuffer() was called.
	//! @note Don't use this method if the calling code doesn't share the memory allocator with this library.
	//! @return The internal buffer previously owned by this object.
	std::vector<std::byte> TakeBuffer() noexcept;

	//! @brief Pass an external buffer to this stream.
	//! The stream will move the argument buffer to its internal one.
	//! @note Don't use this method if the calling code doesn't share the memory allocator with this library.
	//! @param t_buffer The buffer that this stream will "steal".
	void UseBuffer(std::vector<std::byte>&& t_buffer) noexcept;

	// IStream
	virtual std::size_t Read(Span<std::byte> t_buffer) noexcept override;
	virtual std::size_t Write(Span<std::byte const> t_buffer) override;
	virtual std::size_t Tell() const noexcept override;
	virtual std::size_t Seek(std::ptrdiff_t t_offset, ESeekMode t_mode) override;
	virtual Span<std::byte> Map(std::size_t t_offset, std::size_t t_length) override;
	virtual Span<std::byte const> MapReadOnly(std::size_t t_offset, std::size_t t_length) noexcept override;
	virtual bool Unmap(Span<std::byte const> t_buffer) noexcept override;
	// ~IStream

private:
	std::vector<std::byte> m_buffer;
	std::size_t m_cursor;
};
}
