//!
//! \file   km/serialization/section.h
//! \author KanjiMachine
//! \brief  Serialization sections.
//!

#pragma once

#include "stack_frame.h"

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! \brief RAII class that creates a section in the current scope.
//! \details All the objects serialized during a section object's lifetime will be enclosed in its scope.
class section : public stack_frame
{
public:
	//! \brief Create a section with the given name for the active archive.
	//! \warning This method can throw if archive::enter_section() throws an exception; in such case (regardless of the exception type),
	//! the logic cannot be recovered and the current serialization flow must be aborted.
	//! \param t_archive The archive used for serialization.
	//! \param t_key The section's name, encoded in UTF-8; if nullptr or empty, then no section will be created.
	section(archive& t_archive, char const* t_key);

	section(section const&) = delete;
	section(section&&) noexcept = delete;

	//! \brief Close the current section.
	//! \warning This method can throw if archive::exit_section() throws an exception; in such case (regardless of the exception type),
	//! the logic cannot be recovered and the current serialization flow must be aborted.
	~section() noexcept(false);

	section& operator=(section const&) = delete;
	section& operator=(section&&) noexcept = delete;

protected:
	// stack_frame
	virtual void append_frame_name(std::string& t_path) const override;
	// ~stack_frame

private:
	char const* m_key;
	int m_exceptions_count;
};

}

#include "section.inl"
