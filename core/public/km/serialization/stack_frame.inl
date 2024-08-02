//!
//! \file   km/serialization/stack_frame.inl
//! \author KanjiMachine
//! \brief  Serialization stack frame.
//!

#pragma once

#include "stack_frame.h"

#include "archive.h"

namespace km::serialization
{

inline stack_frame::stack_frame(archive& t_archive) noexcept :
	m_archive{ t_archive },
	m_previous_frame{ std::exchange(t_archive.m_stack_frame_list_head, this) }
{
}

inline stack_frame::~stack_frame() noexcept(false)
{
	m_archive.m_stack_frame_list_head = m_previous_frame;
}

inline archive& stack_frame::get_archive() const noexcept
{
	return m_archive;
}

}
