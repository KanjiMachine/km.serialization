//!
//! @file   stack_frame.cc
//! @author KanjiMachine
//! @brief  Serialization stack frame.
//!

#include "stack_frame.h"

namespace km::serialization
{

std::string stack_frame::dump_current_stack(archive const& t_archive)
{
	constexpr std::size_t stack_path_reserve_size = 256;

	// Build the list of stack frames, then build the path by iterating over them in reverse order.
	std::size_t stack_size{};
	for (stack_frame const* current_frame = t_archive.m_stack_frame_list_head; current_frame != nullptr; current_frame = current_frame->m_previous_frame)
	{
		++stack_size;
	}

	std::vector<stack_frame const*> stack_frames;
	stack_frames.reserve(stack_size);
	for (stack_frame const* current_frame = t_archive.m_stack_frame_list_head; current_frame != nullptr; current_frame = current_frame->m_previous_frame)
	{
		stack_frames.emplace_back(current_frame);
	}

	std::string path;
	path.reserve(stack_path_reserve_size);
	for (auto it = stack_frames.rbegin(); it != stack_frames.rend(); ++it)
	{
		(*it)->append_frame_name(path);
	}

	return path;
}

}
