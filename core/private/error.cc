//!
//! @file   error.cc
//! @author KanjiMachine
//! @brief  Error handling in serialization code.
//!

#include "error.h"

// C++
#include <cstdio>

// km.common
#include <km/format_string.h>

#include "archive.h"
#include "stack_frame.h"

namespace km::serialization
{

namespace detail_error
{

//! @brief Generate the error message to embed in the exception object.
//! @param t_error_category_name The error category name.
//! @param t_stack_path The archive's serialization stack path.
//! @param t_user_message The error message's user-provided content.
//! @param t_user_args The format string arguments for the user-provided message.
//! @return The error message to embed in the exception object.
static std::string _build_error_message(const_string_view t_error_category_name, std::string const& t_stack_path, char const* t_user_message, std::va_list t_user_args)
{
	constexpr char message_prefix_without_stack_path_format[] = KM_FMT_STRING_VIEW " serialization error: ";
	constexpr char message_prefix_with_stack_path_format[] = KM_FMT_STRING_VIEW " serialization error at '%s': ";

	bool const has_path = !t_stack_path.empty();
	std::size_t const message_prefix_length = has_path ?
		std::snprintf(nullptr, 0, message_prefix_with_stack_path_format, KM_FMTARG_STRING_VIEW(t_error_category_name), t_stack_path.c_str()) :
		std::snprintf(nullptr, 0, message_prefix_without_stack_path_format, KM_FMTARG_STRING_VIEW(t_error_category_name));

	std::va_list user_args_copy;
	va_copy(user_args_copy, t_user_args);
	std::size_t const message_content_length = std::vsnprintf(nullptr, 0, t_user_message, user_args_copy);
	va_end(user_args_copy);

	std::size_t const message_length = message_prefix_length + message_content_length;
	std::string message;
	message.resize(message_length, '\0');
	if (has_path)
	{
		std::snprintf(message.data(), message_prefix_length + 1, message_prefix_with_stack_path_format, KM_FMTARG_STRING_VIEW(t_error_category_name), t_stack_path.c_str());
	}
	else
	{
		std::snprintf(message.data(), message_prefix_length + 1, message_prefix_without_stack_path_format, KM_FMTARG_STRING_VIEW(t_error_category_name));
	}
	std::vsnprintf(message.data() + message_prefix_length, message_content_length + 1, t_user_message, t_user_args);

	return message;
}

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

std::string runtime_error::build_error_message(archive const& t_archive, char const* t_message, ...)
{
	constexpr const_string_view error_category_name = "Run-time";

	std::va_list message_args;
	va_start(message_args, t_message);
	std::string message = detail_error::_build_error_message(error_category_name, stack_frame::dump_current_stack(t_archive), t_message, message_args);
	va_end(message_args);
	return message;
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

std::string logic_error::build_error_message(archive const& t_archive, char const* t_message, ...)
{
	constexpr const_string_view error_category_name = "Logic";

	std::va_list message_args;
	va_start(message_args, t_message);
	std::string message = detail_error::_build_error_message(error_category_name, stack_frame::dump_current_stack(t_archive), t_message, message_args);
	va_end(message_args);
	return message;
}

}
