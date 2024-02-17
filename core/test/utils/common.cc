//!
//! @file   utils/common.cc
//! @author KanjiMachine
//! @brief  Common utilities for unit tests.
//!

#include "common.h"

// C++
#include <cstring>
#include <fstream>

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

bool touch_file(std::string const& t_file_path)
{
	std::fstream const stream{ t_file_path, std::ios::out };
	return stream.good();
}

std::vector<std::byte> read_file(std::string const& t_file_path)
{
	std::ifstream file{ t_file_path, std::ios::binary };
	file.seekg(0, std::ios::end);
	std::size_t const file_size = file.tellg();
	file.seekg(0, std::ios::beg);
	std::vector<std::byte> buffer;
	buffer.resize(file_size);
	file.read(reinterpret_cast<char*>(buffer.data()), file_size);
	return buffer;
}

bool write_file(std::string const& t_file_path, std::vector<std::byte> const& t_data)
{
	std::ofstream file{ t_file_path, std::ios::binary | std::ios::trunc };
	file.write(reinterpret_cast<char const*>(t_data.data()), t_data.size());
	file.flush();
	return file.good();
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
