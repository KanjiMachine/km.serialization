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

namespace km::serialization
{

buffer_stream::buffer_stream(stream_size t_initial_size) :
	stream{ stream_capability::input | stream_capability::output | stream_capability::seek | stream_capability::map },
	m_buffer{ static_cast<std::size_t>(t_initial_size) },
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

void buffer_stream::resize_buffer(stream_size t_size)
{
	m_buffer.resize(static_cast<std::size_t>(t_size));
	m_cursor = std::min(m_cursor, t_size);
}

void buffer_stream::clear_buffer() noexcept
{
	m_buffer.clear();
	m_cursor = 0;
}

std::vector<std::byte> buffer_stream::take_buffer() noexcept
{
	std::vector<std::byte> buffer = std::move(m_buffer);
	clear_buffer();
	return buffer;
}

void buffer_stream::use_buffer(std::vector<std::byte>&& t_buffer) noexcept
{
	m_buffer = std::move(t_buffer);
	m_cursor = std::min(m_cursor, static_cast<stream_size>(m_buffer.size()));
}

stream_size buffer_stream::read(span<std::byte> t_buffer) noexcept
{
	auto const available_buffer_size = static_cast<stream_size>(m_buffer.size() - m_cursor);
	auto const read_buffer_size = static_cast<stream_size>(t_buffer.size());
	stream_size const data_read = std::min(available_buffer_size, read_buffer_size);
	if (data_read > 0)
	{
		std::memcpy(t_buffer.get_data(), m_buffer.data() + m_cursor, static_cast<std::size_t>(data_read));
		m_cursor += data_read;
	}
	return data_read;
}

stream_size buffer_stream::write(span<std::byte const> t_buffer)
{
	auto const write_buffer_size = static_cast<stream_size>(t_buffer.size());
	stream_size const new_cursor = sum_no_overflow(m_cursor, write_buffer_size);
	stream_size const data_written = new_cursor - m_cursor;
	if (data_written > 0)
	{
		if (m_buffer.size() < static_cast<std::size_t>(new_cursor))
		{
			m_buffer.resize(static_cast<std::size_t>(new_cursor));
		}
		std::memcpy(m_buffer.data() + m_cursor, t_buffer.get_data(), static_cast<std::size_t>(data_written));
		m_cursor += data_written;
	}
	return data_written;
}

stream_size buffer_stream::tell() const noexcept
{
	return m_cursor;
}

stream_size buffer_stream::seek(stream_size t_offset, seek_mode t_mode)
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
		m_cursor = sum_no_overflow(static_cast<stream_size>(m_buffer.size()), t_offset);
		break;
	default:
		break;
	}
	if (m_cursor < 0)
	{
		m_cursor = 0;
	}
	else if (m_buffer.size() < static_cast<std::size_t>(m_cursor))
	{
		m_buffer.resize(static_cast<std::size_t>(m_cursor), std::byte{});
	}
	return m_cursor;
}

span<std::byte> buffer_stream::map(stream_size t_offset, stream_size t_length)
{
	if ((t_offset >= 0) && (t_offset < static_cast<stream_size>(m_buffer.size())))
	{
		stream_size mapped_length = static_cast<stream_size>(m_buffer.size()) - t_offset;
		if (t_length >= 0)
		{
			mapped_length = std::min(mapped_length, t_length);
		}
		return { m_buffer.data() + t_offset, static_cast<std::size_t>(mapped_length) };
	}
	return {};
}

span<std::byte const> buffer_stream::map_read_only(stream_size t_offset, stream_size t_length) noexcept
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
