//!
//! @file   streams/buffered_file.inl
//! @author KanjiMachine
//! @brief  Buffered I/O functionality for file streams.
//!

#pragma once

#include "buffered_file.h"

// C++
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <tuple>

// km.common
#include <km/math_utils.h>

namespace km::serialization::streams_utils
{

template<typename Derived>
buffered_file<Derived>::buffered_file() :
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

template<typename Derived>
buffered_file<Derived>::~buffered_file()
{
}

template<typename Derived>
bool buffered_file<Derived>::has_error() const noexcept
{
	return m_has_error;
}

template<typename Derived>
void buffered_file<Derived>::set_error() noexcept
{
	m_has_error = true;
}

template<typename Derived>
void buffered_file<Derived>::set_rw()
{
	m_is_rw = true;
}

template<typename Derived>
void buffered_file<Derived>::set_seekable()
{
	m_is_seekable = true;
}

template<typename Derived>
std::optional<std::size_t> buffered_file<Derived>::get_file_size() const noexcept
{
	if (m_has_file_size)
	{
		return std::make_optional(m_file_size);
	}
	return std::nullopt;
}

template<typename Derived>
void buffered_file<Derived>::set_file_size(std::size_t t_file_size)
{
	m_has_file_size = true;
	m_file_size = t_file_size;
}

template<typename Derived>
void buffered_file<Derived>::setup_io_buffers(std::size_t block_size)
{
	if (block_size == 0)
	{
		block_size = static_cast<std::size_t>(BUFSIZ);
	}
	bool const allocate_two_buffers = m_is_rw && !m_is_seekable;
	m_io_block_size = block_size;
	m_io_buffer.reset(new std::byte[allocate_two_buffers ? (2 * block_size) : block_size]);
}

template<typename Derived>
std::size_t buffered_file<Derived>::read(span<std::byte> t_input_buffer)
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

template<typename Derived>
std::size_t buffered_file<Derived>::write(span<std::byte const> t_output_buffer)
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

template<typename Derived>
std::size_t buffered_file<Derived>::get_cursor() const noexcept
{
	// Read and write offsets are the same.
	return m_file_offset + m_io_buffer_offset;
}

template<typename Derived>
bool buffered_file<Derived>::move_cursor(std::ptrdiff_t t_offset, seek_mode t_mode)
{
	if (m_io_buffer)
	{
		// Buffered I/O.
		bool flush_buffer = false;
		std::size_t expected_position = 0;
		switch (t_mode)
		{
		case seek_mode::offset:
			expected_position = static_cast<std::size_t>(get_cursor() + t_offset);
			break;

		case seek_mode::begin:
			expected_position = static_cast<std::size_t>(t_offset);
			break;

		case seek_mode::end:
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

			std::size_t const new_offset = static_cast<Derived*>(this)->do_seek(t_offset, t_mode);
			if (m_has_error)
			{
				// do_seek() failed.
				return false;
			}

			// Update the file offset, but don't change the file size.
			m_file_offset = new_offset;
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
		std::size_t const new_offset = static_cast<Derived*>(this)->do_seek(t_offset, t_mode);
		if (m_has_error)
		{
			// do_seek() failed.
			return false;
		}

		// Update the file offset, but don't change the file size.
		m_file_offset = new_offset;
	}

	return true;
}

template<typename Derived>
span<std::byte> buffered_file<Derived>::map(std::size_t t_offset, std::size_t t_length, bool t_can_write)
{
	// Adjust offset and length to make sure they are in the range delimited by the file's size.
	t_offset = std::min(t_offset, m_file_size);
	t_length = std::min(sum_no_overflow(t_offset, t_length), m_file_size) - t_offset;
	if (t_length == 0)
	{
		// Ignore empty ranges.
		return {};
	}

	// The offset used for memory-mapped I/O must follow certain alignment requirements.
	std::size_t const page_size = Derived::get_map_alignment();
	std::size_t const offset_shift = (t_offset % page_size);
	void* const mapped_address = static_cast<Derived*>(this)->do_map(t_offset - offset_shift, t_length + offset_shift, t_can_write);
	if (mapped_address == nullptr)
	{
		// do_map() failed.
		m_has_error = true;
		return {};
	}

	// Record the new mapping.
	memory_mapped_region_info new_mapping{
		reinterpret_cast<std::byte*>(mapped_address) + offset_shift,
		t_length
	};
	span<std::byte> new_mapping_span{ new_mapping.address, new_mapping.length };
	m_memory_mappings.insert(
		std::lower_bound(m_memory_mappings.cbegin(), m_memory_mappings.cend(), new_mapping),
		std::move(new_mapping)
	);
	return new_mapping_span;
}

template<typename Derived>
bool buffered_file<Derived>::unmap(span<std::byte const> t_buffer)
{
	memory_mapped_region_info const mapping_to_remove{
		const_cast<std::byte*>(t_buffer.get_data()),
		t_buffer.get_size()
	};
	auto it = std::lower_bound(m_memory_mappings.cbegin(), m_memory_mappings.cend(), mapping_to_remove);
	if (it != m_memory_mappings.cend())
	{
		// Unmap the memory.
		auto const [ aligned_address, aligned_length ] = mapping_to_remove.get_map_range();
		if (!static_cast<Derived*>(this)->do_unmap(aligned_address, aligned_length))
		{
			// do_unmap() failed.
			m_has_error = true;
			return false;
		}

		// Forget the mapping.
		m_memory_mappings.erase(it);
	}

	return true;
}

template<typename Derived>
bool buffered_file<Derived>::flush()
{
	// Always try to flush everything, even if one step fails.
	bool success = true;

	if (m_io_buffer)
	{
		// Don't flush the read buffer if the file is not seekable, as it would lead to data loss.
		// For seekable files, the file buffer is shared, so flush_write_buffer() is enough.
		if (!flush_write_buffer())
		{
			m_has_error = true;
			success = false;
		}
		// The implementation might have more work to do.
		if (!static_cast<Derived*>(this)->do_flush_stream())
		{
			m_has_error = true;
			success = false;
		}
	}

	for (memory_mapped_region_info const& mapping : m_memory_mappings)
	{
		auto const [aligned_address, aligned_length] = mapping.get_map_range();
		if (!static_cast<Derived*>(this)->do_flush_mmio(aligned_address, aligned_length))
		{
			// do_flush_mmio() failed.
			m_has_error = true;
			success = false;
		}
	}

	return success;
}

template<typename Derived>
void buffered_file<Derived>::cleanup()
{
	// Flush the write buffer.
	if (m_io_buffer)
	{
		flush_write_buffer();
	}

	// Unmap all the memory-mapped regions.
	if (!m_memory_mappings.empty())
	{
		for (memory_mapped_region_info const& mapping : m_memory_mappings)
		{
			auto const [ aligned_address, aligned_length ] = mapping.get_map_range();
			static_cast<Derived*>(this)->do_unmap(aligned_address, aligned_length);
		}
		m_memory_mappings.clear();
	}
}

template<typename Derived>
auto buffered_file<Derived>::get_write_buffer_info()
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

template<typename Derived>
void buffered_file<Derived>::read_unbuffered(std::byte*& t_input_buffer, std::size_t t_amount)
{
	std::size_t const bytes_read = static_cast<Derived*>(this)->do_read(t_input_buffer, t_amount);
	if (m_has_error)
	{
		// do_read() failed.
		return;
	}
	t_input_buffer += static_cast<std::ptrdiff_t>(bytes_read);
	// If not seekable, then m_file_offset is meaningful only for writes, to detect if we're changing the file size.
	if (m_is_seekable)
	{
		m_file_offset += bytes_read;
	}
}

template<typename Derived>
void buffered_file<Derived>::write_unbuffered(std::byte const*& t_output_buffer, std::size_t t_amount)
{
	std::size_t const bytes_written = static_cast<Derived*>(this)->do_write(t_output_buffer, t_amount);
	if (m_has_error)
	{
		// do_write() failed.
		return;
	}
	t_output_buffer += static_cast<std::ptrdiff_t>(bytes_written);
	m_file_offset += bytes_written;
	if (m_has_file_size)
	{
		// The file size might have changed.
		m_file_size = std::max(m_file_size, m_file_offset);
	}
	if (bytes_written < t_amount)
	{
		// We didn't write all the bytes.
		m_has_error = true;
	}
}

template<typename Derived>
bool buffered_file<Derived>::read_buffered(std::byte*& t_input_buffer, std::size_t t_amount)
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

template<typename Derived>
void buffered_file<Derived>::write_buffered(std::byte const*& t_output_buffer, std::size_t t_amount)
{
	auto [write_buffer, write_buffer_size, write_buffer_offset] = get_write_buffer_info();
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

template<typename Derived>
bool buffered_file<Derived>::fill_read_buffer()
{
	std::size_t const available_bytes = m_io_block_size - m_io_buffer_size;
	if (available_bytes > 0)
	{
		if (m_is_seekable && (m_io_buffer_fill_offset != m_io_buffer_size))
		{
			// Seek to the right position in the file before reading.
			std::size_t const expected_position = m_file_offset + m_io_buffer_size;
			// @todo Check if std::size_t seek_start(std::ptrdiff_t) improves the performance.
			std::size_t const new_position = static_cast<Derived*>(this)->do_seek(static_cast<std::ptrdiff_t>(expected_position), seek_mode::begin);
			if (m_has_error || (new_position != expected_position))
			{
				// do_seek() failed.
				m_has_error = true;
				return false;
			}
		}
		std::size_t const bytes_read = static_cast<Derived*>(this)->do_read(m_io_buffer.get() + m_io_buffer_size, available_bytes);
		if (m_has_error)
		{
			// do_read() failed.
			return false;
		}
		m_io_buffer_size += static_cast<std::ptrdiff_t>(bytes_read);
		m_io_buffer_fill_offset = m_io_buffer_size;
	}
	return true;
}

template<typename Derived>
bool buffered_file<Derived>::flush_read_buffer()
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

template<typename Derived>
bool buffered_file<Derived>::flush_write_buffer()
{
	if (m_is_seekable)
	{
		return flush_shared_buffer();
	}

	auto [write_buffer, write_buffer_size, write_buffer_offset] = get_write_buffer_info();
	if (m_io_buffer_is_dirty)
	{
		std::size_t const bytes_written = static_cast<Derived*>(this)->do_write(write_buffer, *write_buffer_size);
		if (m_has_error || (bytes_written < *write_buffer_size))
		{
			// do_write() failed, or we didn't write all the bytes.
			m_has_error = true;
			return false;
		}
		m_io_buffer_is_dirty = false;
	}

	*write_buffer_size = 0;
	*write_buffer_offset = 0;
	return true;
}

template<typename Derived>
bool buffered_file<Derived>::flush_shared_buffer()
{
	if (m_io_buffer_is_dirty)
	{
		if (m_io_buffer_fill_offset > 0)
		{
			// Seek to the right position in the file before writing.
			std::size_t const expected_position = m_file_offset;
			std::size_t const new_position = static_cast<Derived*>(this)->do_seek(expected_position, seek_mode::begin);
			if (m_has_error || (new_position != expected_position))
			{
				// do_seek() failed.
				m_has_error = true;
				return false;
			}
		}
		std::size_t const bytes_written = static_cast<Derived*>(this)->do_write(m_io_buffer.get(), m_io_buffer_size);
		if (m_has_error || (bytes_written < m_io_buffer_size))
		{
			// do_write() failed, or we didn't write all the bytes.
			m_has_error = true;
			return false;
		}
		m_io_buffer_is_dirty = false;

		if (m_io_buffer_size != m_io_buffer_offset)
		{
			// We need to seek to the correct position after the write.
			std::size_t const expected_position = m_file_offset + m_io_buffer_offset;
			std::size_t const new_position = static_cast<Derived*>(this)->do_seek(expected_position, seek_mode::begin);
			if (m_has_error || (new_position != expected_position))
			{
				// do_seek() failed.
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
			std::size_t const expected_position = m_file_offset + m_io_buffer_offset;
			std::size_t const new_position = static_cast<Derived*>(this)->do_seek(expected_position, seek_mode::begin);
			if (m_has_error || (new_position != expected_position))
			{
				// do_seek() failed.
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

template<typename Derived>
auto buffered_file<Derived>::memory_mapped_region_info::get_map_range() const noexcept
{
	auto const address_value = reinterpret_cast<std::uintptr_t>(address);
	std::uintptr_t const page_size = Derived::get_map_alignment();
	std::uintptr_t const offset_shift = (address_value % page_size);
	return std::make_tuple(reinterpret_cast<void*>(address_value - offset_shift), static_cast<std::size_t>(length + offset_shift));
}

template<typename Derived>
bool buffered_file<Derived>::memory_mapped_region_info::operator<(memory_mapped_region_info const& t_other) const noexcept
{
	// Different memory-mapped regions should have different addresses.
	return (address < t_other.address);
}

template<typename Derived>
bool buffered_file<Derived>::memory_mapped_region_info::operator==(memory_mapped_region_info const& t_other) const noexcept
{
	// Different memory-mapped regions should have different addresses.
	return (address == t_other.address);
}

}
