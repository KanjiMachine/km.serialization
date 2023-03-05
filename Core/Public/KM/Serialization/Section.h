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
	//! @param t_archive The archive where the section will be created.
	//! @param t_szKey The section's name; if nullptr or empty, then no section will be created.
	Section(IArchive& t_archive, char const* t_szKey);

	Section(Section const&) = delete;
	Section(Section&&) noexcept;
	~Section();

	//! @brief Check whether the section was created successfully.
	//! @return true if the section was created; false otherwise.
	bool IsCreated() const noexcept;

	Section& operator=(Section) noexcept;

	explicit operator bool() const noexcept { return IsCreated(); }

private:
	IArchive* m_pArchive;
};
}

#include "Section.inl"
