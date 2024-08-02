//!
//! \file   km/serialization/archives/json_output_archive.h
//! \author KanjiMachine
//! \brief  Output archive based on the JSON standard.
//!

#pragma once

// C++
#include <memory>

// km.serialization
#include <km/serialization/archive.h>

namespace km::serialization
{
class stream;
}

namespace km::serialization
{

//! \brief Output archive implementation that serializes data as JSON.
//! \details It's an RAII archive class, and as such, data is fully written into the stream only on destruction.
//! This class follows the design pattern of the km.serialization library (that is, it throws exceptions of appropriate type in case of errors).
//! Since data is finalized during destruction, it's possible that the destructor throws.
class KM_SERIALIZATION_JSON_API json_output_archive final : public archive
{
	struct state;

public:
	//! \brief Create an archive.
	//! \param t_output_stream The stream where the JSON output will be written.
	//! \param t_indent How many characters to use for indentation (pretty printing). A negative value disables indentation, and the output will be written in the most compact way possible.
	//! \param t_indent_with_tabs If t_indent >= 0, then it determines whether to use tabs instead of spaces for indentation.
	json_output_archive(stream& t_output_stream, int t_indent = -1, bool t_indent_with_tabs = false);
	json_output_archive(json_output_archive const&) = delete;
	json_output_archive(json_output_archive&&) noexcept = delete;
	~json_output_archive() noexcept(false);

	json_output_archive& operator=(json_output_archive const&) = delete;
	json_output_archive& operator=(json_output_archive&&) noexcept = delete;

protected:
	// archive
	virtual bool process(void* t_object, type_id t_type_id) override;
	virtual void enter_section(char const* t_name) override;
	virtual void exit_section() override;
	// ~archive

private:
	//! \brief The archive's internal state.
	std::unique_ptr<state> m_state;
};

}
