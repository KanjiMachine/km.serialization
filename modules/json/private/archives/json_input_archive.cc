//!
//! @file   archives/json_input_archive.cc
//! @author KanjiMachine
//! @brief  Input archive based on the JSON standard.
//!

#include "archives/json_input_archive.h"

// C++
#include <functional>
#include <vector>

// RapidJSON
#include <rapidjson/document.h>

// km.common
#include <km/base64.h>
#include <km/format_string.h>
#include <km/platform.h>
#include <km/span.h>

// km.serialization
#include <km/serialization/error.h>
#include <km/serialization/interfaces/bit_set.h>
#include <km/serialization/interfaces/blob.h>
#include <km/serialization/interfaces/container.h>
#include <km/serialization/interfaces/optional.h>
#include <km/serialization/interfaces/string.h>
#include <km/serialization/narrow_cast.h>
#include <km/serialization/stream.h>

#include "common.h"

#if !KM_HAS_UINT64 || !KM_HAS_INT64
#error "km::serialization::json_input_archive requires 64-bit fixed-width integer type, but the target platform doesn't define it."
#endif

namespace km::serialization
{

namespace detail_json_input_archive
{

//! @brief Custom RapidJSON stream class that reads from a memory buffer (memory-mapped I/O).
//! Check the RapidJSON documentation for more details about the implemented member functions.
//! This class might follow a different naming convention for its members in order to meet the requirements for RapidJSON streams.
class _rapidjson_mmio_stream
{
public:
	using Ch = char;

public:
	_rapidjson_mmio_stream(span<std::byte const> t_buffer) :
		m_data{ t_buffer },
		m_current{ reinterpret_cast<char const*>(m_data.get_data()) },
		m_end{ m_current + m_data.get_size() }
	{
	}

	Ch Peek() const
	{
		if (m_current < m_end)
		{
			return *m_current;
		}

		// End of data.
		return '\0';
	}

	Ch Take()
	{
		if (m_current < m_end)
		{
			return *(m_current++);
		}

		// End of data.
		return '\0';
	}

	std::size_t Tell() const
	{
		return m_current - reinterpret_cast<char const*>(m_data.get_data());
	}

	Ch* PutBegin()
	{
		// Not used.
		return nullptr;
	}

	void Put(Ch c)
	{
		// Not used.
	}

	void Flush()
	{
		// Not used.
	}

	std::size_t PutEnd(Ch*)
	{
		// Not used.
		return 0;
	}

private:
	span<std::byte const> m_data;
	char const* m_current;
	char const* m_end;
};

//! @brief Custom RapidJSON stream class that reads from the km::serialization::stream object via read().
//! Check the RapidJSON documentation for more details about the implemented member functions.
//! This class might follow a different naming convention for its members in order to meet the requirements for RapidJSON streams.
class _rapidjson_read_stream
{
public:
	using Ch = char;

public:
	_rapidjson_read_stream(stream& t_stream) :
		m_stream{ t_stream },
		m_peek_byte{},
		m_has_peek_byte{ false }
	{
	}

	Ch Peek() const
	{
		// stream doesn't have peek functionality. read a byte and cache it.
		if (!m_has_peek_byte)
		{
			if (m_stream.read({ reinterpret_cast<std::byte*>(&m_peek_byte), 1 }) != 1)
			{
				// End of stream.
				return '\0';
			}

			m_has_peek_byte = true;
		}

		return m_peek_byte;
	}

	Ch Take()
	{
		if (m_has_peek_byte)
		{
			// Return the byte we peeked previously.
			m_has_peek_byte = false;
			return m_peek_byte;
		}

		char data;
		if (m_stream.read({ reinterpret_cast<std::byte*>(&data), 1 }) != 1)
		{
			// End of stream.
			return '\0';
		}

		return data;
	}

	std::size_t Tell() const
	{
		return m_stream.tell();
	}

	Ch* PutBegin()
	{
		// Not used.
		return nullptr;
	}

	void Put(Ch c)
	{
		// Not used.
	}

	void Flush()
	{
		// Not used.
	}

	std::size_t PutEnd(Ch*)
	{
		// Not used.
		return 0;
	}

private:
	stream& m_stream;
	mutable char m_peek_byte;
	mutable bool m_has_peek_byte;
};

//! @brief Parser stack entry.
struct _stack_entry
{
	//! @brief Reference to the value that this stack entry refers to.
	detail_json_archives::rapidjson_value const& value;
	//! @brief Iterator to the next Object member to be checked.
	detail_json_archives::rapidjson_value::ConstMemberIterator next_object_member;

	_stack_entry(detail_json_archives::rapidjson_value const& t_value) :
		value{ t_value },
		next_object_member{}
	{
		if (t_value.IsObject())
		{
			next_object_member = t_value.MemberBegin();
		}
	}
};

//! \brief Convert a string to an UTF-8 encoded character string (char).
//! \param t_string The string to convert.
//! \param t_owner The JSON output archive instance.
//! \return An std::string if CharType != char; t_string otherwise;
template<typename CharType>
std::basic_string<CharType> from_utf8_string(const_string_view t_string, json_input_archive& t_owner)
{
	static unicode::encoding constexpr char_encoding = detail_json_archives::char_type_to_encoding_v<char>;
	static unicode::encoding constexpr encoding = detail_json_archives::char_type_to_encoding_v<CharType>;

	if constexpr (char_encoding == encoding)
	{
		return { reinterpret_cast<CharType const*>(t_string.get_data()), t_string.get_size() };
	}
	else
	{
		std::byte const* begin = reinterpret_cast<std::byte const*>(t_string.get_data());
		std::byte const* const end = reinterpret_cast<std::byte const*>(t_string.get_data() + t_string.get_size());

		std::size_t const length = unicode::count_code_units<encoding, char_encoding>(begin, end);
		std::string encoded_string(length, '\0');
		std::byte* encoded_begin = reinterpret_cast<std::byte*>(encoded_string.data());
		std::byte* const encoded_end = reinterpret_cast<std::byte*>(encoded_string.data() + length);
		if (unicode::convert<encoding, char_encoding>(begin, end, encoded_begin, encoded_end))
		{
			return encoded_string;
		}

		throw runtime_error{ t_owner, "km::serialization::json_input_archive failed conversion of string from UTF-8." };
	}
}

}

struct json_input_archive::state
{
	//! @brief The JSON archive owning this state.
	json_input_archive& owner;

	//! @brief Allocator instance for all the RapidJSON objects.
	rapidjson::CrtAllocator allocator;

	//! @brief The parsed JSON document.
	detail_json_archives::rapidjson_document document{ &allocator, detail_json_archives::rapidjson_document_initial_stack_capacity, &allocator };

	//! @brief The parser stack.
	std::vector<detail_json_input_archive::_stack_entry> stack;

	//! @brief Check if the current value is null or not.
	//! @return true if it's null; false otherwise.
	bool value_is_null() const
	{
		detail_json_input_archive::_stack_entry const& scope = stack.back();
		return scope.value.IsNull();
	}

	//! @brief Parse the current value as a signed integer Number.
	//! @return The parsed value, as signed integer.
	std::int64_t parse_signed_integer_number()
	{
		detail_json_input_archive::_stack_entry& scope = stack.back();
		if (!scope.value.IsInt64())
		{
			throw runtime_error{ owner, "km::serialization::json_input_archive expected a signed integer Number, but it found something else." };
		}

		return scope.value.GetInt64();
	}

	//! @brief Parse the current value as a unsigned integer Number.
	//! @return The parsed value, as unsigned integer.
	std::uint64_t parse_unsigned_integer_number()
	{
		detail_json_input_archive::_stack_entry& scope = stack.back();
		if (!scope.value.IsUint64())
		{
			throw runtime_error{ owner, "km::serialization::json_input_archive expected an unsigned integer Number, but it found something else." };
		}

		return scope.value.GetUint64();
	}

	//! @brief Parse the current value as a floating point Number.
	//! @return The parsed value, as floating point number.
	double parse_floating_point_number()
	{
		detail_json_input_archive::_stack_entry& scope = stack.back();
		if (!scope.value.IsDouble())
		{
			throw runtime_error{ owner, "km::serialization::json_input_archive expected a floating-point Number, but it found something else." };
		}

		return scope.value.GetDouble();
	}

	//! @brief Parse the current value as Boolean.
	//! @return The parsed value, as boolean.
	bool parse_boolean()
	{
		detail_json_input_archive::_stack_entry& scope = stack.back();
		if (!scope.value.IsBool())
		{
			throw runtime_error{ owner, "km::serialization::json_input_archive expected a Boolean, but it found something else." };
		}

		return scope.value.GetBool();
	}

	//! \brief Parse the current value as UTF-8 string.
	//! \tparam T The destination char type.
	//! \return The parsed value, as string converted to the destination char type.
	template<typename T>
	std::basic_string<T> parse_string()
	{
		detail_json_input_archive::_stack_entry& scope = stack.back();
		if (scope.value.IsString())
		{
			static unicode::encoding constexpr char_encoding = detail_json_archives::char_type_to_encoding_v<char>;
			static unicode::encoding constexpr encoding = detail_json_archives::char_type_to_encoding_v<T>;
			if constexpr (char_encoding == encoding)
			{
				return { reinterpret_cast<T const*>(scope.value.GetString()), scope.value.GetStringLength() };
			}
			else
			{
				std::byte const* begin = reinterpret_cast<std::byte const*>(scope.value.GetString());
				std::byte const* const end = reinterpret_cast<std::byte const*>(scope.value.GetString() + scope.value.GetStringLength());
				std::size_t const length = unicode::count_code_units<char_encoding, encoding>(begin, end);
				std::basic_string<T> encoded_string(length, T{});
				std::byte* encoded_begin = reinterpret_cast<std::byte*>(encoded_string.data());
				std::byte* const encoded_end = reinterpret_cast<std::byte*>(encoded_string.data() + length);
				if (unicode::convert<char_encoding, encoding>(begin, end, encoded_begin, encoded_end))
				{
					return encoded_string;
				}
				throw runtime_error{ owner, "km::serialization::json_input_archive failed conversion of string from UTF-8." };
			}
		}

		throw runtime_error{ owner, "km::serialization::json_input_archive expected a String, but it found something else." };
	}

	//! @brief Parse the current value as an Array, and return its size.
	//! @return The number of elements in the parsed Array.
	std::size_t parse_array_size()
	{
		detail_json_input_archive::_stack_entry& scope = stack.back();
		if (!scope.value.IsArray())
		{
			throw runtime_error{ owner, "km::serialization::json_input_archive expected an Array, but it found something else." };
		}

		return scope.value.Size();
	}

	//! @brief Find an object member and push it on the parser stack.
	//! @param t_key The key of the object member to find.
	void open_object_member_value(char const* t_key)
	{
		detail_json_input_archive::_stack_entry& scope = stack.back();
		if (!scope.value.IsObject())
		{
			throw runtime_error{ owner, "km::serialization::json_input_archive couldn't find member '%s' in the current scope because it's not an object.", t_key };
		}

		// If data is parsed in the same order as how it's stored in the JSON, then member iteration can be achieved in O(n) instead of O(n^2).
		if ((scope.next_object_member == scope.value.MemberEnd()) || (scope.next_object_member->name != t_key))
		{
			scope.next_object_member = scope.value.FindMember(t_key);
			if (scope.next_object_member == scope.value.MemberEnd())
			{
				throw runtime_error{ owner, "km::serialization::json_input_archive couldn't find member '%s' in current scope because it doesn't contain such key.", t_key };
			}
		}

		detail_json_archives::rapidjson_value const& member_value = scope.next_object_member->value;
		++scope.next_object_member;
		// Push the member value as the current scope.
		stack.push_back(member_value);
	}

	//! @brief Push an array element on the parser stack.
	//! @param t_index The index of the array element.
	void open_array_element_value(std::size_t t_index)
	{
		detail_json_input_archive::_stack_entry& scope = stack.back();
		if (!scope.value.IsArray())
		{
			throw runtime_error{ owner, "km::serialization::json_input_archive cannot access element of Array because the current value is not an Array." };
		}

		if (scope.value.Size() <= t_index)
		{
			throw logic_error{ owner, "km::serialization::json_input_archive cannot access element of Array because the index is out of bounds." };
		}

		stack.push_back(scope.value.Begin()[t_index]);
	}

	//! @brief Remove the current value from the parser stack.
	//! The value's parent will become the new current value.
	void close_value()
	{
		stack.pop_back();
	}
};

json_input_archive::json_input_archive(stream& t_input_stream) :
	archive{ archive_capability::input },
	m_state{}
{
	// The stream must be an input stream.
	if (!t_input_stream.is_input())
	{
		throw logic_error{ *this, "km::serialization::json_input_archive requires an input stream." };
	}

	std::unique_ptr<struct state> state{ new (struct state){ *this } };

	// Read the JSON data from the stream.
	detail_json_input_archive::_rapidjson_read_stream stream{ t_input_stream };
	state->document.ParseStream(stream);

	// The document value is the root scope.
	state->stack.push_back(state->document);
	m_state = std::move(state);
}

json_input_archive::json_input_archive(span<std::byte const> t_input_buffer) :
	archive{ archive_capability::input },
	m_state{}
{
	std::unique_ptr<struct state> state{ new (struct state){ *this } };

	// Read the JSON data from the buffer.
	detail_json_input_archive::_rapidjson_mmio_stream stream{ t_input_buffer };
	state->document.ParseStream(stream);

	// The document value is the root scope.
	state->stack.push_back(state->document);
	m_state = std::move(state);
}

json_input_archive::~json_input_archive() = default;

bool json_input_archive::process(void* t_object, type_id t_type_id)
{
	if (m_state->stack.empty())
	{
		throw logic_error{ *this, "km::serialization::json_input_archive internal state is corrupted." };
	}

	if (t_type_id == type_id::of<signed int>())
	{
		*reinterpret_cast<signed int*>(t_object) = narrow_cast<signed int>(m_state->parse_signed_integer_number(), *this);
	}
	else if (t_type_id == type_id::of<signed char>())
	{
		*reinterpret_cast<signed char*>(t_object) = narrow_cast<signed char>(m_state->parse_signed_integer_number(), *this);
	}
	else if (t_type_id == type_id::of<signed short int>())
	{
		*reinterpret_cast<signed short int*>(t_object) = narrow_cast<signed short int>(m_state->parse_signed_integer_number(), *this);
	}
	else if (t_type_id == type_id::of<signed long int>())
	{
		*reinterpret_cast<signed long int*>(t_object) = narrow_cast<signed long int>(m_state->parse_signed_integer_number(), *this);
	}
	else if (t_type_id == type_id::of<signed long long int>())
	{
		*reinterpret_cast<signed long long int*>(t_object) = narrow_cast<signed long long int>(m_state->parse_signed_integer_number(), *this);
	}
	else if (t_type_id == type_id::of<unsigned int>())
	{
		*reinterpret_cast<unsigned int*>(t_object) = narrow_cast<unsigned int>(m_state->parse_unsigned_integer_number(), *this);
	}
	else if (t_type_id == type_id::of<unsigned char>())
	{
		*reinterpret_cast<unsigned char*>(t_object) = narrow_cast<unsigned char>(m_state->parse_unsigned_integer_number(), *this);
	}
	else if (t_type_id == type_id::of<unsigned short int>())
	{
		*reinterpret_cast<unsigned short int*>(t_object) = narrow_cast<unsigned short int>(m_state->parse_unsigned_integer_number(), *this);
	}
	else if (t_type_id == type_id::of<unsigned long int>())
	{
		*reinterpret_cast<unsigned long int*>(t_object) = narrow_cast<unsigned long int>(m_state->parse_unsigned_integer_number(), *this);
	}
	else if (t_type_id == type_id::of<unsigned long long int>())
	{
		*reinterpret_cast<unsigned long long int*>(t_object) = narrow_cast<unsigned long long int>(m_state->parse_unsigned_integer_number(), *this);
	}
	else if (t_type_id == type_id::of<float>())
	{
		// For floating points it's acceptable to lose precision.
		*reinterpret_cast<float*>(t_object) = static_cast<float>(m_state->parse_floating_point_number());
	}
	else if (t_type_id == type_id::of<double>())
	{
		*reinterpret_cast<double*>(t_object) = m_state->parse_floating_point_number();
	}
	else if (t_type_id == type_id::of<long double>())
	{
		*reinterpret_cast<long double*>(t_object) = static_cast<long double>(m_state->parse_floating_point_number());
	}
	else if (t_type_id == type_id::of<bool>())
	{
		*reinterpret_cast<bool*>(t_object) = m_state->parse_boolean();
	}
	else if (t_type_id == type_id::of<char>())
	{
		std::string const string_value = m_state->parse_string<char>();
		if (string_value.size() != 1)
		{
			throw runtime_error{ *this, "km::serialization::json_input_archive failed to parse value because the found String doesn't contain a single char." };
		}

		*reinterpret_cast<char*>(t_object) = string_value[0];
	}
	else if (t_type_id == type_id::of<wchar_t>())
	{
		std::wstring const string_value = m_state->parse_string<wchar_t>();
		if (string_value.size() != 1)
		{
			throw runtime_error{ *this, "km::serialization::json_input_archive failed to parse value because the found String doesn't contain a single char." };
		}

		*reinterpret_cast<wchar_t*>(t_object) = string_value[0];
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<char8_t>())
	{
		std::u8string const string_value = m_state->parse_string<char8_t>();
		if (string_value.size() != 1)
		{
			throw runtime_error{ *this, "km::serialization::json_input_archive failed to parse value because the found String doesn't contain a single char." };
		}

		*reinterpret_cast<char8_t*>(t_object) = string_value[0];
	}
#endif
	else if (t_type_id == type_id::of<char16_t>())
	{
		std::u16string const string_value = m_state->parse_string<char16_t>();
		if (string_value.size() != 1)
		{
			throw runtime_error{ *this, "km::serialization::json_input_archive failed to parse value because the found String doesn't contain a single char." };
		}

		*reinterpret_cast<char16_t*>(t_object) = string_value[0];
	}
	else if (t_type_id == type_id::of<char32_t>())
	{
		std::u32string const string_value = m_state->parse_string<char32_t>();
		if (string_value.size() != 1)
		{
			throw runtime_error{ *this, "km::serialization::json_input_archive failed to parse value because the found String doesn't contain a single char." };
		}

		*reinterpret_cast<char32_t*>(t_object) = string_value[0];
	}
	else if (t_type_id == type_id::of<std::byte>())
	{
		*reinterpret_cast<std::byte*>(t_object) = static_cast<std::byte>(narrow_cast<unsigned char>(m_state->parse_unsigned_integer_number(), *this));
	}
	else if (t_type_id == type_id::of<string>())
	{
		auto& string_object = *reinterpret_cast<string*>(t_object);
		std::basic_string<string::char_type> const string_value = m_state->parse_string<string::char_type>();
		std::size_t const string_size = string_value.size();
		if (string_object.get_size() != string_size)
		{
			string_object.resize(string_size);
		}
		std::memcpy(string_object.get_data(), string_value.data(), sizeof(string::char_type) * std::min(string_object.get_size(), string_size));
	}
	else if (t_type_id == type_id::of<wstring>())
	{
		auto& string_object = *reinterpret_cast<wstring*>(t_object);
		std::basic_string<wstring::char_type> const string_value = m_state->parse_string<wstring::char_type>();
		std::size_t const string_size = string_value.size();
		if (string_object.get_size() != string_size)
		{
			string_object.resize(string_size);
		}
		std::memcpy(string_object.get_data(), string_value.data(), sizeof(wstring::char_type) * std::min(string_object.get_size(), string_size));
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<u8string>())
	{
		auto& string_object = *reinterpret_cast<u8string*>(t_object);
		std::basic_string<u8string::char_type> const string_value = m_state->parse_string<u8string::char_type>();
		std::size_t const string_size = string_value.size();
		if (string_object.get_size() != string_size)
		{
			string_object.resize(string_size);
		}
		std::memcpy(string_object.get_data(), string_value.data(), sizeof(u8string::char_type) * std::min(string_object.get_size(), string_size));
	}
#endif
	else if (t_type_id == type_id::of<u16string>())
	{
		auto& string_object = *reinterpret_cast<u16string*>(t_object);
		std::basic_string<u16string::char_type> const string_value = m_state->parse_string<u16string::char_type>();
		std::size_t const string_size = string_value.size();
		if (string_object.get_size() != string_size)
		{
			string_object.resize(string_size);
		}
		std::memcpy(string_object.get_data(), string_value.data(), sizeof(u16string::char_type) * std::min(string_object.get_size(), string_size));
	}
	else if (t_type_id == type_id::of<u32string>())
	{
		auto& string_object = *reinterpret_cast<u32string*>(t_object);
		std::basic_string<u32string::char_type> const string_value = m_state->parse_string<u32string::char_type>();
		std::size_t const string_size = string_value.size();
		if (string_object.get_size() != string_size)
		{
			string_object.resize(string_size);
		}
		std::memcpy(string_object.get_data(), string_value.data(), sizeof(u32string::char_type) * std::min(string_object.get_size(), string_size));
	}
	else if (t_type_id == type_id::of<container>())
	{
		auto& container_object = *reinterpret_cast<container*>(t_object);
		if (container_object.include_size())
		{
			container_object.resize(m_state->parse_array_size());
		}

		std::size_t const size = container_object.get_size();
		detail_json_archives::container_element_frame current_element_frame{ *this };
		for (std::size_t i = 0; i < size; ++i)
		{
			current_element_frame.set_index(i);
			m_state->open_array_element_value(i);
			container_object.serialize_next_element(*this);
			m_state->close_value();
		}
	}
	else if (t_type_id == type_id::of<blob>())
	{
		auto& blob_object = *reinterpret_cast<blob*>(t_object);

		// Get the data as Base64-encoded string.
		std::string const base64_data = m_state->parse_string<char>();
		const_string_view base64_data_view = to_const_string_view(base64_data);
		if (!base64_data_view.starts_with(detail_json_archives::base64_prefix))
		{
			throw runtime_error{ *this, "km::serialization::json_input_archive failed to decode blob data; unknown format." };
		}
		base64_data_view = base64_data_view.substring(detail_json_archives::base64_prefix.get_length());

		// Handle the size.
		std::size_t const decoded_length = base64_decoded_length(base64_data_view);
		if (decoded_length == std::numeric_limits<std::size_t>::max())
		{
			throw runtime_error{ *this, "km::serialization::json_input_archive failed to decode blob data; cannot compute the length of the base64 data." };
		}
		if (blob_object.get_size() != decoded_length)
		{
			blob_object.resize(decoded_length);
		}

		// Decode the data.
		if (!from_base64(base64_data_view, { blob_object.get_data(), blob_object.get_size() }))
		{
			throw runtime_error{ *this, "km::serialization::json_input_archive failed to decode blob data; invalid base64 data." };
		}
	}
	else if (t_type_id == type_id::of<bit_set>())
	{
		auto& bit_set_object = *reinterpret_cast<bit_set*>(t_object);

		// Get the data as bit string.
		std::string bit_string_data = m_state->parse_string<char>();
		const_string_view bit_string_data_view = to_const_string_view(bit_string_data);
		if (!bit_string_data_view.starts_with(detail_json_archives::bit_string_prefix))
		{
			throw runtime_error{ *this, "km::serialization::json_input_archive failed to parse bit set data; unknown format." };
		}
		bit_string_data_view = bit_string_data_view.substring(detail_json_archives::bit_string_prefix.get_length());

		// Handle the size.
		std::size_t const bit_string_length = bit_string_data_view.get_length();
		if (bit_set_object.get_size() != bit_string_length)
		{
			bit_set_object.resize(bit_string_length);
		}

		// Parse the data.
		for (std::size_t i = 0; i < bit_string_length; ++i)
		{
			char const bit = bit_string_data_view[i];
			switch (bit)
			{
			case '0':
				bit_set_object.set_next_bit(false);
				break;

			case '1':
				bit_set_object.set_next_bit(true);
				break;

			default:
				throw runtime_error{
					*this,
					"km::serialization::json_input_archive failed to parse bit set data; found invalid character '%c' in bit string.",
					int(bit)
				};
			}
		}
	}
	else if (t_type_id == type_id::of<optional>())
	{
		auto& optional_object = *reinterpret_cast<optional*>(t_object);

		m_state->open_object_member_value(detail_json_archives::optional_value_member_name);
		if (m_state->value_is_null())
		{
			// Empty optional.
			optional_object.clear_value();
		}
		else
		{
			// Valid optional.
			optional_object.serialize_value(*this);
		}
		m_state->close_value();
	}
	else
	{
		// Value not handled.
		return false;
	}

	// Value handled.
	return true;
}

void json_input_archive::enter_section(char const* t_name)
{
	if ((m_state == nullptr) || m_state->stack.empty())
	{
		throw logic_error{ *this, "km::serialization::json_input_archive internal state is corrupted." };
	}

	m_state->open_object_member_value(t_name);
}

void json_input_archive::exit_section()
{
	if ((m_state == nullptr) || m_state->stack.empty())
	{
		throw logic_error{ *this, "km::serialization::json_input_archive internal state is corrupted." };
	}

	m_state->close_value();
}

}
