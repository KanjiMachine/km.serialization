//!
//! @file   KM/Serialization/Error.h
//! @author KanjiMachine
//! @brief  Error handling in serialization code.
//!

#pragma once

// C++
#include <stdexcept>

namespace km::serialization
{
//! @brief Exception class thrown by serialization functions and archive to declare a fatal error that is caused by wrong data (e.g. unexpected serialized value).
//! If the serialization logic throws an exception (regardless of the type), then the logic cannot be recovered and the current serialization flow must be aborted.
class KM_SERIALIZATION_API RuntimeError : public std::runtime_error
{
public:
	//! @brief Construct an error object.
	//! @param t_szMessage The message to embed in the object.
	explicit RuntimeError(char const* t_szMessage);

	//! @brief Construct an error object.
	//! @param t_message The message to embed in the object.
	explicit RuntimeError(std::string const& t_message);

	RuntimeError(RuntimeError const&) noexcept;

	RuntimeError& operator=(RuntimeError const&) noexcept;
};

//! @brief Exception class thrown by serialization functions and archive to declare a fatal error that is caused by a faulty implementation (e.g. unhandled primitive type).
//! If the serialization logic throws an exception (regardless of the type), then the logic cannot be recovered and the current serialization flow must be aborted.
class KM_SERIALIZATION_API LogicError : public std::logic_error
{
public:
	//! @brief Construct an error object.
	//! @param t_szMessage The message to embed in the object.
	explicit LogicError(char const* t_szMessage);

	//! @brief Construct an error object.
	//! @param t_message The message to embed in the object.
	explicit LogicError(std::string const& t_message);

	LogicError(LogicError const&) noexcept;

	LogicError& operator=(LogicError const&) noexcept;
};
}
