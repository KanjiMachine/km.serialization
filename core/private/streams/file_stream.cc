//!
//! @file   streams/file_stream.cc
//! @author KanjiMachine
//! @brief  Serialization stream backed up by a file in the file system.
//!

#include "streams/file_stream.h"

// C++
#include <cstdio>
#include <memory>
#include <string>

// km.common
#include <km/string_view_utils.h>

// Implementation-specific
#if KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

// C++
#include <algorithm>
#include <cstring>
#include <tuple>
#include <vector>

// Platform
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

// km.common
#include <km/math_utils.h>

#if defined(_XOPEN_UNIX) || defined(_POSIX_SHARED_MEMORY_OBJECTS)
//! @brief km::serialization::stream_capability::map is supported.
#define KM_SERIALIZATION_FILE_STREAM_CAN_MAP 1
#endif

#endif

namespace km::serialization
{

namespace detail_file_stream
{

#if KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

//! @brief Struct representing an open POSIX file.
class posix_file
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

		//! @brief Compute the range obtained by the call to ::mmap().
		//! @return A tuple of (address, length) to be used with ::munmap() and ::msync().
		auto get_mmap_range() const noexcept
		{
			auto const address_value = reinterpret_cast<std::uintptr_t>(address);
			auto const page_size = static_cast<std::uintptr_t>(get_virtual_memory_page_size());
			std::uintptr_t const offset_shift = (address_value % page_size);
			return std::make_tuple(reinterpret_cast<void*>(address_value - offset_shift), static_cast<std::size_t>(length + offset_shift));
		}

		bool operator<(memory_mapped_region_info const& t_other) const noexcept
		{
			// Different memory-mapped regions should have different addresses.
			return (address < t_other.address);
		}

		bool operator==(memory_mapped_region_info const& t_other) const noexcept
		{
			// Different memory-mapped regions should have different addresses.
			return (address == t_other.address);
		}
	};

public:
	posix_file(int t_fd) :
		m_fd{ t_fd },
		m_has_file_size{},
		m_is_rw{},
		m_is_seekable{},
		m_has_error{},
		m_io_buffer_is_dirty{},
		m_file_size{},
		m_file_offset{},
		m_io_block_size{},
		m_io_buffer{},
		m_io_buffer_size{},
		m_io_buffer_offset{},
		m_io_buffer_write_size{},
		m_io_buffer_write_offset{},
		m_io_buffer_fill_offset{},
		m_memory_mappings{}
	{
	}

	~posix_file()
	{
		// Flush the write buffer.
		flush_write_buffer();
		// Clear all the memory mappings.
		unmap_all_memory();
		// Close the file descriptor.
		::close(m_fd);
	}

	//! @brief Check if there are any I/O errors.
	//! @return true if errors occurred; false otherwise.
	bool has_error() const noexcept
	{
		return m_has_error;
	}

	//! @brief Mark the file as full duplex (both read and write).
	void set_rw()
	{
		m_is_rw = true;
	}

	//! @brief Mark the file as seekable.
	void set_seekable()
	{
		m_is_seekable = true;
	}

	//! @brief Get the current file size.
	//! @return An optional containing the file's current size (buffered data is taken into account) if file size is tracked; an empty optional otherwise.
	std::optional<std::size_t> get_file_size() const noexcept
	{
		if (m_has_file_size)
		{
			return std::make_optional(m_file_size);
		}
		return std::nullopt;
	}

	//! @brief Set the file size.
	//! @param t_file_size The file size.
	void set_file_size(std::size_t t_file_size)
	{
		m_has_file_size = true;
		m_file_size = t_file_size;
	}

	//! @brief Setup the I/O buffers.
	//! The file description's direction and ability to be seeked determines how the I/O buffers are configured, so that information must be setup first.
	//! @param t_block_size The I/O block size.
	void setup_io_buffers(std::size_t block_size)
	{
		if (block_size == 0)
		{
			block_size = static_cast<std::size_t>(BUFSIZ);
		}
		bool const allocate_two_buffers = m_is_rw && !m_is_seekable;
		m_io_block_size = block_size;
		m_io_buffer.reset(new std::byte[allocate_two_buffers ? (2 * block_size) : block_size]);
	}

	//! @brief Read data from this file.
	//! @param t_input_buffer Buffer to fill with the data being read.
	//! @return The amount of bytes read.
	std::size_t read(span<std::byte> t_input_buffer)
	{
		std::byte* input_buffer = t_input_buffer.get_data();
		if (m_io_buffer)
		{
			// Buffered I/O.
			std::byte* const input_buffer_end = input_buffer + static_cast<std::ptrdiff_t>(t_input_buffer.get_size());
			if (input_buffer < input_buffer_end)
			{
				// Try with the read buffer first.
				if (read_buffered(input_buffer, static_cast<std::size_t>(input_buffer_end - input_buffer)))
				{
					// Flush the read buffer if we need to read more.
					if ((input_buffer < input_buffer_end) && flush_read_buffer())
					{
						// More data needs to be read.
						std::size_t const data_to_read = static_cast<std::size_t>(input_buffer_end - input_buffer);
						if (data_to_read < m_io_block_size)
						{
							read_buffered(input_buffer, data_to_read);
						}
						else
						{
							// It's not worth using the read buffer for this operation.
							read_unbuffered(input_buffer, data_to_read);
						}
					}
				}
			}
		}
		else
		{
			// Unbuffered I/O.
			read_unbuffered(input_buffer, t_input_buffer.get_size());
		}
		return static_cast<std::size_t>(input_buffer - t_input_buffer.get_data());
	}

	//! @brief Write data to this file.
	//! @param t_output_buffer Buffer containing the data to write.
	//! @return The amount of bytes written.
	std::size_t write(span<std::byte const> t_output_buffer)
	{
		std::byte const* output_buffer = t_output_buffer.get_data();
		if (m_io_buffer)
		{
			// Buffered I/O.
			std::byte const* const output_buffer_end = output_buffer + static_cast<std::ptrdiff_t>(t_output_buffer.get_size());
			if (output_buffer < output_buffer_end)
			{
				// Try with the write buffer first.
				write_buffered(output_buffer, static_cast<std::size_t>(output_buffer_end - output_buffer));
				// Flush the write buffer if we need to write more.
				if ((output_buffer < output_buffer_end) && flush_write_buffer())
				{
					// More data needs to be written.
					std::size_t const data_to_write = static_cast<std::size_t>(output_buffer_end - output_buffer);
					if (data_to_write < m_io_block_size)
					{
						write_buffered(output_buffer, data_to_write);
					}
					else
					{
						// It's not worth using the write buffer for this operation.
						write_unbuffered(output_buffer, data_to_write);
					}
				}
			}
		}
		else
		{
			// Unbuffered I/O.
			write_unbuffered(output_buffer, t_output_buffer.get_size());
		}
		return static_cast<std::size_t>(output_buffer - t_output_buffer.get_data());
	}

	//! @brief Get the current cursor position.
	//! @return The current cursor position.
	std::size_t get_cursor() const noexcept
	{
		// Read and write offsets are the same.
		return m_file_offset + m_io_buffer_offset;
	}

	//! @brief Move the cursor (seek).
	//! Moving the cursor will flush the I/O buffer. @todo Avoid flushing under certain conditions.
	//! It's the caller's responsibility to ensure that the file descriptor is seekable before calling this function.
	//! @param t_offset The offset to apply after the cursor's position has been manipulated according to the seek mode.
	//! @param t_mode How to manipulate the cursor's position before applying the offset.
	//! @return true if the operation was completed successfully; false otherwise.
	bool move_cursor(std::ptrdiff_t t_offset, seek_mode t_mode)
	{
		if (m_io_buffer)
		{
			// Buffered I/O.
			bool flush_buffer = false;
			std::size_t expected_position = 0;
			int whence;
			switch (t_mode)
			{
			case seek_mode::offset:
				whence = SEEK_CUR;
				expected_position = static_cast<std::size_t>(get_cursor() + t_offset);
				break;

			case seek_mode::start:
				whence = SEEK_SET;
				expected_position = static_cast<std::size_t>(t_offset);
				break;

			case seek_mode::end:
				whence = SEEK_END;
				if (m_has_file_size)
				{
					expected_position = static_cast<std::size_t>(m_file_size - t_offset);
				}
				else
				{
					// We can't determine beforehand where we're seeking.
					flush_buffer = true;
				}
				break;

			default:
				// Invalid seek mode.
				return false;
			}

			// If we're jumping inside the valid region of the I/O buffer, then we don't need to flush and seek.
			if ((expected_position < m_file_offset) || (expected_position >= (m_file_offset + m_io_buffer_size)))
			{
				flush_buffer = true;
			}

			if (flush_buffer)
			{
				// Flush the I/O buffer and seek to the correct position.
				flush_shared_buffer();
				::off_t const new_offset = ::lseek(m_fd, static_cast<::off_t>(t_offset), whence);
				if (new_offset == static_cast<::off_t>(-1))
				{
					// ::lseek() failed.
					m_has_error = true;
					return false;
				}

				// Update the file offset, but don't change the file size.
				m_file_offset = static_cast<std::size_t>(new_offset);
			}
			else
			{
				// Adjust the I/O buffer state, without seeking.
				m_io_buffer_offset = expected_position - m_file_offset;
			}
		}
		else
		{
			// Unbuffered I/O.
			int whence;
			switch (t_mode)
			{
			case seek_mode::offset:
				whence = SEEK_CUR;
				break;

			case seek_mode::start:
				whence = SEEK_SET;
				break;

			case seek_mode::end:
				whence = SEEK_END;
				break;

			default:
				// Invalid seek mode.
				return false;
			}

			::off_t const new_offset = ::lseek(m_fd, static_cast<::off_t>(t_offset), whence);
			if (new_offset == static_cast<::off_t>(-1))
			{
				// ::lseek() failed.
				m_has_error = true;
				return false;
			}

			// Update the file offset, but don't change the file size.
			m_file_offset = static_cast<std::size_t>(new_offset);
		}

		return true;
	}

	//! @brief Maps a region of the file into the virtual memory address space of the process.
	//! @param t_offset The offset from the beginning of the file where the mapping should start.
	//! @param t_length The length of the area to map.
	//! @param t_can_write Whether the mapped region should be writable.
	//! @return The memory-mapped region (either read-only or read-write, depending on t_can_write), as a span of bytes.
	span<std::byte> map(std::size_t t_offset, std::size_t t_length, bool t_can_write = true)
	{
		// Adjust offset and length to make sure they are in the range delimited by the file's size.
		t_offset = std::min(t_offset, m_file_size);
		t_length = std::min(sum_no_overflow(t_offset, t_length), m_file_size) - t_offset;
		if (t_length == 0)
		{
			// Ignore empty ranges.
			return {};
		}

		// ::mmap() requires offset to be aligned to page size.
		std::size_t const page_size = get_virtual_memory_page_size();
		std::size_t const offset_shift = (t_offset & page_size);
		void* const mapped_address = ::mmap(
			nullptr,
			t_length + offset_shift,
			PROT_READ | (t_can_write * PROT_WRITE),
			MAP_SHARED,
			m_fd,
			static_cast<::off_t>(t_offset - offset_shift));
		if (mapped_address == MAP_FAILED)
		{
			// ::mmap() failed.
			m_has_error = true;
			return {};
		}

		// Record the new mapping.
		memory_mapped_region_info new_mapping{
			reinterpret_cast<std::byte*>(mapped_address) + offset_shift,
			t_length,
			t_can_write
		};
		span<std::byte> new_mapping_span{ new_mapping.address, new_mapping.length };
		m_memory_mappings.insert(
			std::lower_bound(m_memory_mappings.cbegin(), m_memory_mappings.cend(), new_mapping),
			std::move(new_mapping));
		return new_mapping_span;
	}

	//! @brief Maps a region of the file into the virtual memory address space of the process.
	//! The obtained memory area is read-only.
	//! @param t_offset The offset from the beginning of the file where the mapping should start.
	//! @param t_length The length of the area to map.
	//! @return The memory-mapped region, as a span of bytes.
	span<std::byte const> map_read_only(std::size_t t_offset, std::size_t t_length)
	{
		return map(t_offset, t_length, false);
	}

	//! @brief Unmap a previously mapped memory area.
	//! @param t_buffer The buffer corresponding to the memory area to unmap.
	//! @return true if the range was unmapped successfully, even if the mapping didn't exist; false if an error occurred.
	bool unmap(span<std::byte const> t_buffer)
	{
		memory_mapped_region_info const mapping_to_remove{
			const_cast<std::byte*>(t_buffer.get_data()),
			t_buffer.get_size(),
			false
		};
		auto it = std::lower_bound(m_memory_mappings.cbegin(), m_memory_mappings.cend(), mapping_to_remove);
		if (it != m_memory_mappings.cend())
		{
			// Unmap the memory.
			auto const [ page_aligned_address, page_aligned_length ] = mapping_to_remove.get_mmap_range();
			if (::munmap(page_aligned_address, page_aligned_length) != 0)
			{
				// ::munmap() failed.
				m_has_error = true;
				return false;
			}

			// Forget the mapping.
			m_memory_mappings.erase(it);
		}

		return true;
	}

	//! @brief Flush the write buffer (if present) and memory-mapped memory.
	void flush()
	{
		if (m_io_buffer)
		{
			flush_write_buffer();
		}
		flush_mapped_memory();
	}

private:
	//! @brief Retrieve the I/O buffer pointer, size and offset for write operations.
	//! Read and write operations might use the same set of information or a distinct set, depending on the configuration.
	//! @return A tuple containing the buffer pointer as first element, a pointer to the size as second element, and a pointer to the offset as third.
	auto get_write_buffer_info()
	{
		if (m_is_rw && !m_is_seekable)
		{
			// Use the separate write buffer.
			return std::make_tuple(m_io_buffer.get() + m_io_block_size, &m_io_buffer_write_size, &m_io_buffer_write_offset);
		}
		else
		{
			// Use the shared buffer.
			return std::make_tuple(m_io_buffer.get(), &m_io_buffer_size, &m_io_buffer_offset);
		}
	}

	//! @brief Read bytes directly from the file, bypassing the I/O buffer.
	//! @param t_input_buffer Where to store the bytes being read; it must be advanced by the amount of bytes actually read.
	//! @param t_amount How many bytes to read.
	//! @return true if the read operation succeeded (although it might have read less bytes); false otherwise.
	void read_unbuffered(std::byte*& t_input_buffer, std::size_t t_amount)
	{
		::ssize_t const bytes_read = ::read(m_fd, t_input_buffer, t_amount);
		if (bytes_read < 0)
		{
			// ::read() failed.
			m_has_error = true;
			return;
		}
		t_input_buffer += static_cast<std::ptrdiff_t>(bytes_read);
		// If not seekable, then m_file_offset is meaningful only for writes, to detect if we're changing the file size.
		if (m_is_seekable)
		{
			m_file_offset += static_cast<std::size_t>(bytes_read);
		}
	}

	//! @brief Write bytes directly to the file, bypassing the I/O buffer.
	//! @param t_output_buffer Where the bytes to write are stored; it must be advanced by the amount of bytes actually written.
	//! @param t_amount How many bytes to write.
	//! @return true if the write operation succeeded; false otherwise.
	void write_unbuffered(std::byte const*& t_output_buffer, std::size_t t_amount)
	{
		::ssize_t const bytes_written = ::write(m_fd, t_output_buffer, t_amount);
		if (bytes_written < 0)
		{
			// ::write() failed.
			m_has_error = true;
			return;
		}
		t_output_buffer += static_cast<std::ptrdiff_t>(bytes_written);
		m_file_offset += static_cast<std::size_t>(bytes_written);
		if (m_has_file_size)
		{
			// The file size might have changed.
			m_file_size = std::max(m_file_size, m_file_offset);
		}
		if (static_cast<std::size_t>(bytes_written) < t_amount)
		{
			// We didn't write all the bytes.
			m_has_error = true;
		}
	}

	//! @brief Read bytes from the read buffer.
	//! If there's not enough bytes in the read buffer to fulfill the request, then it attempts to refill the buffer.
	//! @param t_input_buffer Pointer to the receiving buffer; it must be advanced by the amount of bytes actually read.
	//! @param t_amount How many bytes to read.
	//! @return true if the read operation succeeded (fill_buffer() may fail); false otherwise.
	bool read_buffered(std::byte*& t_input_buffer, std::size_t t_amount)
	{
		std::size_t available_bytes = m_io_buffer_size - m_io_buffer_offset;
		if (available_bytes < t_amount)
		{
			// Try to refill the buffer.
			if (!fill_read_buffer())
			{
				return false;
			}
			available_bytes = m_io_buffer_size - m_io_buffer_offset;
		}

		// Read doesn't extend the buffer.
		t_amount = std::min(t_amount, available_bytes);
		if (t_amount > 0)
		{
			std::memcpy(t_input_buffer, m_io_buffer.get() + m_io_buffer_offset, t_amount);
			t_input_buffer += t_amount;
			m_io_buffer_offset += t_amount;
		}
		return true;
	}

	//! @brief Write bytes to the write buffer.
	//! If the write buffer is full, then nothing happens.
	//! @param t_output_buffer Pointer to the sending buffer; it must be advanced by the amount of bytes actually written.
	//! @param t_amount How many bytes to write.
	void write_buffered(std::byte const*& t_output_buffer, std::size_t t_amount)
	{
		auto [ write_buffer, write_buffer_size, write_buffer_offset ] = get_write_buffer_info();
		std::size_t const available_bytes = m_io_block_size - *write_buffer_offset;
		// Writing can move the end of the buffer forward, but it's still limited to the amount of space available.
		t_amount = std::min(t_amount, available_bytes);
		if (t_amount > 0)
		{
			std::memcpy(write_buffer + *write_buffer_offset, t_output_buffer, t_amount);
			t_output_buffer += t_amount;
			*write_buffer_offset += t_amount;
			if (*write_buffer_size < *write_buffer_offset)
			{
				*write_buffer_size = *write_buffer_offset;
				if (m_has_file_size)
				{
					// The file size might have changed.
					m_file_size = std::max(m_file_size, m_file_offset + *write_buffer_size);
				}
			}
			m_io_buffer_is_dirty = true;
		}
	}

	//! @brief Fill the read buffer.
	//! If the read buffer is full, then nothing happens.
	//! @return true if the operation succeeded; false otherwise.
	bool fill_read_buffer()
	{
		std::size_t const available_bytes = m_io_block_size - m_io_buffer_size;
		if (available_bytes > 0)
		{
			if (m_is_seekable && (m_io_buffer_fill_offset != m_io_buffer_size))
			{
				// Seek to the right position in the file before reading.
				auto const expected_position = static_cast<::off_t>(m_file_offset + m_io_buffer_size);
				::off_t const new_position = ::lseek(m_fd, expected_position, SEEK_SET);
				if (new_position != expected_position)
				{
					// ::lseek() failed.
					m_has_error = true;
					return false;
				}
			}
			::ssize_t const bytes_read = ::read(m_fd, m_io_buffer.get() + m_io_buffer_size, available_bytes);
			if (bytes_read < 0)
			{
				// ::read() failed.
				m_has_error = true;
				return false;
			}
			m_io_buffer_size += static_cast<std::ptrdiff_t>(bytes_read);
			m_io_buffer_fill_offset = m_io_buffer_size;
		}
		return true;
	}

	//! @brief Flush the read buffer and reset its state.
	//! If the buffer is dirty (only possible if there's a single shared I/O buffer), then its contents will be written to file.
	//! If the file descriptor is seekable, then it's the same as calling flush_shared_buffer().
	//! @return true if the operation succeeded; false otherwise.
	bool flush_read_buffer()
	{
		if (m_is_seekable)
		{
			return flush_shared_buffer();
		}

		m_io_buffer_size = 0;
		m_io_buffer_offset = 0;
		m_io_buffer_fill_offset = 0;
		return true;
	}

	//! @brief Flush the write buffer and reset its state.
	//! If the buffer is dirty, then its contents will be written to file.
	//! If the file descriptor is seekable, then it's the same as calling flush_shared_buffer().
	//! @return true if the operation succeeded; false otherwise.
	bool flush_write_buffer()
	{
		if (m_is_seekable)
		{
			return flush_shared_buffer();
		}

		auto [write_buffer, write_buffer_size, write_buffer_offset] = get_write_buffer_info();
		if (m_io_buffer_is_dirty)
		{
			::ssize_t const bytes_written = ::write(m_fd, write_buffer, *write_buffer_size);
			if ((bytes_written < 0) || static_cast<std::size_t>(bytes_written) < *write_buffer_size)
			{
				// ::write() failed, or we didn't write all the bytes.
				m_has_error = true;
				return false;
			}
			m_io_buffer_is_dirty = false;
		}

		*write_buffer_size = 0;
		*write_buffer_offset = 0;
		return true;
	}

	//! @brief Flush the shared I/O buffer.
	//! This function is used by flush_read_buffer() and flush_write_buffer() when the buffer is shared (that is, when the file descriptor is seekable).
	//! Only flush_read_buffer() and flush_write_buffer() can call this function.
	//! @return true if the operation completed successfully; false otherwise.
	bool flush_shared_buffer()
	{
		if (m_io_buffer_is_dirty)
		{
			if (m_io_buffer_fill_offset > 0)
			{
				// Seek to the right position in the file before writing.
				auto const expected_position = static_cast<::off_t>(m_file_offset);
				::off_t const new_position = ::lseek(m_fd, expected_position, SEEK_SET);
				if (new_position != expected_position)
				{
					// ::lseek() failed.
					m_has_error = true;
					return false;
				}
			}
			::ssize_t const bytes_written = ::write(m_fd, m_io_buffer.get(), m_io_buffer_size);
			if ((bytes_written < 0) || static_cast<std::size_t>(bytes_written) < m_io_buffer_size)
			{
				// ::write() failed, or we didn't write all the bytes.
				m_has_error = true;
				return false;
			}
			m_io_buffer_is_dirty = false;

			if (m_io_buffer_size != m_io_buffer_offset)
			{
				// We need to seek to the correct position after the write.
				auto const expected_position = static_cast<::off_t>(m_file_offset + m_io_buffer_offset);
				::off_t const new_position = ::lseek(m_fd, expected_position, SEEK_SET);
				if (new_position != expected_position)
				{
					// ::lseek() failed.
					m_has_error = true;
					return false;
				}
			}
		}
		else
		{
			if (m_io_buffer_fill_offset != m_io_buffer_offset)
			{
				// Seek to the right position in the file.
				auto const expected_position = static_cast<::off_t>(m_file_offset + m_io_buffer_offset);
				::off_t const new_position = ::lseek(m_fd, expected_position, SEEK_SET);
				if (new_position != expected_position)
				{
					// ::lseek() failed.
					m_has_error = true;
					return false;
				}
			}
		}

		m_file_offset += m_io_buffer_offset;
		m_io_buffer_size = 0;
		m_io_buffer_offset = 0;
		m_io_buffer_fill_offset = 0;
		return true;
	}

	//! @brief Flush all the memory-mapped regions marked as writeable.
	//! @return true if the operation succeeded; false otherwise.
	bool flush_mapped_memory()
	{
		for (memory_mapped_region_info const& mapping : m_memory_mappings)
		{
			if (mapping.can_write)
			{
				auto const [ page_aligned_address, page_aligned_length ] = mapping.get_mmap_range();
				if (::msync(page_aligned_address, page_aligned_length, MS_SYNC | MS_INVALIDATE) != 0)
				{
					// ::msync() failed.
					m_has_error = true;
					return false;
				}
			}
		}

		return true;
	}

	//! @brief Unmap all the memory-mapped ranges.
	//! No error checks are performed, so this function should be used only for cleaning up in the destructor.
	void unmap_all_memory()
	{
		for (memory_mapped_region_info const& mapping : m_memory_mappings)
		{
			auto const [page_aligned_address, page_aligned_length] = mapping.get_mmap_range();
			::munmap(page_aligned_address, page_aligned_length);
		}
		m_memory_mappings.clear();
	}

	//! @brief Query the size of virtual memory pages to use with ::mmap().
	//! This value is determined at run-time.
	//! @return The size of virtual memory pages in bytes.
	static int get_virtual_memory_page_size() noexcept
	{
		// This value doesn't change for the entire lifetime of the program, so we can cache it.
		static int virtual_memory_page_size = ::sysconf(_SC_PAGESIZE);
		return virtual_memory_page_size;
	}

private:
	//! @brief The file descriptor.
	int m_fd;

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

#elif KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

//! @brief Deleter class used with std::unique_ptr of std::FILE that takes care of closing the file.
class file_deleter
{
public:
	void operator()(std::FILE* t_file) const
	{
		std::fclose(t_file);
	}
};

#endif

//! @brief Extract the file open mode.
//! @param t_mode The mode parameter passed to file_stream's constructor.
//! @return The file open mode, without extra flags.
static file_stream_mode get_file_mode(file_stream_mode t_mode) noexcept
{
	// The file mode is stored in the first 2 bits.
	static_assert(static_cast<int>(file_stream_mode::read_only) < 4);
	static_assert(static_cast<int>(file_stream_mode::write_only) < 4);
	static_assert(static_cast<int>(file_stream_mode::read_write) < 4);
	static_assert(static_cast<int>(file_stream_mode::unbuffered) >= 4);
	return t_mode & file_stream_mode(3);
}

//! @brief Implementation-dependent file open.
//! @param t_file_path Path to the file to open.
//! @param t_mode The mode parameter passed to file_stream's constructor.
//! @param t_file Output parameter where to store an implementation-dependent file handle on success.
//! @param t_capabilities Output parameter where to store the stream's computed capabilities on success.
//! @return true if the file was opened successfully; false otherwise.
static bool open(const_string_view t_file_path, file_stream_mode t_mode, void*& t_file, stream_capabilities& t_capabilities)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

#if KM_SERIALIZATION_FILE_STREAM_CAN_MAP
	bool can_map_if_supported = true;
#endif
	bool is_rw = false;
	int open_flags = 0;
	int create_flags = 0;
	switch (get_file_mode(t_mode))
	{
	case file_stream_mode::read_only:
		t_capabilities.add(stream_capability::input);
		open_flags = O_RDONLY;
		break;

	case file_stream_mode::write_only:
#if KM_SERIALIZATION_FILE_STREAM_CAN_MAP
		// stream_capability::map implies stream_capability::input, which we don't want in a write-only stream.
		can_map_if_supported = false;
#endif
		t_capabilities.add(stream_capability::output);
		open_flags = O_WRONLY | O_CREAT | O_TRUNC;
		create_flags = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH;
		break;

	case file_stream_mode::read_write:
		t_capabilities.add(stream_capability::input | stream_capability::output);
		is_rw = true;
		open_flags = O_RDWR;
		break;

	default:
		// Invalid mode. Don't open the file.
		return false;
	}

	std::string const file_path = to_std_string(t_file_path);
	int fd = ::open(file_path.c_str(), open_flags, create_flags);
	if (fd < 0)
	{
		return false;
	}

	auto file = std::make_unique<posix_file>(fd);
	if (is_rw)
	{
		file->set_rw();
	}

	// Get some more info via ::fstat().
	struct ::stat file_stat;
	if (::fstat(fd, &file_stat) != 0)
	{
		return false;
	}

	// Determine capabilities and additional info based on file type.
	if (S_ISREG(file_stat.st_mode)
#ifdef _POSIX_SHARED_MEMORY_OBJECTS
		|| S_TYPEISSHM(&file_stat)
#endif
#ifdef _POSIX_TYPED_MEMORY_OBJECTS
		|| S_TYPEISTMO(&file_stat)
#endif
	)
	{
		// Regular files, shared memory objects and typed memory objects can be seeked and memory-mapped safely.
		t_capabilities.add(
			stream_capability::seek
#if KM_SERIALIZATION_FILE_STREAM_CAN_MAP
			| (stream_capability::map * can_map_if_supported)
#endif
		);
		file->set_seekable();
		file->set_file_size(static_cast<std::size_t>(file_stat.st_size));
	}
	else if (S_ISBLK(file_stat.st_mode))
	{
		// Block devices are seekable, but cannot be memory-mapped safely on all POSIX systems (e.g. Linux doesn't allow it).
		t_capabilities.add(stream_capability::seek);
		file->set_seekable();
	}
	else if (S_ISCHR(file_stat.st_mode) || S_ISFIFO(file_stat.st_mode) || S_ISSOCK(file_stat.st_mode))
	{
		// Pipes and sockets can't be seeked nor memory-mapped, they are true "streams".
		// Character devices can't be memory-mapped, and seeking is conditionally supported depending on the device itself.
		// Since there's no way to determine in a generic way if a character device is seekable, we decide to not allow it.
	}
	else
	{
		// File type not supported.
		return false;
	}

	if (int(t_mode & file_stream_mode::unbuffered) == 0)
	{
		// Enable buffered I/O.
		file->setup_io_buffers(static_cast<std::size_t>(file_stat.st_blksize));
	}

	t_file = file.release();
	return true;

#elif KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	char const* open_mode;
	switch (get_file_mode(t_mode))
	{
	case file_stream_mode::read_only:
		t_capabilities.add(stream_capability::input);
		open_mode = "rb";
		break;

	case file_stream_mode::write_only:
		t_capabilities.add(stream_capability::output);
		open_mode = "wb";
		break;

	case file_stream_mode::read_write:
		t_capabilities.add(stream_capability::input | stream_capability::output);
		open_mode = "r+b";
		break;

	default:
		// Invalid mode. Don't open the file.
		return false;
	}

	std::string const file_path = to_std_string(t_file_path);
	std::unique_ptr<std::FILE, file_deleter> file{ std::fopen(file_path.c_str(), open_mode) };
	if (file == nullptr)
	{
		return false;
	}

	if (int(t_mode & file_stream_mode::unbuffered))
	{
		// Disable I/O buffering.
		if (std::setvbuf(file.get(), nullptr, _IONBF, 0) != 0)
		{
			return false;
		}
	}

	// File opened successfully.
	t_capabilities.add(stream_capability::seek);
	t_file = file.release();
	return true;

#endif
}

//! @brief Implementation-dependent file close.
//! @param t_file The implementation-dependent file handle.
static void close(void* t_file)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	delete file;

#elif KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	auto const file = reinterpret_cast<std::FILE*>(t_file);
	std::fclose(file);

#endif
}

//! @brief Implementation-dependent file error state check.
//! @param t_file The implementation-dependent file handle.
//! @return true if the file has errors; false otherwise.
static bool has_error(void* t_file)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	return file->has_error();

#elif KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	auto const file = reinterpret_cast<std::FILE*>(t_file);
	return std::ferror(file) != 0;

#endif
}

//! @brief Implementation-dependent file size retrieval.
//! @param t_file The implementation-dependent file handle.
//! @return The file's size on success; 0 otherwise.
static std::optional<std::size_t> get_size(void* t_file)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	return file->get_file_size();

#elif KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	auto const file = reinterpret_cast<std::FILE*>(t_file);
	long const current_offset = std::ftell(file);
	if (std::fseek(file, 0, SEEK_END) != 0)
	{
		// std::fseek() failed.
		return std::nullopt;
	}
	std::size_t const file_size = std::ftell(file);
	std::fseek(file, current_offset, SEEK_SET);
	return std::make_optional(file_size);

#endif
}

//! @brief Implementation-dependent file flush.
//! @param t_file The implementation-dependent file handle.
static void flush(void* t_file)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	file->flush();

#elif KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	auto const file = reinterpret_cast<std::FILE*>(t_file);
	std::fflush(file);

#endif
}

//! @brief Implementation-dependent file read.
//! @param t_file The implementation-dependent file handle.
//! @param t_buffer The input buffer where to store the data being read.
//! @return How many bytes have been read on success; 0 otherwise.
static std::size_t read(void* t_file, span<std::byte> t_buffer)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	return file->read(t_buffer);

#elif KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	auto const file = reinterpret_cast<std::FILE*>(t_file);
	return std::fread(t_buffer.get_data(), 1, t_buffer.get_size(), file);

#endif
}

//! @brief Implementation-dependent file write.
//! @param t_file The implementation-dependent file handle.
//! @param t_buffer The output buffer that contains the data to write.
//! @return How many bytes have been written on success; 0 otherwise.
static std::size_t write(void* t_file, span<std::byte const> t_buffer)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	return file->write(t_buffer);

#elif KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	auto const file = reinterpret_cast<std::FILE*>(t_file);
	return std::fwrite(t_buffer.get_data(), 1, t_buffer.get_size(), file);

#endif
}

//! @brief Implementation-dependent file cursor position retrieval.
//! @param t_file The implementation-dependent file handle.
//! @return The cursor's current position on success; 0 otherwise.
static std::size_t tell(void* t_file)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	return file->get_cursor();

#elif KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	auto const file = reinterpret_cast<std::FILE*>(t_file);
	return static_cast<std::size_t>(std::ftell(file));

#endif
}

//! @brief Implementation-dependent file cursor position change.
//! @param t_file The implementation-dependent file handle.
//! @param t_offset The offset to apply after the cursor's position has been manipulated according to the seek mode.
//! @param t_mode How to manipulate the cursor's position before applying the offset.
//! @return The new cursor's position on success; 0 otherwise.
static std::size_t seek(void* t_file, std::ptrdiff_t t_offset, seek_mode t_mode)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	if (!file->move_cursor(t_offset, t_mode))
	{
		// Failed to move cursor.
		return 0;
	}
	return file->get_cursor();

#elif KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	int origin;
	switch (t_mode)
	{
	case seek_mode::offset:
		origin = SEEK_CUR;
		break;

	case seek_mode::start:
		origin = SEEK_SET;
		break;

	case seek_mode::end:
		origin = SEEK_END;
		break;

	default:
		// Invalid seek mode.
		return 0;
	}

	auto const file = reinterpret_cast<std::FILE*>(t_file);
	if (std::fseek(file, static_cast<long>(t_offset), origin) != 0)
	{
		// std::fseek() failed.
		return 0;
	}

	return static_cast<std::size_t>(std::ftell(file));

#endif
}

static span<std::byte> map(void* t_file, std::size_t t_offset, std::size_t t_length)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	return file->map(t_offset, t_length);

#elif KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	// Not supported.
	return {};

#endif
}

static span<std::byte const> map_read_only(void* t_file, std::size_t t_offset, std::size_t t_length)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	return file->map_read_only(t_offset, t_length);

#elif KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	// Not supported.
	return {};

#endif
}

static bool unmap(void* t_file, span<std::byte const> t_buffer)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	return file->unmap(t_buffer);

#elif KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	// Not supported.
	return false;

#endif
}

}

//! @brief Struct used to forward the result of file_stream::open() to another constructor.
struct file_stream::info
{
	//! @brief Implementation-dependent file handle associated to the opened file.
	void* file = nullptr;

	//! @brief The computed stream capabilities.
	stream_capabilities capabilities;
};

file_stream::file_stream(const_string_view t_file_path, file_stream_mode t_mode) :
	file_stream{ open(t_file_path, t_mode) }
{
}

file_stream::file_stream(info t_info) :
	stream{ t_info.capabilities },
	m_file{ t_info.file }
{
}

file_stream::~file_stream()
{
	if (m_file)
	{
		detail_file_stream::close(m_file);
	}
}

bool file_stream::has_error() const
{
	if (m_file)
	{
		return detail_file_stream::has_error(m_file);
	}

	// File not opened is an error condition.
	return true;
}

std::optional<std::size_t> file_stream::get_size() const
{
	if (m_file)
	{
		return detail_file_stream::get_size(m_file);
	}

	return std::nullopt;
}

void file_stream::flush()
{
	if (m_file && is_output())
	{
		detail_file_stream::flush(m_file);
	}
}

std::size_t file_stream::read(span<std::byte> t_buffer)
{
	if (m_file && is_input())
	{
		return detail_file_stream::read(m_file, t_buffer);
	}

	return stream::read(t_buffer);
}

std::size_t file_stream::write(span<std::byte const> t_buffer)
{
	if (m_file && is_output())
	{
		return detail_file_stream::write(m_file, t_buffer);
	}

	return stream::write(t_buffer);
}

std::size_t file_stream::tell() const
{
	if (m_file && is_seekable())
	{
		return detail_file_stream::tell(m_file);
	}

	return stream::tell();
}

std::size_t file_stream::seek(std::ptrdiff_t t_offset, seek_mode t_mode)
{
	if (m_file && is_seekable())
	{
		return detail_file_stream::seek(m_file, t_offset, t_mode);
	}

	return stream::seek(t_offset, t_mode);
}

span<std::byte> file_stream::map(std::size_t t_offset, std::size_t t_length)
{
	if (m_file && is_mappable() && is_output())
	{
		return detail_file_stream::map(m_file, t_offset, t_length);
	}

	return stream::map(t_offset, t_length);
}

span<std::byte const> file_stream::map_read_only(std::size_t t_offset, std::size_t t_length)
{
	if (m_file && is_mappable())
	{
		return detail_file_stream::map_read_only(m_file, t_offset, t_length);
	}

	return stream::map_read_only(t_offset, t_length);
}

bool file_stream::unmap(span<std::byte const> t_buffer)
{
	if (m_file && is_mappable())
	{
		return detail_file_stream::unmap(m_file, t_buffer);
	}

	return stream::unmap(t_buffer);
}

file_stream::info file_stream::open(const_string_view t_file_path, file_stream_mode t_mode)
{
	info stream_info;
	if (detail_file_stream::open(t_file_path, t_mode, stream_info.file, stream_info.capabilities))
	{
		return stream_info;
	}

	return {};
}

}
