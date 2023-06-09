//!
//! @file   Streams/BufferStream.cc
//! @author KanjiMachine
//! @brief  Serialization stream that keeps data in an internal buffer.
//!

#include "Streams/BufferStream.h"

#include "Error.h"

// KM.Common
#include <KM/FormatString.h>
#include <KM/MathUtils.h>
#include <KM/Span.h>
#include <KM/SpanUtils.h>

namespace km::serialization
{
BufferStream::BufferStream(std::size_t t_initialSize) :
	IStream{ ECapability::Input | ECapability::Output | ECapability::Seek | ECapability::Map },
	m_buffer{ t_initialSize },
	m_cursor{}
{
}

BufferStream::~BufferStream()
{
}

Span<std::byte> BufferStream::GetBuffer() noexcept
{
	return toSpan(m_buffer);
}

Span<std::byte const> BufferStream::GetBuffer() const noexcept
{
	return toSpan(m_buffer);
}

void BufferStream::ResizeBuffer(std::size_t t_size)
{
	m_buffer.resize(t_size);
	m_cursor = std::min(m_cursor, m_buffer.size());
}

void BufferStream::ClearBuffer() noexcept
{
	m_buffer.clear();
	m_cursor = 0;
}

std::vector<std::byte> BufferStream::TakeBuffer() noexcept
{
	std::vector<std::byte> buffer = std::move(m_buffer);
	// Restore a valid internal state.
	ClearBuffer();
	return buffer;
}

void BufferStream::UseBuffer(std::vector<std::byte>&& t_buffer) noexcept
{
	m_buffer = std::move(t_buffer);
	m_cursor = std::min(m_cursor, m_buffer.size());
}

std::size_t BufferStream::Read(Span<std::byte> t_buffer) noexcept
{
	// Don't read more than what's available in the buffer; read operations don't resize the buffer.
	std::size_t const dataRead = std::min(m_buffer.size() - m_cursor, t_buffer.GetSize());
	if (dataRead == 0)
	{
		return 0;
	}

	::memcpy(t_buffer.GetData(), m_buffer.data() + m_cursor, dataRead);
	m_cursor += dataRead;
	return dataRead;
}

std::size_t BufferStream::Write(Span<std::byte const> t_buffer)
{
	std::size_t const newCursor = sumNoOverflow(m_cursor, t_buffer.GetSize());
	std::size_t const dataWritten = newCursor - m_cursor;
	if (dataWritten == 0)
	{
		return 0;
	}

	// Extend the buffer if necessary.
	if (m_buffer.size() < newCursor)
	{
		// No need to zero the new memory, as we're overwriting it immediately after.
		m_buffer.resize(newCursor);
	}

	::memcpy(m_buffer.data() + m_cursor, t_buffer.GetData(), dataWritten);
	m_cursor += dataWritten;
	return dataWritten;
}

std::size_t BufferStream::Tell() const noexcept
{
	return m_cursor;
}

std::size_t BufferStream::Seek(std::ptrdiff_t t_offset, ESeekMode t_mode)
{
	switch (t_mode)
	{
	case ESeekMode::Offset:
		m_cursor = sumNoOverflow(m_cursor, static_cast<std::size_t>(t_offset));
		break;

	case ESeekMode::Start:
		m_cursor = sumNoOverflow(static_cast<std::size_t>(0), static_cast<std::size_t>(t_offset));
		break;

	case ESeekMode::End:
		m_cursor = sumNoOverflow(m_buffer.size(), static_cast<std::size_t>(t_offset));
		break;

	default:
		throw LogicError{ formatString("BufferStream received invalid ESeekMode value (%d).", static_cast<int>(t_mode)) };
	}

	if (m_buffer.size() < m_cursor)
	{
		// Zero the new memory.
		m_buffer.resize(m_cursor, std::byte{});
	}

	return m_cursor;
}

Span<std::byte> BufferStream::Map(std::size_t t_offset, std::size_t t_length)
{
	if (t_length == 0)
	{
		return {};
	}

	// Map() can extend the buffer if necessary, like Write().
	std::size_t const mapEndOffset = sumNoOverflow(t_offset, t_length);
	t_length = mapEndOffset - t_offset;
	if (m_buffer.size() < mapEndOffset)
	{
		// Zero the new memory.
		m_buffer.resize(mapEndOffset, std::byte{});
	}

	return { m_buffer.data() + t_offset, t_length };
}

Span<std::byte const> BufferStream::MapReadOnly(std::size_t t_offset, std::size_t t_length) noexcept
{
	// MapReadOnly() doesn't modify the underlying buffer, like Read().
	// It cannot map beyond what's already available.
	if ((t_length == 0) || (m_buffer.size() <= t_offset))
	{
		return {};
	}

	std::size_t const mappedLength = std::min(m_buffer.size() - t_offset, t_length);
	return { m_buffer.data() + t_offset, mappedLength };
}

bool BufferStream::Unmap(Span<std::byte const> /*t_buffer*/) noexcept
{
	// Nothing to do.
	return true;
}
}
