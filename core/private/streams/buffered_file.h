//!
//! @file   streams/buffered_file.h
//! @author KanjiMachine
//! @brief  Buffered I/O functionality for file streams.
//!

#pragma once

// C++
#include <cstddef>
#include <memory>
#include <optional>

// km.common
#include <km/span.h>

#include "stream.h"

namespace km::serialization::streams_utils
{

//! @brief Base class that provides the custom user-space I/O buffering mechanism.
//! This class is employed through the CRTP pattern, and it requires the following methods to be defined in Derived:
//!   std::size_t do_read(std::byte* t_input_buffer, std::size_t t_amount);
//!   std::size_t do_write(std::byte const* t_output_buffer, std::size_t t_amount);
//!   std::size_t do_seek(std::ptrdiff_t t_offset, seek_mode t_mode);
//!   void* do_map(std::size_t t_offset, std::size_t t_length, bool t_can_write);
//!   bool do_unmap(void* t_address, std::size_t t_length);
//!   void do_flush(void* t_address, std::size_t t_length);
//!   static std::uintptr_t get_map_alignment();
template<typename Derived>
class buffered_file
{
	//! @brief Struct holding information about a memory-mapped region.
	struct memory_mapped_region_info
	{
		//! @brief The address where the mapped region starts (it's the address returned by ::mmap() + some offset).
		std::byte* address;

		//! @brief The length of the mapped region.
		std::size_t length;

		//! @brief If true, then it's possible to write in the memory range.
		bool can_write;

		//! @brief Compute the range used for do_unmap() and similar calls.
		//! @return A tuple of (address, length) to be used with ::munmap() and ::msync().
		auto get_map_range() const noexcept;

		bool operator<(memory_mapped_region_info const& t_other) const noexcept;

		bool operator==(memory_mapped_region_info const& t_other) const noexcept;
	};

public:
	buffered_file();
	~buffered_file();

	//! @brief Check if there are any I/O errors.
	//! @return true if errors occurred; false otherwise.
	bool has_error() const noexcept;

	//! @brief Set the error state on this file.
	void set_error() noexcept;

	//! @brief Mark the file as full duplex (both read and write).
	void set_rw();

	//! @brief Mark the file as seekable.
	void set_seekable();

	//! @brief Get the current file size.
	//! @return An optional containing the file's current size (buffered data is taken into account) if file size is tracked; an empty optional otherwise.
	std::optional<std::size_t> get_file_size() const noexcept;

	//! @brief Set the file size.
	//! @param t_file_size The file size.
	void set_file_size(std::size_t t_file_size);

	//! @brief Setup the I/O buffers.
	//! The file description's direction and ability to be seeked determines how the I/O buffers are configured, so that information must be setup first.
	//! @param t_block_size The I/O block size.
	void setup_io_buffers(std::size_t block_size);

	//! @brief Read data from this file.
	//! @param t_input_buffer Buffer to fill with the data being read.
	//! @return The amount of bytes read.
	std::size_t read(span<std::byte> t_input_buffer);

	//! @brief Write data to this file.
	//! @param t_output_buffer Buffer containing the data to write.
	//! @return The amount of bytes written.
	std::size_t write(span<std::byte const> t_output_buffer);

	//! @brief Get the current cursor position.
	//! @return The current cursor position.
	std::size_t get_cursor() const noexcept;

	//! @brief Move the cursor (seek).
	//! Moving the cursor will flush the I/O buffer. @todo Avoid flushing under certain conditions.
	//! It's the caller's responsibility to ensure that the file descriptor is seekable before calling this function.
	//! @param t_offset The offset to apply after the cursor's position has been manipulated according to the seek mode.
	//! @param t_mode How to manipulate the cursor's position before applying the offset.
	//! @return true if the operation was completed successfully; false otherwise.
	bool move_cursor(std::ptrdiff_t t_offset, seek_mode t_mode);

	//! @brief Maps a region of the file into the virtual memory address space of the process.
	//! @param t_offset The offset from the beginning of the file where the mapping should start.
	//! @param t_length The length of the area to map.
	//! @param t_can_write Whether the mapped region should be writable.
	//! @return The memory-mapped region (either read-only or read-write, depending on t_can_write), as a span of bytes.
	span<std::byte> map(std::size_t t_offset, std::size_t t_length, bool t_can_write = true);

	//! @brief Unmap a previously mapped memory area.
	//! @param t_buffer The buffer corresponding to the memory area to unmap.
	//! @return true if the range was unmapped successfully, even if the mapping didn't exist; false if an error occurred.
	bool unmap(span<std::byte const> t_buffer);

	//! @brief Flush the write buffer (if present).
	void flush();

protected:
	//! @brief Cleanup the internal state, flushing buffers and memory-mapped I/O.
	//! This function MUST be called in the destructor of the derived class.
	void cleanup();

private:
	//! @brief Retrieve the I/O buffer pointer, size and offset for write operations.
	//! Read and write operations might use the same set of information or a distinct set, depending on the configuration.
	//! @return A tuple containing the buffer pointer as first element, a pointer to the size as second element, and a pointer to the offset as third.
	auto get_write_buffer_info();

	//! @brief Read bytes directly from the file, bypassing the I/O buffer.
	//! @param t_input_buffer Where to store the bytes being read; it must be advanced by the amount of bytes actually read.
	//! @param t_amount How many bytes to read.
	//! @return true if the read operation succeeded (although it might have read less bytes); false otherwise.
	void read_unbuffered(std::byte*& t_input_buffer, std::size_t t_amount);

	//! @brief Write bytes directly to the file, bypassing the I/O buffer.
	//! @param t_output_buffer Where the bytes to write are stored; it must be advanced by the amount of bytes actually written.
	//! @param t_amount How many bytes to write.
	//! @return true if the write operation succeeded; false otherwise.
	void write_unbuffered(std::byte const*& t_output_buffer, std::size_t t_amount);

	//! @brief Read bytes from the read buffer.
	//! If there's not enough bytes in the read buffer to fulfill the request, then it attempts to refill the buffer.
	//! @param t_input_buffer Pointer to the receiving buffer; it must be advanced by the amount of bytes actually read.
	//! @param t_amount How many bytes to read.
	//! @return true if the read operation succeeded (fill_buffer() may fail); false otherwise.
	bool read_buffered(std::byte*& t_input_buffer, std::size_t t_amount);

	//! @brief Write bytes to the write buffer.
	//! If the write buffer is full, then nothing happens.
	//! @param t_output_buffer Pointer to the sending buffer; it must be advanced by the amount of bytes actually written.
	//! @param t_amount How many bytes to write.
	void write_buffered(std::byte const*& t_output_buffer, std::size_t t_amount);

	//! @brief Fill the read buffer.
	//! If the read buffer is full, then nothing happens.
	//! @return true if the operation succeeded; false otherwise.
	bool fill_read_buffer();

	//! @brief Flush the read buffer and reset its state.
	//! If the buffer is dirty (only possible if there's a single shared I/O buffer), then its contents will be written to file.
	//! If the file descriptor is seekable, then it's the same as calling flush_shared_buffer().
	//! @return true if the operation succeeded; false otherwise.
	bool flush_read_buffer();

	//! @brief Flush the write buffer and reset its state.
	//! If the buffer is dirty, then its contents will be written to file.
	//! If the file descriptor is seekable, then it's the same as calling flush_shared_buffer().
	//! @return true if the operation succeeded; false otherwise.
	bool flush_write_buffer();

	//! @brief Flush the shared I/O buffer.
	//! This function is used by flush_read_buffer() and flush_write_buffer() when the buffer is shared (that is, when the file descriptor is seekable).
	//! Only flush_read_buffer() and flush_write_buffer() can call this function.
	//! @return true if the operation completed successfully; false otherwise.
	bool flush_shared_buffer();

	//! @brief Flush all the memory-mapped regions marked as writeable.
	void flush_mapped_memory();

private:
	//! @brief If true, then file size information is available.
	bool m_has_file_size : 1;

	//! @brief If true, then the file descriptor is full-duplex (read and write).
	bool m_is_rw : 1;

	//! @brief If true, then the file descriptor is seekable.
	bool m_is_seekable : 1;

	//! @brief If true, then errors occurred.
	bool m_has_error;

	//! @brief If true, then the I/O buffer is dirty (modified) and needs to be flushed.
	bool m_io_buffer_is_dirty;

	//! @brief The file size; it's valid only if m_has_file_size is true.
	std::size_t m_file_size;

	//! @brief Current offset in the file.
	//! If I/O buffering is enabled, then it's the offset referenced by the beginning of the I/O buffer.
	//! If the file descriptor is not seekable, then it counts the amount of bytes written.
	std::size_t m_file_offset;

	//! @brief I/O block size, as reported by ::fstat().
	//! It determines the maximum size of the I/O buffer.
	std::size_t m_io_block_size;

	//! @brief I/O buffer for read and write operations.
	//! If the file descriptor is seekable, then read and write operations share the same buffer.
	//! If the file descriptor is not seekable, then the read and write buffers are distinct and allocated consecutively.
	std::unique_ptr<std::byte[]> m_io_buffer;

	//! @brief Actual size of the I/O buffer.
	std::size_t m_io_buffer_size;

	//! @brief Current offset within the I/O buffer.
	std::size_t m_io_buffer_offset;

	//! @brief Actual size of the I/O write buffer (only if split buffers are used).
	std::size_t m_io_buffer_write_size;

	//! @brief Current offset within the I/O write buffer (only if split buffers are used).
	std::size_t m_io_buffer_write_offset;

	//! @brief The offset of the first position in the I/O buffer not filled by a fill_buffer() call.
	//! This value + m_file_offset gives the real position of the file descriptor's cursor.
	std::size_t m_io_buffer_fill_offset;

	//! @brief Ordered vector containing the addresses of memory-mapped areas.
	std::vector<memory_mapped_region_info> m_memory_mappings;
};

}

#include "buffered_file.inl"
