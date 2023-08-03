//!
//! @file   km/serialization/error.inl
//! @author KanjiMachine
//! @brief  Error handling in serialization code.
//!

#pragma once

#include "error.h"

namespace km::serialization
{

template<typename ...Args>
runtime_error::runtime_error(archive const& t_archive, char const* t_message, Args&& ...t_message_args) :
	std::runtime_error{ build_error_message(t_archive, t_message, t_message_args...) }
{
}

template<typename ...Args>
logic_error::logic_error(archive const& t_archive, char const* t_message, Args&& ...t_message_args) :
	std::logic_error{ build_error_message(t_archive, t_message, t_message_args...) }
{
}

}
