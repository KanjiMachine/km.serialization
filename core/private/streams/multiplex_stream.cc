//!
//! \file   streams/multiplex_stream.cc
//! \author KanjiMachine
//! \brief  Serialization stream that multiplexes the data flow through a dynamic set of streams.
//!

#include "streams/multiplex_stream.h"

// C++
#include <algorithm>

namespace km::serialization
{

namespace detail_multiplex_stream
{

static bool is_compatible(stream const& t_source_stream, stream const& t_multiplex_stream) noexcept
{
	return
		(!t_multiplex_stream.is_input() || t_source_stream.is_input()) &&
		(!t_multiplex_stream.is_output() || t_source_stream.is_output()) &&
		(!t_multiplex_stream.is_seekable() || t_source_stream.is_seekable());
}

}

multiplex_stream::multiplex_stream(stream_capabilities t_capabilities) noexcept :
	stream{ t_capabilities.without(stream_capability::map) },
	m_streams{},
	m_active_stream_index{}
{
}

multiplex_stream::~multiplex_stream() = default;

bool multiplex_stream::has_active_stream() const noexcept
{
	return m_active_stream_index < m_streams.size();
}

bool multiplex_stream::add_stream(stream& t_stream)
{
	if (!detail_multiplex_stream::is_compatible(t_stream, *this))
	{
		return false;
	}

	if (std::find(m_streams.cbegin(), m_streams.cend(), &t_stream) != m_streams.cend())
	{
		return false;
	}

	bool const had_active_stream = has_active_stream();
	m_streams.emplace_back(&t_stream);
	if (!had_active_stream)
	{
		// Make sure there's no active stream.
		m_active_stream_index = m_streams.size();
	}
	return true;
}

bool multiplex_stream::remove_stream(stream& t_stream)
{
	auto const it = std::find(m_streams.cbegin(), m_streams.cend(), &t_stream);
	if (it == m_streams.cend())
	{
		return false;
	}

	std::size_t const removed_stream_index = static_cast<std::size_t>(it - m_streams.cbegin());
	m_streams.erase(it);

	if (removed_stream_index == m_active_stream_index)
	{
		// There's no active stream anymore.
		m_active_stream_index = m_streams.size();
	}
	else if (removed_stream_index < m_active_stream_index)
	{
		// Adjust the active stream index so that it points to the same stream as before.
		--m_active_stream_index;
	}

	return true;
}

void multiplex_stream::remove_all_streams()
{
	m_streams.clear();
	m_active_stream_index = 0;
}

bool multiplex_stream::set_active_stream(stream& t_stream)
{
	auto const it = std::find(m_streams.cbegin(), m_streams.cend(), &t_stream);
	if (it != m_streams.cend())
	{
		m_active_stream_index = static_cast<std::size_t>(it - m_streams.cbegin());
		return true;
	}

	return false;
}

stream_size multiplex_stream::read(span<std::byte> t_buffer)
{
	if (is_input() && has_active_stream())
	{
		return get_active_stream().read(t_buffer);
	}

	return stream::read(t_buffer);
}

stream_size multiplex_stream::write(span<std::byte const> t_buffer)
{
	if (is_output() && has_active_stream())
	{
		return get_active_stream().write(t_buffer);
	}

	return stream::write(t_buffer);
}

stream_size multiplex_stream::tell() const
{
	if (is_seekable() && has_active_stream())
	{
		return get_active_stream().tell();
	}

	return stream::tell();
}

stream_size multiplex_stream::seek(std::ptrdiff_t t_offset, seek_mode t_mode)
{
	if (is_seekable() && has_active_stream())
	{
		return get_active_stream().seek(t_offset, t_mode);
	}

	return stream::seek(t_offset, t_mode);
}

bool multiplex_stream::flush()
{
	if (has_active_stream())
	{
		return get_active_stream().flush();
	}

	return false;
}

stream& multiplex_stream::get_active_stream() const noexcept
{
	return *m_streams[m_active_stream_index];
}

}
