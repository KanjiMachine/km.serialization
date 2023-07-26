//!
//! @file   streams/buffer_view_stream.cc
//! @author KanjiMachine
//! @brief  Serialization stream that keeps data in an external, non-resizable buffer.
//!

#include "streams/buffer_view_stream.h"

// km.common
#include <km/format_string.h>
#include <km/math_utils.h>
#include <km/span_utils.h>

#include "error.h"
#include "streams/common.h"

namespace km::serialization
{

buffer_view_stream::buffer_view_stream(span<std::byte> t_buffer) noexcept :
	stream{ stream_capability::input | stream_capability::output | stream_capability::seek | stream_capability::map },
	m_buffer{ t_buffer },
	m_cursor{}
{
}

span<std::byte> buffer_view_stream::get_buffer() const noexcept
{
	return m_buffer;
}

void buffer_view_stream::set_buffer(span<std::byte> t_buffer) noexcept
{
	m_buffer = t_buffer;
	m_cursor = std::min(m_cursor, m_buffer.get_size());
}

std::size_t buffer_view_stream::read(span<std::byte> t_buffer) noexcept
{
	std::size_t const data_read = std::min(m_buffer.get_size() - m_cursor, t_buffer.get_size());
	if (data_read == 0)
	{
		return 0;
	}

	::memcpy(t_buffer.get_data(), m_buffer.get_data() + m_cursor, data_read);
	// There's no risk of overflow here.
	m_cursor += data_read;
	return data_read;
}

std::size_t buffer_view_stream::write(span<std::byte const> t_buffer) noexcept
{
	// Don't write past the end of the buffer.
	std::size_t const new_cursor = std::min(sum_no_overflow(m_cursor, t_buffer.get_size()), m_buffer.get_size());
	std::size_t const data_written = new_cursor - m_cursor;
	if (data_written == 0)
	{
		return 0;
	}

	::memcpy(m_buffer.get_data() + m_cursor, t_buffer.get_data(), data_written);
	m_cursor += data_written;
	return data_written;
}

std::size_t buffer_view_stream::tell() const noexcept
{
	return m_cursor;
}

std::size_t buffer_view_stream::seek(std::ptrdiff_t t_offset, seek_mode t_mode)
{
	switch (t_mode)
	{
	case seek_mode::offset:
		m_cursor = streams_utils::sum(m_cursor, t_offset);
		break;

	case seek_mode::start:
		m_cursor = streams_utils::sum(0, t_offset);
		break;

	case seek_mode::end:
		m_cursor = streams_utils::sum(m_buffer.get_size(), t_offset);
		break;

	default:
		throw logic_error{ format_string("km::serialization::buffer_view_stream received invalid seek_mode value (%d).", static_cast<int>(t_mode)) };
	}

	// Don't move the cursor past the end of the buffer.
	m_cursor = std::min(m_cursor, m_buffer.get_size());
	return m_cursor;
}

span<std::byte> buffer_view_stream::map(std::size_t t_offset, std::size_t t_length) noexcept
{
	// Don't map data past the end of the buffer.
	std::size_t const map_end_offset = std::min(sum_no_overflow(t_offset, t_length), m_buffer.get_size());
	t_length = map_end_offset - t_offset;
	if (t_length == 0)
	{
		return {};
	}

	return { m_buffer.get_data() + t_offset, t_length };
}

span<std::byte const> buffer_view_stream::map_read_only(std::size_t t_offset, std::size_t t_length) noexcept
{
	return map(t_offset, t_length);
}

bool buffer_view_stream::unmap(span<std::byte const> /*t_buffer*/) noexcept
{
	// Nothing to do.
	return true;
}

const_buffer_view_stream::const_buffer_view_stream(span<std::byte const> t_buffer) noexcept :
	stream{ stream_capability::input | stream_capability::seek | stream_capability::map },
	m_buffer{ t_buffer },
	m_cursor{}
{
}

span<std::byte const> const_buffer_view_stream::get_buffer() const noexcept
{
	return m_buffer;
}

void const_buffer_view_stream::set_buffer(span<std::byte const> t_buffer) noexcept
{
	m_buffer = t_buffer;
	m_cursor = std::min(m_cursor, m_buffer.get_size());
}

std::size_t const_buffer_view_stream::read(span<std::byte> t_buffer) noexcept
{
	std::size_t const data_read = std::min(m_buffer.get_size() - m_cursor, t_buffer.get_size());
	if (data_read == 0)
	{
		return 0;
	}

	::memcpy(t_buffer.get_data(), m_buffer.get_data() + m_cursor, data_read);
	// There's no risk of overflow here.
	m_cursor += data_read;
	return data_read;
}

std::size_t const_buffer_view_stream::tell() const noexcept
{
	return m_cursor;
}

std::size_t const_buffer_view_stream::seek(std::ptrdiff_t t_offset, seek_mode t_mode)
{
	switch (t_mode)
	{
	case seek_mode::offset:
		m_cursor = streams_utils::sum(m_cursor, t_offset);
		break;

	case seek_mode::start:
		m_cursor = streams_utils::sum(0, t_offset);
		break;

	case seek_mode::end:
		m_cursor = streams_utils::sum(m_buffer.get_size(), t_offset);
		break;

	default:
		throw logic_error{ format_string("km::serialization::const_buffer_view_stream received invalid seek_mode value (%d).", static_cast<int>(t_mode)) };
	}

	// Don't move the cursor past the end of the buffer.
	m_cursor = std::min(m_cursor, m_buffer.get_size());
	return m_cursor;
}

span<std::byte const> const_buffer_view_stream::map_read_only(std::size_t t_offset, std::size_t t_length) noexcept
{
	// Don't map data past the end of the buffer.
	std::size_t const map_end_offset = std::min(sum_no_overflow(t_offset, t_length), m_buffer.get_size());
	t_length = map_end_offset - t_offset;
	if (t_length == 0)
	{
		return {};
	}

	return { m_buffer.get_data() + t_offset, t_length };
}

bool const_buffer_view_stream::unmap(span<std::byte const> /*t_buffer*/) noexcept
{
	// Nothing to do.
	return true;
}

}
