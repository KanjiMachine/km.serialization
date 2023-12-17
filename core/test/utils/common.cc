//!
//! @file   utils/common.cc
//! @author KanjiMachine
//! @brief  Common utilities for unit tests.
//!

#include "common.h"

// C++
#include <cstring>

namespace km::serialization::unit_tests
{

bool are_byte_buffers_equal(span<std::byte const> t_left, span<std::byte const> t_right) noexcept
{
	return
		(t_left.get_size() == t_right.get_size()) &&
		(t_left.is_empty() || (std::memcmp(t_left.get_data(), t_right.get_data(), t_left.get_size()) == 0));
}

const_string_view buffer_to_string_view(span<std::byte const> t_buffer) noexcept
{
	return {
		reinterpret_cast<char const*>(t_buffer.get_data()),
		t_buffer.get_size()
	};
}

span<std::byte const> string_to_buffer_view(const_string_view t_string) noexcept
{
	return {
		reinterpret_cast<std::byte const*>(t_string.get_data()),
		t_string.get_size()
	};
}

}
