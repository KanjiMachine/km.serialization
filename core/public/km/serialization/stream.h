//!
//! \file   km/serialization/stream.h
//! \author KanjiMachine
//! \brief  Serialization stream interface.
//!

#pragma once

// C++
#include <cstddef>

// km.common
#include <km/bit_mask.h>
#include <km/span.h>

namespace km::serialization
{

//! \brief Serialization stream size and offset type.
//! \details It's a signed integral type with at least 64 bits.
using stream_size = std::int_least64_t;

//! \brief Enum defining how the cursor's position will be adjusted before applying the offset.
enum class seek_mode
{
	//! \brief Don't change the cursor's position.
	offset,
	//! \brief Set the cursor position to the beginning of the stream.
	begin,
	//! \brief Set the cursor position to the end of the stream (one past the last byte).
	end
};

//! \brief Stream capabilities.
enum class stream_capability
{
	//! \brief The stream is an input stream.
	//! \details The stream supports read().
	input = bit(0),
	//! \brief The stream is an output stream.
	//! \details The stream supports write().
	output = bit(1),
	//! \brief The stream is seekable.
	//! \details The stream supports tell() and seek().
	seek = bit(2),
	//! \brief The stream is mappable.
	//! \details The stream supports map(), map_all(), map_read_only(), map_all_read_only() and unmap().
	//! 'map' implies 'input' and 'seek' as well.
	map = input | seek | bit(3)
};
KM_DEFINE_BIT_MASK_TYPE(stream_capabilities, (stream_capability))

//! \brief Inteface for serialization streams.
//! \details A stream object determines WHERE the data is stored (the destination); it doesn't care about neither HOW (the format) nor WHAT (the source data).
//! A valid stream is either an input-only stream (it supports read() but not write()), an output-only stream (it supports write() but not read()) or a full-duplex stream (it supports both read() and write()).
//! A stream can be seekable; seekable streams have a "cursor" that can be moved back and forth in order to read from/write to a specific position in the stream (also called "offset"); full-duplex seekable streams share a single cursor for both read and write operations.
//! A stream can be mappable; mappable streams support memory-mapped I/O (mmio), which allows to map a portion of the stream's data into program memory for direct access, as if it was an ordinary byte array.
//! There's no method to close a stream; the stream is closed when the object is destroyed (RAII paradigm).
//! Stream operations (read/write/seek/tell) and mmio operations (map/unmap) cannot be mixed on the same stream; switching between the two APIs requires flushing the stream; implementations are allowed to relax these two requirements.
//! \note Stream implementations are not required to re-implement the methods that are incompatible with the capabilities specified on construction.
class stream
{
public:
	virtual ~stream() noexcept;

	//! \brief Check if this stream is valid.
	//! \return true if it's valid; false otherwise.
	bool is_valid() const noexcept;

	//! \brief Test if this stream is an input stream or not.
	//! \details Full-duplex streams and mappable streams are input streams.
	//! \return true if this stream is an input stream; false otherwise.
	bool is_input() const noexcept;

	//! \brief Test if this stream is an output stream or not.
	//! \details Full-duplex streams are output streams.
	//! \return true if this stream is an output stream; false otherwise.
	bool is_output() const noexcept;

	//! \brief Test if this stream is seekable or not.
	//! \details Mappable streams are seekable streams.
	//! \return true if this stream is a seekable stream; false otherwise.
	bool is_seekable() const noexcept;

	//! \brief Test if this stream is mappable or not.
	//! \return true if this stream is a mappable stream; false otherwise.
	bool is_mappable() const noexcept;

	//! \brief Restrict the set of capabilities of this stream.
	//! \details If the restriction brings the stream into an invalid state, then the operation is not performed.
	//! \param t_allowed_capabilities List of allowed capabilities; the capabilities that aren't in this list will be removed from the stream.
	//! \return true if the capabilities have been restricted; false otherwise.
	//! \note Capability restriction should be performed before the stream is used as source for archives or filter streams, because capability changes don't propagate.
	bool restrict_capabilities(stream_capabilities t_allowed_capabilities) noexcept;

	//! \brief Read data from this stream.
	//! \details For non-input streams, the behavior of this function is undefined.
	//! \note This function is part of the stream API. Do not mix it with the mmio API on the same stream at the same time.
	//! \param t_buffer Where to write the data; the size of the span specifies how many bytes will be read.
	//! \return The amount of bytes effectively read.
	virtual stream_size read(span<std::byte> t_buffer);

	//! \brief Write data to this stream.
	//! \details For non-output streams, the behavior of this function is undefined.
	//! \note This function is part of the stream API. Do not mix it with the mmio API on the same stream at the same time.
	//! \param t_buffer The data to write; the size of the span specifies how many bytes will be written.
	//! \return The amount of bytes effectively written.
	virtual stream_size write(span<std::byte const> t_buffer);

	//! \brief Get the position of the stream's cursor.
	//! \details For non-seekable streams, the behavior of this function is undefined.
	//! \note This function is part of the stream API. Do not mix it with the mmio API on the same stream at the same time.
	//! \return An integral value representing the offset of the cursor from the beginning of the stream.
	virtual stream_size tell() const;

	//! \brief Change the position of the stream's cursor.
	//! \details It's implementation-defined whether seeking past the end of the stream extends the stream's content or not.
	//! For non-seekable streams, the behavior of this function is undefined.
	//! \note This function is part of the stream API. Do not mix it with the mmio API on the same stream at the same time.
	//! \param t_offset The offset to apply after the cursor's position has been manipulated according to the seek mode.
	//! \param t_mode How to manipulate the cursor's position before applying the offset.
	//! \return The new position of the stream's cursor (same as tell() after this seek()).
	virtual stream_size seek(stream_size t_offset, seek_mode t_mode = seek_mode::offset);

	//! \brief Map a specific range of the stream into program memory for direct read/write access (memory-mapped I/O).
	//! \details The resulting mapped range might be smaller than the requested one.
	//! For non-mappable streams, the behavior of this function is undefined.
	//! \note This function is part of the mmio API. Do not mix it with the stream API on the same stream at the same time.
	//! \param t_offset The start of the range to map.
	//! \param t_length The length of the range to map.
	//! \return A span representing the mapped range on success; an empty span on failure.
	virtual span<std::byte> map(stream_size t_offset, stream_size t_length);

	//! \brief Map the entire content of the stream into program memory for direct read/write access (memory-mapped I/O).
	//! \details This function is equivalent to map(0, std::numeric_limits<std::size_t>::max()).
	//! For non-mappable streams, the behavior of this function is undefined.
	//! \note This function is part of the mmio API. Do not mix it with the stream API on the same stream at the same time.
	//! \return A span representing the entire content of the file on success; an empty span otherwise.
	span<std::byte> map_all();

	//! \brief Map a specific range of the stream into program memory for direct read-only access (memory-mapped I/O).
	//! \details The resulting mapped range might be smaller than the requested one.
	//! For non-mappable streams, the behavior of this function is undefined.
	//! \note This function is part of the mmio API. Do not mix it with the stream API on the same stream at the same time.
	//! \param t_offset The start of the range to map.
	//! \param t_length The length of the range to map.
	//! \return A const span representing the mapped range on success; an empty span on failure.
	virtual span<std::byte const> map_read_only(stream_size t_offset, stream_size t_length);

	//! \brief Map the entire content of the stream into program memory for direct read-only access (memory-mapped I/O).
	//! \details This function is equivalent to map_read_only(0, std::numeric_limits<std::size_t>::max()).
	//! For non-mappable streams, the behavior of this function is undefined.
	//! \note This function is part of the mmio API. Do not mix it with the stream API on the same stream at the same time.
	//! \return A const span representing the entire content of the file on success; an empty span otherwise.
	span<std::byte const> map_all_read_only();

	//! \brief Release a memory-mapped range previously mapped on this stream.
	//! \details Streams are required to release all the memory mappings upon destruction, so calling this method is not necessary; however, unmapping might release resources that are not necessary anymore, and it might be important if the stream is still in use.
	//! For non-mappable streams, the behavior of this function is undefined.
	//! \note This function is part of the mmio API. Do not mix it with the stream API on the same stream at the same time.
	//! \param t_buffer A span representing a range previously mapped by this stream.
	//! \return true if the range was unmapped successfully; false otherwise.
	virtual bool unmap(span<std::byte const> t_buffer);

	//! \brief Wait for pending I/O operations to complete on the stream.
	//! \details Streams might employ a variety of strategies to ensure optimal I/O performance, like asynchronous I/O, buffered I/O etc. This operation brings the stream to a known, safe state.
	//! Flushing the stream is required in order to switch from using the stream API to the mmio API and viceversa, unless the implementation states otherwise.
	//! What this operation does exactly is implementation-specific; for some streams it might be a no-op, while for others it might be a very expensive operation.
	//! \return true if the operation succeeded; false otherwise; if the operation fails, then the stream is left in an unspecified state; implementations are allowed to specify a well-defined state after a failed flush.
	virtual bool flush() = 0;

protected:
	//! \brief Initialize the stream with the given capabilities.
	//! \param t_capabilities The capabilities of this stream.
	explicit stream(stream_capabilities t_capabilities);

private:
	stream_capabilities m_capabilities;
};

}

#include "stream.inl"
