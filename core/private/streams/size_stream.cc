//!
//! @file   streams/size_stream.cc
//! @author KanjiMachine
//! @brief  Serialization stream that keeps track only of the size of the data written to it.
//!

#include "streams/size_stream.h"

// km.common
#include <km/format_string.h>
#include <km/math_utils.h>
#include <km/span.h>

namespace km::serialization
{

size_stream::size_stream() noexcept :
	stream{ stream_capability::output | stream_capability::seek },
	m_cursor{},
	m_total_size{}
{
}

stream_size size_stream::get_total_size() const noexcept
{
	return m_total_size;
}

void size_stream::reset() noexcept
{
	m_cursor = 0;
	m_total_size = 0;
}

stream_size size_stream::write(span<std::byte const> t_buffer) noexcept
{
	stream_size const new_cursor = sum_no_overflow(m_cursor, static_cast<stream_size>(t_buffer.get_size()));
	stream_size const data_written = new_cursor - m_cursor;
	set_cursor(new_cursor);
	return data_written;
}

stream_size size_stream::tell() const noexcept
{
	return m_cursor;
}

stream_size size_stream::seek(stream_size t_offset, seek_mode t_mode) noexcept
{
	stream_size new_cursor;
	switch (t_mode)
	{
	case seek_mode::offset:
		new_cursor = m_cursor;
		break;

	case seek_mode::begin:
		new_cursor = 0;
		break;

	case seek_mode::end:
		new_cursor = m_total_size;
		break;

	default:
		// Ignore the request.
		return m_cursor;
	}
	new_cursor = sum_no_overflow(new_cursor, t_offset);
	set_cursor(new_cursor);
	return m_cursor;
}

bool size_stream::flush() noexcept
{
	// Nothing to do.
	return true;
}

void size_stream::set_cursor(stream_size t_cursor) noexcept
{
	m_cursor = t_cursor;
	m_total_size = std::max(m_total_size, t_cursor);
}

}
