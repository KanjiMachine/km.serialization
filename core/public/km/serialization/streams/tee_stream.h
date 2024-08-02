//!
//! \file   km/serialization/streams/tee_stream.h
//! \author KanjiMachine
//! \brief  Serialization stream that writes all the data to an additional stream.
//!

#pragma once

// C++
#include <cstddef>

#include "../stream.h"

namespace km::serialization
{

//! \brief Filter stream that writes all the data flowing though it in an auxiliary output stream.
//! \details A tee stream is always associated to 2 streams:
//! - Main stream: the stream that is the main target of the data flow; all the read/write/tell/seek operations are forwarded to this stream.
//! - Side stream: auxiliary output stream where all the data that flows from/to the main stream is written in addition to the main stream.
//! The capabilities of the tee stream are the same as the main stream; however, this stream is never mappable.
//! Flushing a tee stream flushes both the main and side streams.
//! \note Here's a graph of the data flow for the 4 supported operations:
//!
//! read:  tee ------> main
//!               |
//!               v
//!              side
//!
//! write: tee <------ main
//!               |
//!               v
//!              side
//!
//! seek:  tee ------> main
//!
//! tell:  tee <------ main
//!
class tee_stream final : public stream
{
public:
	//! \brief Construct a tee stream.
	//! \param t_main_stream The main stream
	//! \param t_side_stream The side stream.
	//! \param t_capabilities The stream's capabilities; this value is combined with the capabilities inferred from the main stream; the value stream_capability::map is ignored.
	KM_SERIALIZATION_API explicit tee_stream(stream& t_main_stream, stream& t_side_stream, stream_capabilities t_capabilities = stream_capability::input | stream_capability::output | stream_capability::seek) noexcept;

	tee_stream(tee_stream const&) = delete;
	tee_stream(tee_stream&&) noexcept = delete;

	// stream
	KM_SERIALIZATION_API virtual stream_size read(span<std::byte> t_buffer) override;
	KM_SERIALIZATION_API virtual stream_size write(span<std::byte const> t_buffer) override;
	KM_SERIALIZATION_API virtual stream_size tell() const override;
	KM_SERIALIZATION_API virtual stream_size seek(stream_size t_offset, seek_mode t_mode) override;
	KM_SERIALIZATION_API virtual bool flush() override;
	// ~stream

	tee_stream& operator=(tee_stream const&) = delete;
	tee_stream& operator=(tee_stream&&) noexcept = delete;

private:
	stream& m_main_stream;
	stream& m_side_stream;
};

}
