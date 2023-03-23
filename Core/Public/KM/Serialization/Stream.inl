//!
//! @file   KM/Serialization/Stream.inl
//! @author KanjiMachine
//! @brief  Serialization stream interface.
//!

#pragma once

#include "Stream.h"

#include "Error.h"

namespace km::serialization
{
inline IStream::IStream(Capabilities t_capabilities) :
	m_capabilities{ t_capabilities }
{
	if (!m_capabilities.HasAny(ECapability::Input | ECapability::Output))
	{
		throw LogicError{ "Stream configured with invalid capabilities." };
	}
}

inline IStream::~IStream() noexcept
{
}

inline bool IStream::IsInput() const noexcept
{
	return m_capabilities.HasAny(ECapability::Input | ECapability::Map);
}

inline bool IStream::IsOutput() const noexcept
{
	return m_capabilities.HasAny(ECapability::Output);
}

inline bool IStream::IsSeekable() const noexcept
{
	return m_capabilities.HasAny(ECapability::Seek | ECapability::Map);
}

inline bool IStream::IsMappable() const noexcept
{
	return m_capabilities.HasAny(ECapability::Map);
}

inline std::size_t IStream::Read(Span<std::byte> /*t_buffer*/)
{
	throw LogicError{
		IsInput()
		? "Missing implementation of Read() for the input stream."
		: "Trying to call Read() on a non-input stream."
	};
}

inline std::size_t IStream::Write(Span<std::byte const> /*t_buffer*/)
{
	throw LogicError{
		IsOutput()
		? "Missing implementation of Write() for the input stream."
		: "Trying to call Write() on a non-output stream."
	};
}

inline std::size_t IStream::Tell() const
{
	throw LogicError{
		IsSeekable()
		? "Missing implementation of Tell() for the seekable stream."
		: "Trying to call Tell() on a non-seekable stream."
	};
}

inline std::size_t IStream::Seek(std::ptrdiff_t /*t_offset*/, ESeekMode /*t_mode*/)
{
	throw LogicError{
		IsSeekable()
		? "Missing implementation of Seek() for the seekable stream."
		: "Trying to call Seek() on a non-seekable stream."
	};
}

inline Span<std::byte> IStream::Map(std::size_t /*t_offset*/, std::size_t /*t_length*/)
{
	throw LogicError{
		IsMappable()
		? "Missing implementation of Map() for the mappable stream."
		: "Trying to call Map() on a non-mappable stream."
	};
}

inline Span<std::byte const> IStream::MapReadOnly(std::size_t /*t_offset*/, std::size_t /*t_length*/)
{
	throw LogicError{
		IsMappable()
		? "Missing implementation of MapReadOnly() for the mappable stream."
		: "Trying to call MapReadOnly() on a non-mappable stream."
	};
}

inline bool IStream::Unmap(Span<std::byte const> /*t_buffer*/)
{
	throw LogicError{
		IsMappable()
		? "Missing implementation of Unmap() for the mappable stream."
		: "Trying to call Unmap() on a non-mappable stream."
	};
}
}
