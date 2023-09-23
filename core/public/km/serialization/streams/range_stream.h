//!
//! @file   km/serialization/streams/range_stream.h
//! @author KanjiMachine
//! @brief  Serialization stream that provides a restricted window over another stream.
//!

#pragma once

// C++
#include <cstddef>

#include "../stream.h"

namespace km::serialization
{

//! @brief Filter stream that provides a restricted window over another stream.
//! The data window always begins at the source stream's current position, regardless if it's seekable or not.
//! The stream's capabilities are determined by the source stream, but they can be optionally restricted.
//! Contrary to most filter streams, this stream preserves the map capability of the source stream.
class range_stream final : public stream
{
public:
	//! @brief Construct a range stream.
	//! @param t_source_stream The source stream; it determines the range stream's capabilities.
	//! @param t_window_size The data window's size.
	KM_SERIALIZATION_API explicit range_stream(stream& t_source_stream, std::size_t t_window_size) noexcept;

	//! @brief Construct a range stream with restricted capabilities.
	//! @param t_source_stream The source stream; it determines the range stream's capabilities.
	//! @param t_allowed_capabilities Which capabilities from the source stream should be preserved.
	//! @param t_window_size The data window's size.
	KM_SERIALIZATION_API explicit range_stream(stream& t_source_stream, stream_capabilities t_allowed_capabilities, std::size_t t_window_size) noexcept;

	range_stream(range_stream const&) = delete;
	range_stream(range_stream&&) noexcept = delete;
	KM_SERIALIZATION_API ~range_stream();

	//! @brief Get the data window size.
	//! @return The data window size.
	KM_SERIALIZATION_API std::size_t get_window_size() const;

	//! @brief Get the offset of the data window itself from the beginning of the stream.
	//! The value returned by this method is meaningful only if this stream (not the source stream) is seekable.
	//! @return The offset of the data window if this stream is seekable; 0 otherwise.
	KM_SERIALIZATION_API std::size_t get_window_begin_offset() const;

	// stream
	KM_SERIALIZATION_API virtual std::size_t read(span<std::byte> t_buffer) override;
	KM_SERIALIZATION_API virtual std::size_t write(span<std::byte const> t_buffer) override;
	KM_SERIALIZATION_API virtual std::size_t tell() const override;
	KM_SERIALIZATION_API virtual std::size_t seek(std::ptrdiff_t t_offset, seek_mode t_mode) override;
	KM_SERIALIZATION_API virtual span<std::byte> map(std::size_t t_offset, std::size_t t_length) override;
	KM_SERIALIZATION_API virtual span<std::byte const> map_read_only(std::size_t t_offset, std::size_t t_length) override;
	KM_SERIALIZATION_API virtual bool unmap(span<std::byte const> t_buffer) override;
	KM_SERIALIZATION_API virtual bool flush() override;
	// ~stream

	range_stream& operator=(range_stream const&) = delete;
	range_stream& operator=(range_stream&&) noexcept = delete;

private:
	std::size_t _tell() const noexcept;
	std::size_t clamp_in_window(std::size_t t_offset) const noexcept;

private:
	stream& m_source_stream;
	std::size_t m_window_size;
	std::size_t m_current_window_size;
	std::size_t m_window_begin_offset;
};

}
