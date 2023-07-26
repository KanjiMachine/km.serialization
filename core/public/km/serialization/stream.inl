//!
//! @file   km/serialization/stream.inl
//! @author KanjiMachine
//! @brief  Serialization stream interface.
//!

#pragma once

#include "stream.h"

#include "error.h"

namespace km::serialization
{

inline stream::stream(stream_capabilities t_capabilities) :
	m_capabilities{ t_capabilities }
{
	if (!m_capabilities.has_any(stream_capability::input | stream_capability::output))
	{
		throw logic_error{ "Stream configured with invalid capabilities." };
	}
}

inline stream::~stream() noexcept
{
}

inline bool stream::is_input() const noexcept
{
	return m_capabilities.has_any(stream_capability::input | stream_capability::map);
}

inline bool stream::is_output() const noexcept
{
	return m_capabilities.has(stream_capability::output);
}

inline bool stream::is_seekable() const noexcept
{
	return m_capabilities.has_any(stream_capability::seek | stream_capability::map);
}

inline bool stream::is_mappable() const noexcept
{
	return m_capabilities.has(stream_capability::map);
}

inline std::size_t stream::read(span<std::byte> /*t_buffer*/)
{
	throw logic_error{
		is_input()
		? "Missing implementation of read() for the input stream."
		: "Trying to call read() on a non-input stream."
	};
}

inline std::size_t stream::write(span<std::byte const> /*t_buffer*/)
{
	throw logic_error{
		is_output()
		? "Missing implementation of write() for the input stream."
		: "Trying to call write() on a non-output stream."
	};
}

inline std::size_t stream::tell() const
{
	throw logic_error{
		is_seekable()
		? "Missing implementation of tell() for the seekable stream."
		: "Trying to call tell() on a non-seekable stream."
	};
}

inline std::size_t stream::seek(std::ptrdiff_t /*t_offset*/, seek_mode /*t_mode*/)
{
	throw logic_error{
		is_seekable()
		? "Missing implementation of seek() for the seekable stream."
		: "Trying to call seek() on a non-seekable stream."
	};
}

inline span<std::byte> stream::map(std::size_t /*t_offset*/, std::size_t /*t_length*/)
{
	throw logic_error{
		is_mappable()
		? "Missing implementation of map() for the mappable stream."
		: "Trying to call map() on a non-mappable stream."
	};
}

inline span<std::byte const> stream::map_read_only(std::size_t /*t_offset*/, std::size_t /*t_length*/)
{
	throw logic_error{
		is_mappable()
		? "Missing implementation of map_read_only() for the mappable stream."
		: "Trying to call map_read_only() on a non-mappable stream."
	};
}

inline bool stream::unmap(span<std::byte const> /*t_buffer*/)
{
	throw logic_error{
		is_mappable()
		? "Missing implementation of unmap() for the mappable stream."
		: "Trying to call unmap() on a non-mappable stream."
	};
}

}
