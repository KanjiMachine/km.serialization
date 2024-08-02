//!
//! \file   utils/container_element_frame.h
//! \author KanjiMachine
//! \brief  Custom frame that provides info about the current container element.
//!

#pragma once

#include "stack_frame.h"

// C++
#include <cstddef>

namespace km::serialization::utils
{

//! \brief Custom stack frame representing container elements.
//! \details This frame embeds the current element's index in the serialization path embedded in error messages.
class container_element_frame : public stack_frame
{
public:
	container_element_frame(archive& t_archive) noexcept;

	//! \brief Set the current element's index.
	//! \param t_index The element's index.
	void set_index(std::size_t t_index);

protected:
	// stack_frame
	virtual void append_frame_name(std::string& t_path) const override;
	// ~stack_frame

private:
	std::size_t m_index;
};

}
