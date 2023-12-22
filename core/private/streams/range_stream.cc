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

range_stream::range_stream(stream& t_source_stream, stream_size t_window_size) noexcept :
	range_stream{ t_source_stream, stream_capability::input | stream_capability::output | stream_capability::seek | stream_capability::map, t_window_size }
{
}

range_stream::range_stream(stream& t_source_stream, stream_capabilities t_allowed_capabilities, stream_size t_window_size) noexcept :
	stream{ detail_range_stream::validate_source_stream(t_source_stream, t_allowed_capabilities) },
	m_source_stream{ t_source_stream },
	m_window_size{ std::max(t_window_size, stream_size{ 0 }) },
	m_current_window_size{ m_window_size },
	m_window_begin_offset{}
{
	if (is_seekable())
	{
		m_window_begin_offset = m_source_stream.tell();
	}
}

range_stream::~range_stream() = default;

stream_size range_stream::get_window_size() const
{
	return m_window_size;
}

stream_size range_stream::get_window_begin_offset() const
{
	return m_window_begin_offset;
}

stream_size range_stream::read(span<std::byte> t_buffer)
{
	if (is_input())
	{
		std::size_t const buffer_size = std::min(t_buffer.get_size(), static_cast<std::size_t>(m_current_window_size));
		stream_size const data_read = m_source_stream.read({ t_buffer.get_data(), buffer_size });
		m_current_window_size = diff_no_overflow(m_current_window_size, data_read);
		return data_read;
	}

	return stream::read(t_buffer);
}

stream_size range_stream::write(span<std::byte const> t_buffer)
{
	if (is_output())
	{
		std::size_t const buffer_size = std::min(t_buffer.size(), static_cast<std::size_t>(m_current_window_size));
		stream_size const data_written = m_source_stream.write({ t_buffer.get_data(), buffer_size });
		m_current_window_size = diff_no_overflow(m_current_window_size, data_written);
		return data_written;
	}

	return stream::write(t_buffer);
}

stream_size range_stream::tell() const
{
	if (is_seekable())
	{
		return _tell();
	}

	return stream::tell();
}

stream_size range_stream::seek(stream_size t_offset, seek_mode t_mode)
{
	if (is_seekable())
	{
		// Convert all the seek operations into a seek from beginning.
		stream_size absolute_offset_base{};
		switch (t_mode)
		{
		case seek_mode::offset:
			absolute_offset_base = m_window_begin_offset + _tell();
			break;

		case seek_mode::begin:
			absolute_offset_base = m_window_begin_offset;
			break;

		case seek_mode::end:
			absolute_offset_base = m_window_begin_offset + m_window_size;
			break;

		default:
			// Invalid seek mode.
			return stream::seek(t_offset, t_mode);
		}
		stream_size absolute_offset = _clamp_in_window(sum_no_overflow(absolute_offset_base, t_offset));
		absolute_offset = m_source_stream.seek(absolute_offset, seek_mode::begin);
		m_current_window_size = diff_no_overflow(m_window_begin_offset + m_window_size, absolute_offset);
		return _tell();
	}

	return stream::seek(t_offset, t_mode);
}

span<std::byte> range_stream::map(stream_size t_offset, stream_size t_length)
{
	if (is_mappable())
	{
		if ((t_offset >= 0) && (t_offset <= m_window_size))
		{
			stream_size const absolute_offset = m_window_begin_offset + t_offset;
			stream_size absolute_length = m_window_size - t_offset;
			if (t_length >= 0)
			{
				absolute_length = std::min(absolute_length, t_length);
			}
			return m_source_stream.map(absolute_offset, absolute_length);
		}
		return {};
	}

	return stream::map(t_offset, t_length);
}

span<std::byte const> range_stream::map_read_only(stream_size t_offset, stream_size t_length)
{
	if (is_mappable())
	{
		if ((t_offset >= 0) && (t_offset <= m_window_size))
		{
			stream_size const absolute_offset = m_window_begin_offset + t_offset;
			stream_size absolute_length = m_window_size - t_offset;
			if (t_length >= 0)
			{
				absolute_length = std::min(absolute_length, t_length);
			}
			return m_source_stream.map_read_only(absolute_offset, absolute_length);
		}
		return {};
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

//! @brief Get the offset inside the data window.
//! @return The current offset.
stream_size range_stream::_tell() const noexcept
{
	return m_window_size - m_current_window_size;
}

//! @brief Clamp an absolute offset into the data window.
//! @param t_offset The offset to clamp.
//! @return The clamped offset value.
stream_size range_stream::_clamp_in_window(stream_size t_offset) const noexcept
{
	return std::clamp(t_offset, m_window_begin_offset, m_window_begin_offset + m_window_size);
}

}
