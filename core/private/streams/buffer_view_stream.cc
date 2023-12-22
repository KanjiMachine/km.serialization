//!
//! @file   streams/buffer_view_stream.cc
//! @author KanjiMachine
//! @brief  Serialization stream using an external non-resizable buffer as backing storage.
//!

#include "streams/buffer_view_stream.h"

// km.common
#include <km/format_string.h>
#include <km/math_utils.h>
#include <km/span_utils.h>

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
	m_cursor = std::min(m_cursor, static_cast<stream_size>(m_buffer.get_size()));
}

stream_size buffer_view_stream::read(span<std::byte> t_buffer) noexcept
{
	stream_size const available_buffer_size = static_cast<stream_size>(m_buffer.get_size()) - m_cursor;
	stream_size const read_buffer_size = static_cast<stream_size>(t_buffer.get_size());
	stream_size const data_read = std::min(available_buffer_size, read_buffer_size);
	if (data_read > 0)
	{
		std::memcpy(t_buffer.get_data(), m_buffer.get_data() + m_cursor, static_cast<std::size_t>(data_read));
		m_cursor += data_read;
	}
	return data_read;
}

stream_size buffer_view_stream::write(span<std::byte const> t_buffer) noexcept
{
	stream_size const available_buffer_size = static_cast<stream_size>(m_buffer.get_size()) - m_cursor;
	stream_size const write_buffer_size = static_cast<stream_size>(t_buffer.get_size());
	std::size_t const data_written = std::min(available_buffer_size, write_buffer_size);
	if (data_written > 0)
	{
		std::memcpy(m_buffer.get_data() + m_cursor, t_buffer.get_data(), static_cast<std::size_t>(data_written));
		m_cursor += data_written;
	}
	return data_written;
}

stream_size buffer_view_stream::tell() const noexcept
{
	return m_cursor;
}

stream_size buffer_view_stream::seek(stream_size t_offset, seek_mode t_mode) noexcept
{
	switch (t_mode)
	{
	case seek_mode::offset:
		m_cursor = sum_no_overflow(m_cursor, t_offset);
		break;
	case seek_mode::begin:
		m_cursor = t_offset;
		break;
	case seek_mode::end:
		m_cursor = sum_no_overflow(static_cast<stream_size>(m_buffer.get_size()), t_offset);
		break;
	default:
		break;
	}
	m_cursor = std::clamp(m_cursor, stream_size{ 0 }, static_cast<stream_size>(m_buffer.get_size()));
	return m_cursor;
}

span<std::byte> buffer_view_stream::map(stream_size t_offset, stream_size t_length) noexcept
{
	if ((t_offset >= 0) && (t_offset < static_cast<stream_size>(m_buffer.get_size())))
	{
		stream_size mapped_length = static_cast<stream_size>(m_buffer.get_size()) - t_offset;
		if (t_length >= 0)
		{
			mapped_length = std::min(mapped_length, t_length);
		}
		return { m_buffer.get_data() + t_offset, static_cast<std::size_t>(mapped_length) };
	}
	return {};
}

span<std::byte const> buffer_view_stream::map_read_only(stream_size t_offset, stream_size t_length) noexcept
{
	return map(t_offset, t_length);
}

bool buffer_view_stream::unmap(span<std::byte const> /*t_buffer*/) noexcept
{
	// Nothing to do.
	return true;
}

bool buffer_view_stream::flush() noexcept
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
	m_cursor = std::min(m_cursor, static_cast<stream_size>(m_buffer.get_size()));
}

stream_size const_buffer_view_stream::read(span<std::byte> t_buffer) noexcept
{
	stream_size const available_buffer_size = static_cast<stream_size>(m_buffer.get_size()) - m_cursor;
	stream_size const read_buffer_size = static_cast<stream_size>(t_buffer.get_size());
	stream_size const data_read = std::min(available_buffer_size, read_buffer_size);
	if (data_read > 0)
	{
		std::memcpy(t_buffer.get_data(), m_buffer.get_data() + m_cursor, static_cast<std::size_t>(data_read));
		m_cursor += data_read;
	}
	return data_read;
}

stream_size const_buffer_view_stream::tell() const noexcept
{
	return m_cursor;
}

stream_size const_buffer_view_stream::seek(stream_size t_offset, seek_mode t_mode) noexcept
{
	switch (t_mode)
	{
	case seek_mode::offset:
		m_cursor = sum_no_overflow(m_cursor, t_offset);
		break;
	case seek_mode::begin:
		m_cursor = t_offset;
		break;
	case seek_mode::end:
		m_cursor = sum_no_overflow(static_cast<stream_size>(m_buffer.get_size()), t_offset);
		break;
	default:
		break;
	}
	m_cursor = std::clamp(m_cursor, stream_size{ 0 }, static_cast<stream_size>(m_buffer.get_size()));
	return m_cursor;
}

span<std::byte const> const_buffer_view_stream::map_read_only(stream_size t_offset, stream_size t_length) noexcept
{
	if ((t_offset >= 0) && (t_offset < static_cast<stream_size>(m_buffer.get_size())))
	{
		stream_size mapped_length = static_cast<stream_size>(m_buffer.get_size()) - t_offset;
		if (t_length >= 0)
		{
			mapped_length = std::min(mapped_length, t_length);
		}
		return { m_buffer.get_data() + t_offset, static_cast<std::size_t>(mapped_length) };
	}
	return {};
}

bool const_buffer_view_stream::unmap(span<std::byte const> /*t_buffer*/) noexcept
{
	// Nothing to do.
	return true;
}

bool const_buffer_view_stream::flush() noexcept
{
	// Nothing to do.
	return true;
}

}
