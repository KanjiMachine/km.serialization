//!
//! \file   km/serialization/error.h
//! \author KanjiMachine
//! \brief  Error handling in serialization code.
//!

#pragma once

// C++
#include <cstdarg>
#include <stdexcept>

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! \brief Exception class thrown by serialization functions and archive to declare a fatal error that is caused by wrong data (e.g. unexpected serialized value).
//! \details If the serialization logic throws an exception (regardless of the type), then the logic cannot be recovered and the current serialization flow must be aborted.
class KM_SERIALIZATION_API runtime_error final : public std::runtime_error
{
public:
	//! \brief Construct a run-time error object.
	//! \param t_archive The archive used for serialization.
	//! \param t_message The message to embed in the object, as a format string.
	//! \param ...t_message_args The format string parameters.
	template<typename ...Args>
	explicit runtime_error(archive const& t_archive, char const* t_message, Args&& ...t_message_args);

	runtime_error(runtime_error const&) noexcept;

	runtime_error& operator=(runtime_error const&) noexcept;

private:
	//! \brief Build the exception's actual error message.
	//! \param t_archive The archive used for serialization.
	//! \param t_message The message to embed in the object, as a format string.
	//! \param ... The format string parameters.
	//! \return The actual error message.
	static std::string build_error_message(archive const& t_archive, char const* t_message, ...);
};

//! \brief Exception class thrown by serialization functions and archive to declare a fatal error that is caused by a faulty implementation (e.g. unhandled primitive type).
//! \details If the serialization logic throws an exception (regardless of the type), then the logic cannot be recovered and the current serialization flow must be aborted.
class KM_SERIALIZATION_API logic_error final : public std::logic_error
{
public:
	//! \brief Construct a logic error object.
	//! \param t_archive The archive used for serialization.
	//! \param t_message The message to embed in the object, as a format string.
	//! \param ...t_message_args The format string parameters.
	template<typename ...Args>
	explicit logic_error(archive const& t_archive, char const* t_message, Args&& ...t_message_args);

	logic_error(logic_error const&) noexcept;

	logic_error& operator=(logic_error const&) noexcept;

private:
	//! \brief Build the exception's actual error message.
	//! \param t_archive The archive used for serialization.
	//! \param t_message The message to embed in the object, as a format string.
	//! \param ... The format string parameters.
	//! \return The actual error message.
	static std::string build_error_message(archive const& t_archive, char const* t_message, ...);
};

}

#include "error.inl"
