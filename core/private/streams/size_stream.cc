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

#include "error.h"
#include "streams/common.h"

namespace km::serialization
{

size_stream::size_stream() noexcept :
	stream{ stream_capability::output | stream_capability::seek },
	m_cursor{},
	m_total_size{}
{
}

std::size_t size_stream::get_total_size() const noexcept
{
	return m_total_size;
}

void size_stream::reset() noexcept
{
	m_cursor = 0;
	m_total_size = 0;
}

std::size_t size_stream::write(span<std::byte const> t_buffer) noexcept
{
	// Prevent the cursor from overflowing.
	std::size_t const new_cursor = sum_no_overflow(m_cursor, t_buffer.get_size());
	std::size_t const data_written = new_cursor - m_cursor;
	set_cursor(new_cursor);
	return data_written;
}

std::size_t size_stream::tell() const noexcept
{
	return m_cursor;
}

std::size_t size_stream::seek(std::ptrdiff_t t_offset, seek_mode t_mode)
{
	std::size_t new_cursor;
	switch (t_mode)
	{
	case seek_mode::offset:
		new_cursor = streams_utils::sum(m_cursor, t_offset);
		break;

	case seek_mode::start:
		new_cursor = streams_utils::sum(0, t_offset);
		break;

	case seek_mode::end:
		new_cursor = streams_utils::sum(m_total_size, t_offset);
		break;

	default:
		throw logic_error{ format_string("km::serialization::size_stream received invalid seek_mode value (%d).", static_cast<int>(t_mode)) };
	}

	set_cursor(new_cursor);
	return m_cursor;
}

void size_stream::set_cursor(std::size_t t_cursor) noexcept
{
	m_cursor = t_cursor;
	m_total_size = std::max(m_total_size, t_cursor);
}

}
