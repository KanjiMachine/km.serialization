//!
//! @file   streams/buffer_view_stream.cc
//! @author KanjiMachine
//! @brief  Serialization stream that keeps data in an external, non-resizable buffer.
//!

#include "streams/buffer_view_stream.h"

#include "error.h"
#include "streams/common.h"

// KM.Common
#include <KM/FormatString.h>
#include <KM/MathUtils.h>
#include <KM/SpanUtils.h>

namespace km::serialization
{
BufferViewStream::BufferViewStream(Span<std::byte> t_buffer) noexcept :
	IStream{ ECapability::Input | ECapability::Output | ECapability::Seek | ECapability::Map },
	m_buffer{ t_buffer },
	m_cursor{}
{
}

Span<std::byte> BufferViewStream::GetBuffer() const noexcept
{
	return m_buffer;
}

void BufferViewStream::SetBuffer(Span<std::byte> t_buffer) noexcept
{
	m_buffer = t_buffer;
	m_cursor = std::min(m_cursor, m_buffer.GetSize());
}

std::size_t BufferViewStream::Read(Span<std::byte> t_buffer) noexcept
{
	std::size_t const dataRead = std::min(m_buffer.GetSize() - m_cursor, t_buffer.GetSize());
	if (dataRead == 0)
	{
		return 0;
	}

	::memcpy(t_buffer.GetData(), m_buffer.GetData() + m_cursor, dataRead);
	// There's no risk of overflow here.
	m_cursor += dataRead;
	return dataRead;
}

std::size_t BufferViewStream::Write(Span<std::byte const> t_buffer) noexcept
{
	// Don't write past the end of the buffer.
	std::size_t const newCursor = std::min(sumNoOverflow(m_cursor, t_buffer.GetSize()), m_buffer.GetSize());
	std::size_t const dataWritten = newCursor - m_cursor;
	if (dataWritten == 0)
	{
		return 0;
	}

	::memcpy(m_buffer.GetData() + m_cursor, t_buffer.GetData(), dataWritten);
	m_cursor += dataWritten;
	return dataWritten;
}

std::size_t BufferViewStream::Tell() const noexcept
{
	return m_cursor;
}

std::size_t BufferViewStream::Seek(std::ptrdiff_t t_offset, ESeekMode t_mode)
{
	switch (t_mode)
	{
	case ESeekMode::Offset:
		m_cursor = streams_utils::sum(m_cursor, t_offset);
		break;

	case ESeekMode::Start:
		m_cursor = streams_utils::sum(0, t_offset);
		break;

	case ESeekMode::End:
		m_cursor = streams_utils::sum(m_buffer.GetSize(), t_offset);
		break;

	default:
		throw LogicError{ formatString("km::serialization::BufferViewStream received invalid ESeekMode value (%d).", static_cast<int>(t_mode)) };
	}

	// Don't move the cursor past the end of the buffer.
	m_cursor = std::min(m_cursor, m_buffer.GetSize());
	return m_cursor;
}

Span<std::byte> BufferViewStream::Map(std::size_t t_offset, std::size_t t_length) noexcept
{
	// Don't map data past the end of the buffer.
	std::size_t const mapEndOffset = std::min(sumNoOverflow(t_offset, t_length), m_buffer.GetSize());
	t_length = mapEndOffset - t_offset;
	if (t_length == 0)
	{
		return {};
	}

	return { m_buffer.GetData() + t_offset, t_length };
}

Span<std::byte const> BufferViewStream::MapReadOnly(std::size_t t_offset, std::size_t t_length) noexcept
{
	return Map(t_offset, t_length);
}

bool BufferViewStream::Unmap(Span<std::byte const> /*t_buffer*/) noexcept
{
	// Nothing to do.
	return true;
}

ConstBufferViewStream::ConstBufferViewStream(Span<std::byte const> t_buffer) noexcept :
	IStream{ ECapability::Input | ECapability::Seek | ECapability::Map },
	m_buffer{ t_buffer },
	m_cursor{}
{
}

Span<std::byte const> ConstBufferViewStream::GetBuffer() const noexcept
{
	return m_buffer;
}

void ConstBufferViewStream::SetBuffer(Span<std::byte const> t_buffer) noexcept
{
	m_buffer = t_buffer;
	m_cursor = std::min(m_cursor, m_buffer.GetSize());
}

std::size_t ConstBufferViewStream::Read(Span<std::byte> t_buffer) noexcept
{
	std::size_t const dataRead = std::min(m_buffer.GetSize() - m_cursor, t_buffer.GetSize());
	if (dataRead == 0)
	{
		return 0;
	}

	::memcpy(t_buffer.GetData(), m_buffer.GetData() + m_cursor, dataRead);
	// There's no risk of overflow here.
	m_cursor += dataRead;
	return dataRead;
}

std::size_t ConstBufferViewStream::Tell() const noexcept
{
	return m_cursor;
}

std::size_t ConstBufferViewStream::Seek(std::ptrdiff_t t_offset, ESeekMode t_mode)
{
	switch (t_mode)
	{
	case ESeekMode::Offset:
		m_cursor = streams_utils::sum(m_cursor, t_offset);
		break;

	case ESeekMode::Start:
		m_cursor = streams_utils::sum(0, t_offset);
		break;

	case ESeekMode::End:
		m_cursor = streams_utils::sum(m_buffer.GetSize(), t_offset);
		break;

	default:
		throw LogicError{ formatString("km::serialization::ConstBufferViewStream received invalid ESeekMode value (%d).", static_cast<int>(t_mode)) };
	}

	// Don't move the cursor past the end of the buffer.
	m_cursor = std::min(m_cursor, m_buffer.GetSize());
	return m_cursor;
}

Span<std::byte const> ConstBufferViewStream::MapReadOnly(std::size_t t_offset, std::size_t t_length) noexcept
{
	// Don't map data past the end of the buffer.
	std::size_t const mapEndOffset = std::min(sumNoOverflow(t_offset, t_length), m_buffer.GetSize());
	t_length = mapEndOffset - t_offset;
	if (t_length == 0)
	{
		return {};
	}

	return { m_buffer.GetData() + t_offset, t_length };
}

bool ConstBufferViewStream::Unmap(Span<std::byte const> /*t_buffer*/) noexcept
{
	// Nothing to do.
	return true;
}
}
