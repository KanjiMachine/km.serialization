//!
//! @file   utils/common.cc
//! @author KanjiMachine
//! @brief  Common utilities for unit tests.
//!

#include "common.h"

// C++
#include <cstring>

// km.common
#include <km/math_utils.h>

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

random_byte_generator::random_byte_generator() :
	m_internal_rng{ std::random_device{}() },
	m_last_generated_value{},
	m_shift_counter{ sizeof(std::uint64_t) - 1 }
{
}

std::byte random_byte_generator::operator()()
{
	++m_shift_counter;
	if (m_shift_counter < sizeof(std::uint64_t))
	{
		m_last_generated_value = rotl(m_last_generated_value, CHAR_BIT);
	}
	else
	{
		m_shift_counter = 0;
		m_last_generated_value = m_internal_rng();
	}
	std::uint64_t constexpr mask = std::numeric_limits<std::underlying_type_t<std::byte>>::max();
	return static_cast<std::byte>(m_last_generated_value & mask);
}

}
