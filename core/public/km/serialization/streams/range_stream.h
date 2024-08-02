//!
//! \file   km/serialization/streams/range_stream.h
//! \author KanjiMachine
//! \brief  Serialization stream that provides a restricted window over another stream.
//!

#pragma once

// C++
#include <cstddef>

#include "../stream.h"

namespace km::serialization
{

//! \brief Filter stream that provides a restricted window over another stream.
//! \details The data window always begins at the source stream's current position, regardless if it's seekable or not.
//! The stream's capabilities are determined by the source stream, but they can be optionally restricted.
//! Contrary to most filter streams, this stream preserves the map capability of the source stream.
class range_stream final : public stream
{
public:
	//! \brief Construct a range stream.
	//! \param t_source_stream The source stream; it determines the range stream's capabilities.
	//! \param t_window_size The data window's size.
	KM_SERIALIZATION_API explicit range_stream(stream& t_source_stream, stream_size t_window_size) noexcept;

	//! \brief Construct a range stream with restricted capabilities.
	//! \param t_source_stream The source stream; it determines the range stream's capabilities.
	//! \param t_allowed_capabilities Which capabilities from the source stream should be preserved.
	//! \param t_window_size The data window's size.
	KM_SERIALIZATION_API explicit range_stream(stream& t_source_stream, stream_capabilities t_allowed_capabilities, stream_size t_window_size) noexcept;

	range_stream(range_stream const&) = delete;
	range_stream(range_stream&&) noexcept = delete;
	KM_SERIALIZATION_API ~range_stream();

	//! \brief Get the data window size.
	//! \return The data window size.
	KM_SERIALIZATION_API stream_size get_window_size() const;

	//! \brief Get the offset of the data window itself from the beginning of the stream.
	//! \details The value returned by this method is meaningful only if this stream (not the source stream) is seekable.
	//! \return The offset of the data window if this stream is seekable; 0 otherwise.
	KM_SERIALIZATION_API stream_size get_window_begin_offset() const;

	// stream
	KM_SERIALIZATION_API virtual stream_size read(span<std::byte> t_buffer) override;
	KM_SERIALIZATION_API virtual stream_size write(span<std::byte const> t_buffer) override;
	KM_SERIALIZATION_API virtual stream_size tell() const override;
	KM_SERIALIZATION_API virtual stream_size seek(stream_size t_offset, seek_mode t_mode) override;
	KM_SERIALIZATION_API virtual span<std::byte> map(stream_size t_offset, stream_size t_length) override;
	KM_SERIALIZATION_API virtual span<std::byte const> map_read_only(stream_size t_offset, stream_size t_length) override;
	KM_SERIALIZATION_API virtual bool unmap(span<std::byte const> t_buffer) override;
	KM_SERIALIZATION_API virtual bool flush() override;
	// ~stream

	range_stream& operator=(range_stream const&) = delete;
	range_stream& operator=(range_stream&&) noexcept = delete;

private:
	stream_size _tell() const noexcept;
	stream_size _clamp_in_window(stream_size t_offset) const noexcept;

private:
	stream& m_source_stream;
	stream_size m_window_size;
	stream_size m_current_window_size;
	stream_size m_window_begin_offset;
};

}
