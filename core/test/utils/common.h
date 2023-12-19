//!
//! @file   utils/common.h
//! @author KanjiMachine
//! @brief  Common utilities for unit tests.
//!

#pragma once

// C++
#include <random>

// km.common
#include <km/span.h>
#include <km/string_view.h>

namespace km::serialization::unit_tests
{

//! @brief Compare 2 byte buffers for equality.
//! @param t_left The first byte buffer.
//! @param t_right The second byte buffer.
//! @return true if the 2 buffers have the same content; false otherwise.
bool are_byte_buffers_equal(span<std::byte const> t_left, span<std::byte const> t_right) noexcept;

//! @brief Reinterpret a byte buffer as a UTF-8 or ASCII string view.
//! @param t_buffer The byte buffer containing the string.
//! @return A string view over the buffer.
const_string_view buffer_to_string_view(span<std::byte const> t_buffer) noexcept;

//! @brief Reinterpret an UTF-8 or ASCII string as a byte buffer view.
//! @param t_string The string view.
//! @return A byte buffer view over the string.
span<std::byte const> string_to_buffer_view(const_string_view t_string) noexcept;

//! @brief Byte literal.
//! @param t_value The byte's value.
//! @return The value as 'std::byte'.
constexpr std::byte operator""_b(unsigned long long t_value) noexcept { return static_cast<std::byte>(t_value); }

//! @brief Random byte generator.
class random_byte_generator
{
public:
	//! @brief Create a random byte generator instance.
	random_byte_generator();

	//! @brief Get a random byte value.
	//! @return A random byte value.
	std::byte operator()();

private:
	std::mt19937_64 m_internal_rng;
	std::uint64_t m_last_generated_value;
	std::size_t m_shift_counter;
};

}
