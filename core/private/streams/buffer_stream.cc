//!
//! @file   streams/buffer_stream.cc
//! @author KanjiMachine
//! @brief  Serialization stream that keeps data in an internal buffer.
//!

#include "streams/buffer_stream.h"

// km.common
#include <km/format_string.h>
#include <km/math_utils.h>
#include <km/span.h>
#include <km/span_utils.h>

#include "streams/common.h"

namespace km::serialization
{

buffer_stream::buffer_stream(std::size_t t_initial_size) :
	stream{ stream_capability::input | stream_capability::output | stream_capability::seek | stream_capability::map },
	m_buffer{ t_initial_size },
	m_cursor{}
{
}

buffer_stream::~buffer_stream()
{
}

span<std::byte> buffer_stream::get_buffer() noexcept
{
	return to_span(m_buffer);
}

span<std::byte const> buffer_stream::get_buffer() const noexcept
{
	return to_span(m_buffer);
}

void buffer_stream::resize_buffer(std::size_t t_size)
{
	m_buffer.resize(t_size);
	m_cursor = std::min(m_cursor, m_buffer.size());
}

void buffer_stream::clear_buffer() noexcept
{
	m_buffer.clear();
	m_cursor = 0;
}

std::vector<std::byte> buffer_stream::take_buffer() noexcept
{
	std::vector<std::byte> buffer = std::move(m_buffer);
	// Restore a valid internal state.
	clear_buffer();
	return buffer;
}

void buffer_stream::use_buffer(std::vector<std::byte>&& t_buffer) noexcept
{
	m_buffer = std::move(t_buffer);
	m_cursor = std::min(m_cursor, m_buffer.size());
}

std::size_t buffer_stream::read(span<std::byte> t_buffer) noexcept
{
	// Don't read more than what's available in the buffer; read operations don't resize the buffer.
	std::size_t const data_read = std::min(m_buffer.size() - m_cursor, t_buffer.get_size());
	if (data_read == 0)
	{
		return 0;
	}

	std::memcpy(t_buffer.get_data(), m_buffer.data() + m_cursor, data_read);
	// There's no risk of overflow here.
	m_cursor += data_read;
	return data_read;
}

std::size_t buffer_stream::write(span<std::byte const> t_buffer)
{
	std::size_t const new_cursor = sum_no_overflow(m_cursor, t_buffer.get_size());
	std::size_t const data_written = new_cursor - m_cursor;
	if (data_written == 0)
	{
		return 0;
	}

	// Extend the buffer if necessary.
	if (m_buffer.size() < new_cursor)
	{
		// No need to zero the new memory, as we're overwriting it immediately after.
		m_buffer.resize(new_cursor);
	}

	std::memcpy(m_buffer.data() + m_cursor, t_buffer.get_data(), data_written);
	m_cursor += data_written;
	return data_written;
}

std::size_t buffer_stream::tell() const noexcept
{
	return m_cursor;
}

std::size_t buffer_stream::seek(std::ptrdiff_t t_offset, seek_mode t_mode)
{
	switch (t_mode)
	{
	case seek_mode::offset:
		m_cursor = streams_utils::sum(m_cursor, t_offset);
		break;

	case seek_mode::begin:
		m_cursor = streams_utils::sum(0, t_offset);
		break;

	case seek_mode::end:
		m_cursor = streams_utils::sum(m_buffer.size(), t_offset);
		break;

	default:
		// Ignore the request.
		return m_cursor;
	}

	if (m_buffer.size() < m_cursor)
	{
		// Zero the new memory.
		m_buffer.resize(m_cursor, std::byte{});
	}

	return m_cursor;
}

span<std::byte> buffer_stream::map(std::size_t t_offset, std::size_t t_length)
{
	if ((t_length > 0) && (t_offset < m_buffer.size()))
	{
		std::size_t const mapped_length = std::min(m_buffer.size() - t_offset, t_length);
		return { m_buffer.data() + t_offset, mapped_length };
	}
	return {};
}

span<std::byte const> buffer_stream::map_read_only(std::size_t t_offset, std::size_t t_length) noexcept
{
	return map(t_offset, t_length);
}

bool buffer_stream::unmap(span<std::byte const> /*t_buffer*/) noexcept
{
	// Nothing to do.
	return true;
}

bool buffer_stream::flush() noexcept
{
	// Nothing to do.
	return true;
}

}
