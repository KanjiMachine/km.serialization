//!
//! @file   KM/Serialization/Section.h
//! @author KanjiMachine
//! @brief  Serialization sections.
//!

#pragma once

namespace km::serialization
{
struct IArchive;
}

namespace km::serialization
{
//! @brief RAII class that creates a section in the current scope.
//! All the objects serialized during a Section object's lifetime will be enclosed in its scope.
class Section
{
public:
	//! @brief Create a section with the given name.
	//! @warning This method can throw if IArchive::EnterSection() throws an exception; in such case (regardless of the exception type),
	//! the logic cannot be recovered and the current serialization flow must be aborted.
	//! @param t_archive The archive where the section will be created.
	//! @param t_szKey The section's name; if nullptr or empty, then no section will be created.
	Section(IArchive& t_archive, char const* t_szKey);

	Section(Section const&) = delete;
	Section(Section&&) noexcept;

	//! @brief Close the current section.
	//! @warning This method can throw if IArchive::ExitSection() throws an exception; in such case (regardless of the exception type),
	//! the logic cannot be recovered and the current serialization flow must be aborted.
	~Section() noexcept(false);

	Section& operator=(Section) noexcept;

private:
	IArchive* m_pArchive;
	int m_exceptionsCount;
};
}

#include "Section.inl"
