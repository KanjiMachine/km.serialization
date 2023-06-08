//!
//! @file   KM/Serialization/Stream.h
//! @author KanjiMachine
//! @brief  Serialization stream interface.
//!

#pragma once

// KM.Common
#include <KM/BitMask.h>
#include <KM/Span.h>

// C++
#include <cstddef>

namespace km::serialization
{
//! @brief Enum defining how the cursor's position will be adjusted before applying the offset.
enum class ESeekMode
{
	//! @brief Don't change the cursor's position.
	Offset,
	//! @brief Set the cursor position to the beginning of the stream.
	Start,
	//! @brief Set the cursor position to the end of the stream (one past the last byte).
	End
};

//! @brief Inteface for serialization streams.
//! A stream object is responsible for WHERE the data is stored.
//! Streams can be either input streams (where data is read from), output streams (where data is written to) or bidirectional streams (both input and output at the same time).
//! Streams optionally support seeking, which allows the stream "cursor" to be moved back and forth in order to read/write a specific location of the stream (e.g. files).
//! Seekable bidirectional streams share the stream "cursor" for their read and write operations.
//! Streams optionally support memory-mapped I/O, which allows to map a range of the stream's data into memory for direct access, as if it was part of the program's memory.
//! Streams are not concerned with HOW the data is stored (the format), as the data is fed from higher logic levels (e.g. archives).
//! Stream implementations MUST re-implement the methods that correspond to the capabilities they specify on construction. Calling a method that is not supported by the stream
//! according to its capabilities will result in a LogicError exception being thrown.
struct IStream
{
protected:
	//! @brief The capabilities of this stream.
	enum class ECapability
	{
		//! @brief The stream is an input stream and supports the Read() operation.
		Input = bit(0),
		//! @brief The stream is an output stream and supports the Write() operation.
		Output = bit(1),
		//! @brief The stream is a seekable stream and supports the Tell() and Seek() operations.
		Seek = bit(2),
		//! @brief The stream is a mappable stream and supports the Map(), MapReadOnly() and Unmap() operations.
		Map = bit(3)
	};
	KM_DEFINE_CLASS_BITMASK_TYPE(Capabilities, ECapability)

public:
	virtual ~IStream() noexcept = 0;

	//! @brief Test if this stream is an input stream or not.
	//! Mappable streams are implicitly input streams.
	//! @return true if this stream is an input stream; false otherwise.
	bool IsInput() const noexcept;

	//! @brief Test if this stream is an output stream or not.
	//! @return true if this stream is an output stream; false otherwise.
	bool IsOutput() const noexcept;

	//! @brief Test if this stream is a seekable stream or not.
	//! Mappable streams are implicitly seekable.
	//! @return true if this stream is a seekable stream; false otherwise.
	bool IsSeekable() const noexcept;

	//! @brief Test if this stream is a mappable stream or not.
	//! @return true if this stream is a mappable stream; false otherwise.
	bool IsMappable() const noexcept;

	//! @brief Read data from this input stream.
	//! This operation is supported only for input streams.
	//! @param t_buffer Where to write the data; the size of the span specifies how many bytes will be read.
	//! @return The amount of bytes effectively read.
	virtual std::size_t Read(Span<std::byte> t_buffer);

	//! @brief Write data into this output stream.
	//! This operation is supported only for output streams.
	//! @param t_buffer The data to write; the size of the span specifies how many bytes will be written.
	//! @return The amount of bytes effectively written.
	virtual std::size_t Write(Span<std::byte const> t_buffer);

	//! @brief Get the current position of the seekable stream's cursor.
	//! This operation is supported only for seekable streams.
	//! @return An integral value representing the offset of the cursor from the beginning of the stream.
	virtual std::size_t Tell() const;

	//! @brief Change the current position of the seekable stream's cursor.
	//! This operation is supported only for seekable streams.
	//! @param t_offset The offset to apply after the cursor's position has been manipulated according to the seek mode.
	//! @param t_mode How to manipulate the cursor's position before applying the offset.
	//! @return The new position of the stream's cursor (same as Tell() after this Seek()).
	virtual std::size_t Seek(std::ptrdiff_t t_offset, ESeekMode t_mode = ESeekMode::Offset);

	//! @brief Map a specific range of the mappable stream into program memory for direct read/write access (memory-mapped I/O).
	//! The resulting mapped range might be smaller than the requested one.
	//! This operation is supported only for mappable streams.
	//! @param t_offset The start of the range to map.
	//! @param t_length The length of the range to map.
	//! @return A span representing the mapped range on success; an empty span on failure.
	virtual Span<std::byte> Map(std::size_t t_offset, std::size_t t_length);

	//! @brief Map a specific range of the mappable stream into program memory for direct read-only access (memory-mapped I/O).
	//! The resulting mapped range might be smaller than the requested one.
	//! This operation is supported only for mappable streams.
	//! @param t_offset The start of the range to map.
	//! @param t_length The length of the range to map.
	//! @return A const span representing the mapped range on success; an empty span on failure.
	virtual Span<std::byte const> MapReadOnly(std::size_t t_offset, std::size_t t_length);

	//! @brief Unmap a previosly memory-mapped I/O range for this mappable stream.
	//! Calling Unmap() is not necessary, as the stream is required to release all the mappings when destroyed;
	//! it's recommended to use it to free resources while keeping the stream open.
	//! This operation is supported only for mappable streams.
	//! @param t_buffer A span representing a range previously mapped by this stream.
	//! @return true if the range was unmapped successfully; false otherwise.
	virtual bool Unmap(Span<std::byte const> t_buffer);

protected:
	//! @brief Initialize the stream with the given capabilities.
	//! At least one between Input and Output must be specified, otherwise an exception of type LogicError will be thrown.
	//! @param t_capabilities The capabilities of this stream.
	IStream(Capabilities t_capabilities);

private:
	Capabilities m_capabilities;
};
}

#include "Stream.inl"
