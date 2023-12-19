//!
//! @file   streams/range_stream.cc
//! @author KanjiMachine
//! @brief  Serialization stream that provides a restricted window over another stream.
//!

#include "streams/range_stream.h"

// C++
#include <algorithm>

// km.common
#include <km/math_utils.h>

namespace km::serialization
{

namespace detail_range_stream
{

//! @brief Validate the source stream.
//! @param t_stream The source stream.
//! @param t_allowed_capabilities Which capabilities from the source stream should be considered.
//! @return The set of capabilities of the range stream if the source stream is suppourted; an empty set if the source stream is not supported.
static stream_capabilities validate_source_stream(stream const& t_stream, stream_capabilities t_allowed_capabilities) noexcept
{
	stream_capabilities capabilities =
		(stream_capability::input * t_stream.is_input()) |
		(stream_capability::output * t_stream.is_output()) |
		(stream_capability::seek * t_stream.is_seekable()) |
		(stream_capability::map * t_stream.is_mappable());

	// Filter out unwanted capabilities.
	capabilities &= t_allowed_capabilities;

	// Non-seekable full-duplex streams are not supported. One of the directions must be filtered out.
	capabilities *= (!capabilities.has_all(stream_capability::input | stream_capability::output) || capabilities.has(stream_capability::seek));

	return capabilities;
}

}

range_stream::range_stream(stream& t_source_stream, std::size_t t_window_size) noexcept :
	range_stream{ t_source_stream, stream_capability::input | stream_capability::output | stream_capability::seek | stream_capability::map, t_window_size }
{
}

range_stream::range_stream(stream& t_source_stream, stream_capabilities t_allowed_capabilities, std::size_t t_window_size) noexcept :
	stream{ detail_range_stream::validate_source_stream(t_source_stream, t_allowed_capabilities) },
	m_source_stream{ t_source_stream },
	m_window_size{ t_window_size },
	m_current_window_size{ t_window_size },
	m_window_begin_offset{}
{
	if (is_seekable())
	{
		m_window_begin_offset = m_source_stream.tell();
	}
}

range_stream::~range_stream() = default;

std::size_t range_stream::get_window_size() const
{
	return m_window_size;
}

std::size_t range_stream::get_window_begin_offset() const
{
	return m_window_begin_offset;
}

std::size_t range_stream::read(span<std::byte> t_buffer)
{
	if (is_input())
	{
		std::size_t const buffer_size = std::min(t_buffer.size(), m_current_window_size);
		std::size_t const data_read = m_source_stream.read({ t_buffer.get_data(), buffer_size });
		m_current_window_size = diff_no_overflow(m_current_window_size, data_read);
		return data_read;
	}

	return stream::read(t_buffer);
}

std::size_t range_stream::write(span<std::byte const> t_buffer)
{
	if (is_output())
	{
		std::size_t const buffer_size = std::min(t_buffer.size(), m_current_window_size);
		std::size_t const data_written = m_source_stream.write({ t_buffer.get_data(), buffer_size });
		m_current_window_size = diff_no_overflow(m_current_window_size, data_written);
		return data_written;
	}

	return stream::write(t_buffer);
}

std::size_t range_stream::tell() const
{
	if (is_seekable())
	{
		return _tell();
	}

	return stream::tell();
}

std::size_t range_stream::seek(std::ptrdiff_t t_offset, seek_mode t_mode)
{
	if (is_seekable())
	{
		// Adjust the offset to make sure we don't go outside the window.
		switch (t_mode)
		{
		case seek_mode::offset:
		{
			std::size_t const current_offset = m_window_begin_offset + _tell();
			std::size_t const expected_offset = clamp_in_window(static_cast<std::size_t>(current_offset + t_offset));
			t_offset = static_cast<std::ptrdiff_t>(expected_offset - current_offset);
			break;
		}

		case seek_mode::begin:
			t_offset = static_cast<std::ptrdiff_t>(clamp_in_window(static_cast<std::size_t>(m_window_begin_offset + t_offset)));
			break;

		case seek_mode::end:
			// Convert a seek from end to a seek from begin.
			t_mode = seek_mode::begin;
			t_offset = static_cast<std::ptrdiff_t>(clamp_in_window(static_cast<std::size_t>(m_window_begin_offset + m_window_size + t_offset)));
			break;

		default:
			break;
		}

		std::size_t const new_offset = m_source_stream.seek(t_offset, t_mode);
		m_current_window_size = diff_no_overflow(m_window_begin_offset + m_window_size, new_offset);
		return _tell();
	}

	return stream::seek(t_offset, t_mode);
}

span<std::byte> range_stream::map(std::size_t t_offset, std::size_t t_length)
{
	if (is_mappable())
	{
		std::size_t const source_start_offset = clamp_in_window(sum_no_overflow(m_window_begin_offset, t_offset));
		std::size_t const source_end_offset = clamp_in_window(sum_no_overflow(source_start_offset, t_length));
		return m_source_stream.map(source_start_offset, source_end_offset - source_start_offset);
	}

	return stream::map(t_offset, t_length);
}

span<std::byte const> range_stream::map_read_only(std::size_t t_offset, std::size_t t_length)
{
	if (is_mappable())
	{
		std::size_t const source_start_offset = clamp_in_window(sum_no_overflow(m_window_begin_offset, t_offset));
		std::size_t const source_end_offset = clamp_in_window(sum_no_overflow(source_start_offset, t_length));
		return m_source_stream.map_read_only(source_start_offset, source_end_offset - source_start_offset);
	}

	return stream::map_read_only(t_offset, t_length);
}

bool range_stream::unmap(span<std::byte const> t_buffer)
{
	if (is_mappable())
	{
		return m_source_stream.unmap(t_buffer);
	}

	return stream::unmap(t_buffer);
}

bool range_stream::flush()
{
	return m_source_stream.flush();
}

std::size_t range_stream::_tell() const noexcept
{
	return m_window_size - m_current_window_size;
}

std::size_t range_stream::clamp_in_window(std::size_t t_offset) const noexcept
{
	return std::clamp(t_offset, m_window_begin_offset, m_window_begin_offset + m_window_size);
}

}
