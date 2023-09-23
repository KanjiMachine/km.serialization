//!
//! @file   km/serialization/stream.inl
//! @author KanjiMachine
//! @brief  Serialization stream interface.
//!

#pragma once

#include "stream.h"

// C++
#include <limits>

namespace km::serialization
{

inline stream::stream(stream_capabilities t_capabilities) :
	m_capabilities{ t_capabilities }
{
}

inline stream::~stream() noexcept
{
}

inline bool stream::is_valid() const noexcept
{
	return m_capabilities.has_any(stream_capability::input | stream_capability::output);
}

inline bool stream::is_input() const noexcept
{
	return m_capabilities.has(stream_capability::input);
}

inline bool stream::is_output() const noexcept
{
	return m_capabilities.has(stream_capability::output);
}

inline bool stream::is_seekable() const noexcept
{
	return m_capabilities.has(stream_capability::seek);
}

inline bool stream::is_mappable() const noexcept
{
	return m_capabilities.has(stream_capability::map);
}

inline bool stream::restrict_capabilities(stream_capabilities t_allowed_capabilities) noexcept
{
	stream_capabilities const old_capabilities = m_capabilities;
	m_capabilities &= t_allowed_capabilities;
	if (is_valid())
	{
		return true;
	}

	// Restore the old capabilities.
	m_capabilities = old_capabilities;
	return false;
}

inline std::size_t stream::read(span<std::byte> /*t_buffer*/)
{
	return 0;
}

inline std::size_t stream::write(span<std::byte const> /*t_buffer*/)
{
	return 0;
}

inline std::size_t stream::tell() const
{
	return 0;
}

inline std::size_t stream::seek(std::ptrdiff_t /*t_offset*/, seek_mode /*t_mode*/)
{
	return 0;
}

inline span<std::byte> stream::map(std::size_t /*t_offset*/, std::size_t /*t_length*/)
{
	return {};
}

inline span<std::byte> stream::map_all()
{
	return map(0, std::numeric_limits<std::size_t>::max());
}

inline span<std::byte const> stream::map_read_only(std::size_t /*t_offset*/, std::size_t /*t_length*/)
{
	return {};
}

inline span<std::byte const> stream::map_all_read_only()
{
	return map_read_only(0, std::numeric_limits<std::size_t>::max());
}

inline bool stream::unmap(span<std::byte const> /*t_buffer*/)
{
	return false;
}

}
