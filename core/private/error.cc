//!
//! @file   error.cc
//! @author KanjiMachine
//! @brief  Error handling in serialization code.
//!

#include "error.h"

namespace km::serialization
{

runtime_error::runtime_error(char const* t_message) :
	std::runtime_error{ t_message }
{
}

runtime_error::runtime_error(std::string const& t_message) :
	std::runtime_error{ t_message }
{
}

runtime_error::runtime_error(runtime_error const& t_other) noexcept :
	std::runtime_error{ static_cast<std::runtime_error const&>(t_other) }
{
}

runtime_error& runtime_error::operator=(runtime_error const& t_other) noexcept
{
	std::runtime_error::operator=(static_cast<std::runtime_error const&>(t_other));
	return *this;
}

logic_error::logic_error(char const* t_message) :
	std::logic_error{ t_message }
{
}

logic_error::logic_error(std::string const& t_message) :
	std::logic_error{ t_message }
{
}

logic_error::logic_error(logic_error const& t_other) noexcept :
	std::logic_error{ static_cast<std::logic_error const&>(t_other) }
{
}

logic_error& logic_error::operator=(logic_error const& t_other) noexcept
{
	std::logic_error::operator=(static_cast<std::logic_error const&>(t_other));
	return *this;
}

}
