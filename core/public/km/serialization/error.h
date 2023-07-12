//!
//! @file   km/serialization/error.h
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
class KM_SERIALIZATION_API runtime_error : public std::runtime_error
{
public:
	//! @brief Construct an error object.
	//! @param t_message The message to embed in the object.
	explicit runtime_error(char const* t_message);

	//! @brief Construct an error object.
	//! @param t_message The message to embed in the object.
	explicit runtime_error(std::string const& t_message);

	runtime_error(runtime_error const&) noexcept;

	runtime_error& operator=(runtime_error const&) noexcept;
};

//! @brief Exception class thrown by serialization functions and archive to declare a fatal error that is caused by a faulty implementation (e.g. unhandled primitive type).
//! If the serialization logic throws an exception (regardless of the type), then the logic cannot be recovered and the current serialization flow must be aborted.
class KM_SERIALIZATION_API logic_error : public std::logic_error
{
public:
	//! @brief Construct an error object.
	//! @param t_message The message to embed in the object.
	explicit logic_error(char const* t_message);

	//! @brief Construct an error object.
	//! @param t_message The message to embed in the object.
	explicit logic_error(std::string const& t_message);

	logic_error(logic_error const&) noexcept;

	logic_error& operator=(logic_error const&) noexcept;
};

}
