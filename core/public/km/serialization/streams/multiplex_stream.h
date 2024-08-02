//!
//! \file   km/serialization/streams/multiplex_stream.h
//! \author KanjiMachine
//! \brief  Serialization stream that multiplexes the data flow through a dynamic set of streams.
//!

#pragma once

// C++
#include <cstddef>
#include <vector>

#include "../stream.h"

namespace km::serialization
{

//! \brief Filter stream that multiplexes all the stream operations through a dynamic set of streams.
//! \details The stream where all the operations are redirected to is called the 'active' stream. At most one stream can be active at a certain moment.
//! This stream is not mappable.
class multiplex_stream final : public stream
{
public:
	//! \brief Construct a multiplex stream.
	//! \param t_capabilities The stream's capabilities; the value stream_capability::map is ignored.
	KM_SERIALIZATION_API explicit multiplex_stream(stream_capabilities t_capabilities) noexcept;

	multiplex_stream(multiplex_stream const&) = delete;
	multiplex_stream(multiplex_stream&&) noexcept = delete;
	KM_SERIALIZATION_API ~multiplex_stream();

	//! \brief Check if there's an active stream set.
	//! \return true if there's an active stream set; false otherwise.
	KM_SERIALIZATION_API bool has_active_stream() const noexcept;

	//! \brief Add a stream.
	//! \details If the stream to add is not compatible with this stream's capabilities then it won't be added.
	//! \param t_stream The stream to add.
	//! \return true if the stream was added successfully; false otherwise.
	KM_SERIALIZATION_API bool add_stream(stream& t_stream);

	//! \brief Remove a stream.
	//! \details If the active stream is being removed, then the active stream needs to be set again.
	//! \param t_stream The stream to add.
	//! \return true if the stream was added successfully; false otherwise.
	KM_SERIALIZATION_API bool remove_stream(stream& t_stream);

	//! \brief Remove all the streams.
	KM_SERIALIZATION_API void remove_all_streams();

	//! \brief Set the active stream.
	//! \details The stream must have been added with add_stream().
	//! \param t_stream The stream to set as active.
	//! \return true if the stream was successfully set as active; false otherwise.
	KM_SERIALIZATION_API bool set_active_stream(stream& t_stream);

	// stream
	KM_SERIALIZATION_API virtual stream_size read(span<std::byte> t_buffer) override;
	KM_SERIALIZATION_API virtual stream_size write(span<std::byte const> t_buffer) override;
	KM_SERIALIZATION_API virtual stream_size tell() const override;
	KM_SERIALIZATION_API virtual stream_size seek(stream_size t_offset, seek_mode t_mode) override;
	KM_SERIALIZATION_API virtual bool flush() override;
	// ~stream

	multiplex_stream& operator=(multiplex_stream const&) = delete;
	multiplex_stream& operator=(multiplex_stream&&) noexcept = delete;

private:
	//! \brief Get the active stream.
	//! \note Precondition: this stream has an active stream.
	//! \return The active stream.
	stream& get_active_stream() const noexcept;

private:
	std::vector<stream*> m_streams;
	std::size_t m_active_stream_index;
};

}
