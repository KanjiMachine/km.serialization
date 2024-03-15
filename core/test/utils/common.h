//!
//! @file   utils/common.h
//! @author KanjiMachine
//! @brief  Common utilities for unit tests.
//!

#pragma once

// C++
#include <ostream>
#include <random>
#include <string>
#include <vector>

// km.common
#include <km/platform.h>
#include <km/span.h>
#include <km/span_utils.h>
#include <km/string_view.h>

// km.serialization
#include <km/serialization/archives/text_archive_encoding.h>

namespace km::serialization
{
class archive;
}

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

//! @brief 'Touch' a file (like the UNIX 'touch' command).
//! @param t_file_path Path to the file to touch.
//! @return true if the file was touched successfully; false otherwise.
bool touch_file(std::string const& t_file_path);

//! @brief Read the content of a file.
//! @param t_file_path Path to the file to read.
//! @return The file's content.
std::vector<std::byte> read_file(std::string const& t_file_path);

//! @brief Write data to a file.
//! The file's content will be overwritten.
//! @param t_file_path Path to the file to write.
//! @param t_data Data to write into the file.
//! @return true on success; false otherwise.
bool write_file(std::string const& t_file_path, std::vector<std::byte> const& t_data);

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

//! @brief Serializable type used to test archives w.r.t. sections.
struct section_test
{
	int int_section_value;
	bool bool_section_value;
	float float_section_value;

	//! @brief Serialization function for 'section_test'.
	//! This function does the following, in order:
	//! - It serializes 'int_section_value' within a section named 'int_section'.
	//! - It serializes 'bool_section_value' within a section named 'bool_section'.
	//! - It opens a nested section named 'nested_section'.
	//!	- It serializes 'float_section_value' within a section named 'float_section'.
	//! - It closes the nested section 'nested_section'.
	//! @param t_archive The archive instance processing this object.
	void serialize(archive& t_archive);
};

bool operator==(section_test const& t_left, section_test const& t_right) noexcept;
bool operator!=(section_test const& t_left, section_test const& t_right) noexcept;

//! @brief Pretty print a 'section_test' object.
//! @param t_stream The output stream.
//! @param t_object The 'section_test' object.
//! @return t_stream.
std::ostream& operator<<(std::ostream& t_stream, section_test const& t_object);

//! @brief Helper that prints a std::wstring into a narrow char output stream (std::ostream).
struct print_wstring
{
	std::wstring const& value;
};
std::ostream& operator<<(std::ostream& t_stream, print_wstring const& t_object);

#if KM_HAS_CHAR8
//! @brief Helper that prints a std::u8string into a narrow char output stream (std::ostream).
struct print_u8string
{
	std::u8string const& value;
};
std::ostream& operator<<(std::ostream& t_stream, print_u8string const& t_object);
#endif

//! @brief Helper that prints a std::u16string into a narrow char output stream (std::ostream).
struct print_u16string
{
	std::u16string const& value;
};
std::ostream& operator<<(std::ostream& t_stream, print_u16string const& t_object);

//! @brief Helper that prints a std::u32string into a narrow char output stream (std::ostream).
struct print_u32string
{
	std::u32string const& value;
};
std::ostream& operator<<(std::ostream& t_stream, print_u32string const& t_object);

//! @brief Helper that prints a std::byte into a narrow char output stream (std::ostream).
struct print_byte
{
	std::byte value;
};
std::ostream& operator<<(std::ostream& t_stream, print_byte const& t_object);

//! @brief Helper that prints a km::span<std::byte const> into a narrow char output stream (std::ostream).
struct print_byte_buffer
{
	span<std::byte const> value;
	std::size_t limit;
};
std::ostream& operator<<(std::ostream& t_stream, print_byte_buffer const& t_object);

//! \brief Helper that prints a std::vector into a narrow char output stream (std::ostream).
template<typename T, typename Allocator>
struct print_vector
{
	std::vector<T, Allocator> const& value;
	std::size_t limit;

	explicit print_vector(std::vector<T, Allocator> const& t_value, std::size_t t_limit) :
		value{ t_value },
		limit{ t_limit }
	{}
};
template<typename T, typename Allocator>
std::ostream& operator<<(std::ostream& t_stream, print_vector<T, Allocator> const& t_object);

//! \brief Trait that determines whether a type is an instance of the std::vector class template or not.
//! \tparam T The type to check.
template<typename T>
struct is_std_vector : std::false_type {};

template<typename T, typename Allocator>
struct is_std_vector<std::vector<T, Allocator>> : std::true_type {};

//! \brief Compile-time constant equal to true iff the type is an instance of the std::vector class template.
//! \tparam T The type to check.
template<typename T>
static constexpr bool is_std_vector_v = is_std_vector<T>::value;

//! \brief Helper that prints a km::serialization::print_text_archive_encoding into a narrow char output stream (std::ostream).
struct print_text_archive_encoding
{
	text_archive_encoding value;
};
std::ostream& operator<<(std::ostream& t_stream, print_text_archive_encoding const& t_object);

constexpr std::size_t pretty_print_byte_span_limit = 256;
constexpr std::size_t pretty_print_vector_limit = 32;

//! @brief Get a wrapper that "pretty prints" an object into a narrow char stream (std::ostream).
//! @param t_object The object to "pretty print".
//! @return A suitable wrapper object to be fed to std::ostream, or a const reference to t_object itself if it doesn't have one.
template<typename T>
auto pretty_print_wrapper(T const& t_object)
{
	if constexpr (std::is_same_v<T, std::wstring>)
	{
		return print_wstring{ t_object };
	}
#if KM_HAS_CHAR8
	else if constexpr (std::is_same_v<T, std::u8string>)
	{
		return print_u8string{ t_object };
	}
#endif
	else if constexpr (std::is_same_v<T, std::u16string>)
	{
		return print_u16string{ t_object };
	}
	else if constexpr (std::is_same_v<T, std::u32string>)
	{
		return print_u32string{ t_object };
	}
	else if constexpr (std::is_same_v<T, std::byte>)
	{
		return print_byte{ t_object };
	}
	else if constexpr (traits::is_any_of_v<T, span<std::byte>, span<std::byte const>>)
	{
		return print_byte_buffer{ t_object, pretty_print_byte_span_limit };
	}
	else if constexpr (std::is_same_v<T, std::vector<std::byte>>)
	{
		return print_byte_buffer{ to_span(t_object), pretty_print_byte_span_limit };
	}
	else if constexpr (is_std_vector_v<T>)
	{
		return print_vector{ t_object, pretty_print_vector_limit };
	}
	else if constexpr (std::is_same_v<T, text_archive_encoding>)
	{
		return print_text_archive_encoding{ t_object };
	}
	else
	{
		return static_cast<T const&>(t_object);
	}
}

template<typename T, typename Allocator>
std::ostream& operator<<(std::ostream& t_stream, print_vector<T, Allocator> const& t_object)
{
	std::size_t const size = t_object.value.size();
	t_stream << "[" << size << "]{";
	if (size > 0)
	{
		if ((t_object.limit == 0) || (size <= t_object.limit))
		{
			t_stream << " ";
			bool print_separator = false;
			for (T const& element : t_object.value)
			{
				if (print_separator)
				{
					t_stream << ", ";
				}
				else
				{
					print_separator = true;
				}
				t_stream << pretty_print_wrapper(element);
			}
			t_stream << " ";
		}
		else // Buffer too big.
		{
			t_stream << " ... ";
		}
	}
	return t_stream << "}";
}

}
