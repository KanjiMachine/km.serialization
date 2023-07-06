//!
//! @file   km/serialization/streams/buffer_view_stream.h
//! @author KanjiMachine
//! @brief  Serialization stream that keeps data in an external, non-resizable buffer.
//!

#pragma once

#include "../stream.h"

// KM.Common
#include <KM/Span.h>

// C++
#include <cstddef>

namespace km::serialization
{
//! @brief Mappable I/O stream that stores the data using an external fixed-size buffer.
class KM_SERIALIZATION_API BufferViewStream final : public IStream
{
public:
	//! @brief Create a BufferViewStream from a buffer.
	//! @param t_buffer The buffer.
	explicit BufferViewStream(Span<std::byte> t_buffer) noexcept;

	//! @brief Access the buffer's content.
	//! @return A span of the internal buffer.
	Span<std::byte> GetBuffer() const noexcept;

	//! @brief Assign a new buffer to this stream.
	//! @param t_buffer The new buffer.
	void SetBuffer(Span<std::byte> t_buffer) noexcept;

	// IStream
	virtual std::size_t Read(Span<std::byte> t_buffer) noexcept override;
	virtual std::size_t Write(Span<std::byte const> t_buffer) noexcept override;
	virtual std::size_t Tell() const noexcept override;
	virtual std::size_t Seek(std::ptrdiff_t t_offset, ESeekMode t_mode) override;
	virtual Span<std::byte> Map(std::size_t t_offset, std::size_t t_length) noexcept override;
	virtual Span<std::byte const> MapReadOnly(std::size_t t_offset, std::size_t t_length) noexcept override;
	virtual bool Unmap(Span<std::byte const> t_buffer) noexcept override;
	// ~IStream

private:
	Span<std::byte> m_buffer;
	std::size_t m_cursor;
};

//! @brief Mappable input stream that exposes an immutable buffer via the serialization stream API.
class KM_SERIALIZATION_API ConstBufferViewStream final : public IStream
{
public:
	//! @brief Create a ConstBufferViewStream from a buffer.
	//! @param t_buffer The buffer.
	explicit ConstBufferViewStream(Span<std::byte const> t_buffer) noexcept;

	//! @brief Access the buffer's content.
	//! @return A span of the internal buffer.
	Span<std::byte const> GetBuffer() const noexcept;

	//! @brief Assign a new buffer to this stream.
	//! @param t_buffer The new buffer.
	void SetBuffer(Span<std::byte const> t_buffer) noexcept;

	// IStream
	virtual std::size_t Read(Span<std::byte> t_buffer) noexcept override;
	virtual std::size_t Tell() const noexcept override;
	virtual std::size_t Seek(std::ptrdiff_t t_offset, ESeekMode t_mode) override;
	virtual Span<std::byte const> MapReadOnly(std::size_t t_offset, std::size_t t_length) noexcept override;
	virtual bool Unmap(Span<std::byte const> t_buffer) noexcept override;
	// ~IStream

private:
	Span<std::byte const> m_buffer;
	std::size_t m_cursor;
};
}
