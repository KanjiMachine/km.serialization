//!
//! @file   streams/tee_stream.cc
//! @author KanjiMachine
//! @brief  Serialization stream that writes all the data to an additional stream.
//!

#include "streams/tee_stream.h"

namespace km::serialization
{

namespace detail_tee_stream
{

//! @brief Compute the capabilities of the tee stream.
//! @param t_main_stream The main stream.
//! @param t_side_stream The side stream.
//! @return The set of capabilities for the tee stream if the streams configuration is valid; an empty set otherwise.
static stream_capabilities compute_capabilities(stream const& t_main_stream, stream const& t_side_stream) noexcept
{
	return t_side_stream.is_output() *
		(
			stream_capability::input * t_main_stream.is_input() |
			stream_capability::output * t_main_stream.is_output() |
			stream_capability::seek * t_main_stream.is_seekable()
		);
}

}

tee_stream::tee_stream(stream& t_main_stream, stream& t_side_stream, stream_capabilities t_capabilities) noexcept :
	stream{ detail_tee_stream::compute_capabilities(t_main_stream, t_side_stream) & t_capabilities },
	m_main_stream{ t_main_stream },
	m_side_stream{ t_side_stream }
{
}

stream_size tee_stream::read(span<std::byte> t_buffer)
{
	if (!is_input())
	{
		// Not an input stream.
		return stream::read(t_buffer);
	}

	stream_size const bytes_read = m_main_stream.read(t_buffer);
	if (bytes_read > 0)
	{
		// Write to the side stream only the data that has been actually read.
		m_side_stream.write({ t_buffer.get_data(), static_cast<std::size_t>(bytes_read) });
	}

	return bytes_read;
}

stream_size tee_stream::write(span<std::byte const> t_buffer)
{
	if (!is_output())
	{
		// Not an output stream.
		return stream::write(t_buffer);
	}

	stream_size const bytes_written = m_main_stream.write(t_buffer);
	if (bytes_written > 0)
	{
		// Write to the side stream only the data that has been actually written.
		m_side_stream.write({ t_buffer.get_data(), static_cast<std::size_t>(bytes_written) });
	}

	return bytes_written;
}

stream_size tee_stream::tell() const
{
	if (!is_seekable())
	{
		// Not a seekable stream.
		return stream::tell();
	}

	return m_main_stream.tell();
}

stream_size tee_stream::seek(stream_size t_offset, seek_mode t_mode)
{
	if (!is_seekable())
	{
		// Not a seekable stream.
		return stream::seek(t_offset, t_mode);
	}

	// Seek only the main stream.
	return m_main_stream.seek(t_offset, t_mode);
}

bool tee_stream::flush()
{
	// Flush both streams.
	bool success = true;
	if (!m_main_stream.flush())
	{
		success = false;
	}
	if (!m_side_stream.flush())
	{
		success = false;
	}
	return success;
}

}
