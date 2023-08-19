//!
//! @file   km/serialization/stream.h
//! @author KanjiMachine
//! @brief  Serialization stream interface.
//!

#pragma once

// C++
#include <cstddef>

// km.common
#include <km/bit_mask.h>
#include <km/span.h>

namespace km::serialization
{

//! @brief Enum defining how the cursor's position will be adjusted before applying the offset.
enum class seek_mode
{
	//! @brief Don't change the cursor's position.
	offset,
	//! @brief Set the cursor position to the beginning of the stream.
	start,
	//! @brief Set the cursor position to the end of the stream (one past the last byte).
	end
};

//! @brief Stream capabilities.
enum class stream_capability
{
	//! @brief The stream is an input stream and supports the read() operation.
	input = bit(0),
	//! @brief The stream is an output stream and supports the write() operation.
	output = bit(1),
	//! @brief The stream is a seekable stream and supports the tell() and seek() operations.
	seek = bit(2),
	//! @brief The stream is a mappable stream and supports the map(), map_read_only() and unmap() operations.
	map = bit(3)
};
KM_DEFINE_BIT_MASK_TYPE(stream_capabilities, stream_capability)

//! @brief Inteface for serialization streams.
//! A stream object is responsible for WHERE the data is stored.
//! Streams can be either input streams (where data is read from), output streams (where data is written to) or bidirectional streams (both input and output at the same time).
//! Streams optionally support seeking, which allows the stream "cursor" to be moved back and forth in order to read/write a specific location of the stream (e.g. files).
//! Seekable bidirectional streams share the stream "cursor" for their read and write operations.
//! Streams optionally support memory-mapped I/O, which allows to map a range of the stream's data into memory for direct access, as if it was part of the program's memory.
//! Mixing memory-mapped operations and stream-oriented operations should be avoided, as there's no guarantee that the stream supports them.
//! Streams are not concerned with HOW the data is stored (the format), as the data is fed from higher logic levels (e.g. archives).
//! Stream implementations MUST re-implement the methods that correspond to the capabilities they specify on construction.
class stream
{
public:
	virtual ~stream() noexcept = 0;

	//! @brief Check if this stream is valid (it has a valid set of capabilities).
	//! @return true if it's valid; false otherwise.
	bool is_valid() const noexcept;

	//! @brief Test if this stream is an input stream or not.
	//! Mappable streams are implicitly input streams.
	//! @return true if this stream is an input stream; false otherwise.
	bool is_input() const noexcept;

	//! @brief Test if this stream is an output stream or not.
	//! @return true if this stream is an output stream; false otherwise.
	bool is_output() const noexcept;

	//! @brief Test if this stream is a seekable stream or not.
	//! Mappable streams are implicitly seekable.
	//! @return true if this stream is a seekable stream; false otherwise.
	bool is_seekable() const noexcept;

	//! @brief Test if this stream is a mappable stream or not.
	//! @return true if this stream is a mappable stream; false otherwise.
	bool is_mappable() const noexcept;

	//! @brief Read data from this input stream.
	//! For non-input streams, the behavior of this function is undefined.
	//! @note This function is a stream-oriented operation. It should not be mixed with memory-mapped operations on the same stream.
	//! @param t_buffer Where to write the data; the size of the span specifies how many bytes will be read.
	//! @return The amount of bytes effectively read.
	virtual std::size_t read(span<std::byte> t_buffer);

	//! @brief Write data into this output stream.
	//! For non-output streams, the behavior of this function is undefined.
	//! @note This function is a stream-oriented operation. It should not be mixed with memory-mapped operations on the same stream.
	//! @param t_buffer The data to write; the size of the span specifies how many bytes will be written.
	//! @return The amount of bytes effectively written.
	virtual std::size_t write(span<std::byte const> t_buffer);

	//! @brief Get the current position of the seekable stream's cursor.
	//! For non-seekable streams, the behavior of this function is undefined.
	//! @note This function is a stream-oriented operation. It should not be mixed with memory-mapped operations on the same stream.
	//! @return An integral value representing the offset of the cursor from the beginning of the stream.
	virtual std::size_t tell() const;

	//! @brief Change the current position of the seekable stream's cursor.
	//! For non-seekable streams, the behavior of this function is undefined.
	//! @note This function is a stream-oriented operation. It should not be mixed with memory-mapped operations on the same stream.
	//! @param t_offset The offset to apply after the cursor's position has been manipulated according to the seek mode.
	//! @param t_mode How to manipulate the cursor's position before applying the offset.
	//! @return The new position of the stream's cursor (same as tell() after this seek()).
	virtual std::size_t seek(std::ptrdiff_t t_offset, seek_mode t_mode = seek_mode::offset);

	//! @brief Map a specific range of the mappable stream into program memory for direct read/write access (memory-mapped I/O).
	//! The resulting mapped range might be smaller than the requested one.
	//! For non-mappable streams, the behavior of this function is undefined.
	//! @note This function is a memory-mapped operation. It should not be mixed with stream-oriented operations on the same stream.
	//! @param t_offset The start of the range to map.
	//! @param t_length The length of the range to map.
	//! @return A span representing the mapped range on success; an empty span on failure.
	virtual span<std::byte> map(std::size_t t_offset, std::size_t t_length);

	//! @brief Map the entire content of the file into program memory for direct read/write access (memory-mapped I/O).
	//! This function is equivalent to map(0, std::numeric_limits<std::size_t>::max()).
	//! For non-mappable streams, the behavior of this function is undefined.
	//! @note This function is a memory-mapped operation. It should not be mixed with stream-oriented operations on the same stream.
	//! @return A span representing the entire content of the file on success; an empty span otherwise.
	span<std::byte> map_all();

	//! @brief Map a specific range of the mappable stream into program memory for direct read-only access (memory-mapped I/O).
	//! The resulting mapped range might be smaller than the requested one.
	//! For non-mappable streams, the behavior of this function is undefined.
	//! @note This function is a memory-mapped operation. It should not be mixed with stream-oriented operations on the same stream.
	//! @param t_offset The start of the range to map.
	//! @param t_length The length of the range to map.
	//! @return A const span representing the mapped range on success; an empty span on failure.
	virtual span<std::byte const> map_read_only(std::size_t t_offset, std::size_t t_length);

	//! @brief Map the entire content of the file into program memory for direct read-only access (memory-mapped I/O).
	//! This function is equivalent to map_read_only(0, std::numeric_limits<std::size_t>::max()).
	//! For non-mappable streams, the behavior of this function is undefined.
	//! @note This function is a memory-mapped operation. It should not be mixed with stream-oriented operations on the same stream.
	//! @return A const span representing the entire content of the file on success; an empty span otherwise.
	span<std::byte const> map_all_read_only();

	//! @brief Unmap a previosly memory-mapped I/O range for this mappable stream.
	//! Calling unmap() is not necessary, as the stream is required to release all the mappings when destroyed;
	//! it's recommended to use it to free resources while keeping the stream open.
	//! For non-mappable streams, the behavior of this function is undefined.
	//! @note This function is a memory-mapped operation. It should not be mixed with stream-oriented operations on the same stream.
	//! @param t_buffer A span representing a range previously mapped by this stream.
	//! @return true if the range was unmapped successfully; false otherwise.
	virtual bool unmap(span<std::byte const> t_buffer);

protected:
	//! @brief Initialize the stream with the given capabilities.
	//! @param t_capabilities The capabilities of this stream.
	stream(stream_capabilities t_capabilities);

private:
	stream_capabilities m_capabilities;
};

}

#include "stream.inl"
