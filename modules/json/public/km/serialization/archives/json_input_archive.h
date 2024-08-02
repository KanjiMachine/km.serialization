//!
//! \file   km/serialization/archives/json_input_archive.h
//! \author KanjiMachine
//! \brief  Input archive based on the JSON standard.
//!

#pragma once

// C++
#include <cstddef>
#include <memory>

// km.common
#include <km/span.h>

// km.serialization
#include <km/serialization/archive.h>

namespace km::serialization
{
class stream;
}

namespace km::serialization
{

//! \brief Input archive implementation that serializes data as JSON.
//! \details It's an RAII archive class, and as such, data is fully processed by the stream only on destruction.
//! This class follows the design pattern of the km.serialization library (that is, it throws exceptions of appropriate type in case of errors).
//! Since data is finalized during destruction, it's possible that the destructor throws.
class KM_SERIALIZATION_JSON_API json_input_archive final : public archive
{
	struct state;

public:
	//! \brief Create an archive.
	//! \details The data will be read from a stream using the stream API.
	//! \param t_input_stream The stream from which input data will be read.
	json_input_archive(stream& t_input_stream);

	//! \brief Create an archive.
	//! \details The data will be read from a memory buffer (mmio).
	//! \param t_input_buffer The input buffer from which input data will be read.
	json_input_archive(span<std::byte const> t_input_buffer);

	json_input_archive(json_input_archive const&) = delete;
	json_input_archive(json_input_archive&&) noexcept = delete;
	~json_input_archive();

	json_input_archive& operator=(json_input_archive const&) = delete;
	json_input_archive& operator=(json_input_archive&&) noexcept = delete;

protected:
	// archive
	virtual bool process(void* t_object, type_id t_type_id) override;
	virtual void enter_section(char const* t_name) override;
	virtual void exit_section() override;
	// ~archive

private:
	std::unique_ptr<state> m_state;
};

}
