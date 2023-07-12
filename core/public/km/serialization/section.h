//!
//! @file   km/serialization/section.h
//! @author KanjiMachine
//! @brief  Serialization sections.
//!

#pragma once

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! @brief RAII class that creates a section in the current scope.
//! All the objects serialized during a section object's lifetime will be enclosed in its scope.
class section
{
public:
	//! @brief Create a section with the given name.
	//! @warning This method can throw if archive::enter_section() throws an exception; in such case (regardless of the exception type),
	//! the logic cannot be recovered and the current serialization flow must be aborted.
	//! @param t_archive The archive where the section will be created.
	//! @param t_key The section's name; if nullptr or empty, then no section will be created.
	section(archive& t_archive, char const* t_key);

	section(section const&) = delete;
	section(section&&) noexcept;

	//! @brief Close the current section.
	//! @warning This method can throw if archive::exit_section() throws an exception; in such case (regardless of the exception type),
	//! the logic cannot be recovered and the current serialization flow must be aborted.
	~section() noexcept(false);

	section& operator=(section) noexcept;

private:
	archive* m_archive;
	int m_exceptions_count;
};

}

#include "section.inl"
