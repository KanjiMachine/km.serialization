//!
//! \file   km/serialization/stack_frame.h
//! \author KanjiMachine
//! \brief  Serialization stack frame.
//!

#pragma once

// C++
#include <string>

namespace km::serialization
{
class archive;
class logic_error;
class runtime_error;
}

namespace km::serialization
{

//! \brief Serialization stack frame.
//! \details A stack frame represents a step in the serialization process, and provides additional useful information in case of errors.
class stack_frame
{
	friend class logic_error;
	friend class runtime_error;

public:
	//! \brief Create a new serialization stack frame.
	//! \param t_archive The archive used for serialization.
	stack_frame(archive& t_archive) noexcept;

	stack_frame(stack_frame const&) = delete;
	stack_frame(stack_frame&&) noexcept = delete;

	//! \brief Pop this frame from the serialization stack.
	virtual ~stack_frame() noexcept(false);

	stack_frame& operator=(stack_frame const&) = delete;
	stack_frame& operator=(stack_frame&&) noexcept = delete;

protected:
	archive& get_archive() const noexcept;

	//! \brief Append an identifier for this frame to the stack path.
	//! \param t_path The string where the identifier must be appended.
	virtual void append_frame_name(std::string& t_path) const = 0;

private:
	//! \brief Dump the current serialization stack of an archive.
	//! \param t_archive The archive whose serialization stack will be dumped.
	//! \return A string representing the archive's current serialization stack.
	KM_SERIALIZATION_API static std::string dump_current_stack(archive const& t_archive);

private:
	archive& m_archive;
	stack_frame* m_previous_frame;
};

}

#include "stack_frame.inl"
