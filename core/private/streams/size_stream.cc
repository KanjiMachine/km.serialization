//!
//! @file   streams/size_stream.cc
//! @author KanjiMachine
//! @brief  Serialization stream that keeps track only of the size of the data written to it.
//!

#include "streams/size_stream.h"

#include "error.h"
#include "streams/common.h"

// KM.Common
#include <KM/FormatString.h>
#include <KM/MathUtils.h>
#include <KM/Span.h>

namespace km::serialization
{
SizeStream::SizeStream() noexcept :
	IStream{ ECapability::Output | ECapability::Seek },
	m_cursor{},
	m_totalSize{}
{
}

std::size_t SizeStream::GetTotalSize() const noexcept
{
	return m_totalSize;
}

void SizeStream::Reset() noexcept
{
	m_cursor = 0;
	m_totalSize = 0;
}

std::size_t SizeStream::Write(Span<std::byte const> t_buffer) noexcept
{
	// Prevent the cursor from overflowing.
	std::size_t const newCursor = sumNoOverflow(m_cursor, t_buffer.GetSize());
	std::size_t const dataWritten = newCursor - m_cursor;
	SetCursor(newCursor);
	return dataWritten;
}

std::size_t SizeStream::Tell() const noexcept
{
	return m_cursor;
}

std::size_t SizeStream::Seek(std::ptrdiff_t t_offset, ESeekMode t_mode)
{
	std::size_t newCursor;
	switch (t_mode)
	{
	case ESeekMode::Offset:
		newCursor = streams_utils::sum(m_cursor, t_offset);
		break;

	case ESeekMode::Start:
		newCursor = streams_utils::sum(0, t_offset);
		break;

	case ESeekMode::End:
		newCursor = streams_utils::sum(m_totalSize, t_offset);
		break;

	default:
		throw LogicError{ formatString("km::serialization::SizeStream received invalid ESeekMode value (%d).", static_cast<int>(t_mode)) };
	}

	SetCursor(newCursor);
	return m_cursor;
}

void SizeStream::SetCursor(std::size_t t_cursor) noexcept
{
	m_cursor = t_cursor;
	m_totalSize = std::max(m_totalSize, t_cursor);
}
}
