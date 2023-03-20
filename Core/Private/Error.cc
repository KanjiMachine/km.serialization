//!
//! @file   Error.cc
//! @author KanjiMachine
//! @brief  Error handling in serialization code.
//!

#include "Error.h"

namespace km::serialization
{
RuntimeError::RuntimeError(char const* t_szMessage) :
	runtime_error{ t_szMessage }
{
}

RuntimeError::RuntimeError(std::string const& t_message) :
	runtime_error{ t_message }
{
}

RuntimeError::RuntimeError(RuntimeError const& t_other) noexcept :
	runtime_error{ static_cast<std::runtime_error const&>(t_other) }
{
}

RuntimeError& RuntimeError::operator=(RuntimeError const& t_other) noexcept
{
	runtime_error::operator=(static_cast<std::runtime_error const&>(t_other));
	return *this;
}

LogicError::LogicError(char const* t_szMessage) :
	logic_error{ t_szMessage }
{
}

LogicError::LogicError(std::string const& t_message) :
	logic_error{ t_message }
{
}

LogicError::LogicError(LogicError const& t_other) noexcept :
	logic_error{ static_cast<std::logic_error const&>(t_other) }
{
}

LogicError& LogicError::operator=(LogicError const& t_other) noexcept
{
	logic_error::operator=(static_cast<std::logic_error const&>(t_other));
	return *this;
}
}
