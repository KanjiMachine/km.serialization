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
	//! Any exception thrown by the archive's EnterSection() method passes through this method.
	//! @param t_archive The archive where the section will be created.
	//! @param t_szKey The section's name; if nullptr or empty, then no section will be created.
	Section(IArchive& t_archive, char const* t_szKey);

	Section(Section const&) = delete;
	Section(Section&&) noexcept;

	//! @brief Close the current section.
	//! Any exception thrown by the archive's ExitSection() method passes through this method.
	~Section();

	Section& operator=(Section) noexcept;

private:
	IArchive* m_pArchive;
};
}

#include "Section.inl"
