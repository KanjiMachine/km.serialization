//!
//! \file   archives/json_output_archive.cc
//! \author KanjiMachine
//! \brief  Output archive based on the JSON standard.
//!

#include "archives/json_output_archive.h"

// C++
#include <functional>
#include <vector>

// RapidJSON
#include <rapidjson/document.h>
#include <rapidjson/prettywriter.h>
#include <rapidjson/writer.h>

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
#error "km::serialization::json_output_archive requires 64-bit fixed-width integer type, but the target platform doesn't define it."
#endif

namespace km::serialization
{

namespace detail_json_output_archive
{

//! \brief Custom RapidJSON stream class that funnels the output through the km::serialization::stream object.
//! \details Check the RapidJSON documentation for more details about the implemented member functions.
//! This class might follow a different naming convention for its members in order to meet the requirements for RapidJSON streams.
class _rapidjson_stream
{
public:
	using Ch = char;

public:
	_rapidjson_stream(stream& t_stream, json_output_archive& t_archive) :
		m_archive{ t_archive },
		m_stream{ t_stream },
		m_temp_buffer{}
	{
	}

	~_rapidjson_stream()
	{
		// Ensure that the data in the temporary buffer has been sent to the stream.
		flush_internal();
	}

	Ch Peek() const
	{
		// Not used.
		return '\0';
	}

	Ch Take()
	{
		// Not used.
		return '\0';
	}

	std::size_t Tell() const
	{
		// Not used.
		return 0;
	}

	Ch* PutBegin()
	{
		// Not used.
		return nullptr;
	}

	void Put(Ch c)
	{
		m_temp_buffer.emplace_back(c);
	}

	void Flush()
	{
		flush_internal();
	}

	std::size_t PutEnd(Ch*)
	{
		// Not used.
		return 0;
	}

private:
	void flush_internal()
	{
		if (!m_temp_buffer.empty())
		{
			std::size_t const data_size = m_temp_buffer.size();
			std::size_t const data_written = m_stream.write({ reinterpret_cast<std::byte const*>(m_temp_buffer.data()), m_temp_buffer.size() });
			if (data_written < data_size)
			{
				throw runtime_error{
					m_archive,
					"km::serialization::json_output_archive attempted to write %zu bytes of data, but managed to write only %zu.",
					data_size,
					data_written
				};
			}

			m_temp_buffer.clear();
		}
	}

private:
	//! \brief The JSON archive associated to this RapidJSON stream.
	json_output_archive& m_archive;
	//! \brief The serialization stream object where the data will be written.
	stream& m_stream;
	//! \brief An intermediate buffer that stores the data received from the writer before being written into the serialization stream object.
	std::vector<char> m_temp_buffer;
};

//! \brief Parser stack entry.
//! \sa detail_json_input_archive::_stack_entry.
struct _stack_entry
{
	//! \brief The stack entry's JSON value.
	detail_json_archives::rapidjson_value& value;
	//! \brief If true, then the current scope is within an optional.
	//! \details If another optional is serialized within, then a new scope will be created.
	bool is_optional_scope;

	_stack_entry(detail_json_archives::rapidjson_value& t_value) :
		value{ t_value },
		is_optional_scope{ false }
	{
	}
};

}

//! \brief Struct storing the internal state of the JSON output archive.
struct json_output_archive::state
{
	//! \brief The JSON archive owning this state.
	json_output_archive& owner;

	//! \brief The output stream.
	stream& output_stream;

	//! \brief Allocator instance for all the RapidJSON objects.
	rapidjson::CrtAllocator allocator;

	//! \brief The JSON document object that is being built.
	detail_json_archives::rapidjson_document document{ &allocator, detail_json_archives::rapidjson_document_initial_stack_capacity, &allocator };

	//! \brief Scope stack of JSON values.
	std::vector<detail_json_output_archive::_stack_entry> stack;

	//! \brief Output indentation settings.
	//! \details A negative value disables indentation.
	int indent;

	//! \brief Whether or not to use tabs instead of spaces for indentation.
	//! \details It's meaningful only if indent is non-negative.
	bool indent_with_tabs;

	//! \brief Uncaught exceptions count. Used to determine whether exceptions should be rethrown by the destructor.
	int uncaught_exceptions = std::uncaught_exceptions();

	//! \brief Check whether the current scope represents a null value.
	//! \details The archive never outputs null values, so they're used as sentinel for fresh values that needs to be initialized.
	void check_null_scope()
	{
		detail_json_archives::rapidjson_value& value = stack.back().value;
		if (!value.IsNull())
		{
			throw logic_error{ owner, "km::serialization::json_output_archive cannot set more than one value in the same scope." };
		}
	}

	//! \brief Set the current scope's value to be a Number.
	//! \details This function makes the writer output the value as a signed integer.
	//! \param t_value The value to set.
	void set_signed_integer_number(std::int64_t t_value)
	{
		check_null_scope();
		detail_json_archives::rapidjson_value& value = stack.back().value;
		value.SetInt64(t_value);
	}

	//! \brief Set the current scope's value to be a Number.
	//! \details This function makes the writer output the value as an unsigned integer.
	//! \param t_value The value to set.
	void set_unsigned_integer_number(std::uint64_t t_value)
	{
		check_null_scope();
		detail_json_archives::rapidjson_value& value = stack.back().value;
		value.SetUint64(t_value);
	}

	//! \brief Set the current scope's value to be a Number.
	//! \details This function keeps the output as an integer.
	//! This function makes the writer output the value as a floating-point number.
	//! \param t_value The value to set.
	void set_floating_point_number(double t_value)
	{
		check_null_scope();
		detail_json_archives::rapidjson_value& value = stack.back().value;
		value.SetDouble(t_value);
	}

	//! \brief Set the current scope's value to be a Boolean.
	//! \details A Boolean can hold the value true or false.
	//! \param t_value The value to set.
	void set_boolean(bool t_value)
	{
		check_null_scope();
		detail_json_archives::rapidjson_value& value = stack.back().value;
		value.SetBool(t_value);
	}

	//! \brief Set the current scope's value to be a String.
	//! \tparam T The value's char type; conversion will be attempted if appropriate.
	//! \param t_value The value to set.
	template<typename T>
	void set_string(basic_string_view<T const> t_value)
	{
		check_null_scope();
		detail_json_archives::rapidjson_value& value = stack.back().value;
		static unicode::encoding constexpr char_encoding = detail_json_archives::char_type_to_encoding_v<char>;
		static unicode::encoding constexpr encoding = detail_json_archives::char_type_to_encoding_v<T>;
		if constexpr (char_encoding == encoding)
		{
			if (!t_value.is_empty())
			{
				value.SetString(reinterpret_cast<char const*>(t_value.get_data()), t_value.get_size(), document.GetAllocator());
			}
			else
			{
				value.SetString("", 0, document.GetAllocator());
			}
		}
		else
		{
			std::byte const* begin = reinterpret_cast<std::byte const*>(t_value.get_data());
			std::byte const* const end = reinterpret_cast<std::byte const*>(t_value.get_data() + t_value.get_size());
			std::size_t const length = unicode::count_code_units<encoding, char_encoding>(begin, end);
			std::string encoded_string(length, '\0');
			std::byte* encoded_begin = reinterpret_cast<std::byte*>(encoded_string.data());
			std::byte* const encoded_end = reinterpret_cast<std::byte*>(encoded_string.data() + length);
			if (unicode::convert<encoding, char_encoding>(begin, end, encoded_begin, encoded_end))
			{
				value.SetString(encoded_string.data(), encoded_string.size(), document.GetAllocator());
			}
			else
			{
				throw runtime_error{ owner, "km::serialization::json_output_archive failed conversion of string to UTF-8." };
			}
		}
	}

	//! \brief Set the current scope's value to be an Object.
	void set_object()
	{
		check_null_scope();
		detail_json_archives::rapidjson_value& value = stack.back().value;
		value.SetObject();
	}

	//! \brief Set the current scope's value to be an Array.
	void set_array()
	{
		check_null_scope();
		detail_json_archives::rapidjson_value& value = stack.back().value;
		value.SetArray();
	}

	//! \brief Add a new member to the current Object scope.
	//! \param t_key The key to use for the new value.
	void add_object_member_value(char const* t_key)
	{
		detail_json_archives::rapidjson_value& scope = stack.back().value;
		if (scope.HasMember(t_key))
		{
			throw runtime_error{ owner, "km::serialization::json_output_archive cannot add value with duplicate key '%s'.", t_key };
		}

		scope.AddMember(detail_json_archives::rapidjson_value(t_key, document.GetAllocator()), detail_json_archives::rapidjson_value{}, document.GetAllocator());
		detail_json_archives::rapidjson_value& new_scope = scope.MemberBegin()[scope.MemberCount() - 1].value;
		stack.emplace_back(new_scope);
	}

	//! \brief Add a new element to the current Array scope.
	void add_array_element_value()
	{
		detail_json_archives::rapidjson_value& scope = stack.back().value;
		scope.PushBack(detail_json_archives::rapidjson_value{}, document.GetAllocator());
		detail_json_archives::rapidjson_value& new_scope = scope.Begin()[scope.Size() - 1];
		stack.emplace_back(new_scope);
	}

	//! \brief Force the current scope's value to be an object if it's null.
	//! \details This ensures than an empty scope always results in an empty object and not the null value, because null is used for empty optionals.
	void force_object_if_null()
	{
		detail_json_archives::rapidjson_value& scope = stack.back().value;
		if (scope.IsNull())
		{
			scope.SetObject();
		}
	}

	//! \brief Close the value corresponding to the current scope.
	//! \details The parent of this value will become the current scope.
	void close_value()
	{
		stack.pop_back();
	}
};

json_output_archive::json_output_archive(stream& t_output_stream, int t_indent, bool t_indent_with_tabs) :
	archive{ archive_capability::output },
	m_state{}
{
	std::unique_ptr<struct state> state{ new (struct state){ *this, t_output_stream } };
	// The stream must be an input stream.
	if (!state->output_stream.is_output())
	{
		throw logic_error{ *this, "km::serialization::json_output_archive requires an output stream." };
	}

	// The document value is the root scope.
	state->indent = t_indent;
	state->indent_with_tabs = t_indent_with_tabs;
	state->stack.emplace_back(state->document);
	m_state = std::move(state);
}

json_output_archive::~json_output_archive() noexcept(false)
try
{
	if (m_state)
	{
		// Close all the remaining scopes.
		while (!m_state->stack.empty())
		{
			m_state->close_value();
		}

		bool succeeded;
		{
			// Finalize the document and write it in the output stream.
			detail_json_output_archive::_rapidjson_stream stream{ m_state->output_stream, *this };
			if (m_state->indent >= 0)
			{
				// Generate indented output.
				rapidjson::PrettyWriter<detail_json_output_archive::_rapidjson_stream> writer{ stream };
				writer.SetIndent(m_state->indent_with_tabs ? '\t' : ' ', static_cast<unsigned int>(m_state->indent));
				succeeded = m_state->document.Accept(writer);
			}
			else
			{
				// Don't indent the output. Make it as compact as possible.
				rapidjson::Writer<detail_json_output_archive::_rapidjson_stream> writer{ stream };
				succeeded = m_state->document.Accept(writer);
			}
		}

		if (!succeeded)
		{
			throw runtime_error{ *this, "km::serialization::json_output_archive failed to finalize JSON document." };
		}
	}
}
catch (...)
{
	// Ensure that the state object is freed correctly.
	bool const should_rethrow = (m_state->uncaught_exceptions == std::uncaught_exceptions());
	m_state.reset();
	if (should_rethrow)
	{
		throw;
	}
}

bool json_output_archive::process(void* t_object, type_id t_type_id)
{
	if (m_state->stack.empty())
	{
		throw logic_error{ *this, "km::serialization::json_output_archive internal state is corrupted." };
	}

	if (t_type_id == type_id::of<signed int>())
	{
		m_state->set_signed_integer_number(narrow_cast<std::int64_t>(*reinterpret_cast<signed int const*>(t_object), *this));
	}
	else if (t_type_id == type_id::of<signed char>())
	{
		m_state->set_signed_integer_number(narrow_cast<std::int64_t>(*reinterpret_cast<signed char const*>(t_object), *this));
	}
	else if (t_type_id == type_id::of<signed short int>())
	{
		m_state->set_signed_integer_number(narrow_cast<std::int64_t>(*reinterpret_cast<signed short int const*>(t_object), *this));
	}
	else if (t_type_id == type_id::of<signed long int>())
	{
		m_state->set_signed_integer_number(narrow_cast<std::int64_t>(*reinterpret_cast<signed long int const*>(t_object), *this));
	}
	else if (t_type_id == type_id::of<signed long long int>())
	{
		m_state->set_signed_integer_number(narrow_cast<std::int64_t>(*reinterpret_cast<signed long long int const*>(t_object), *this));
	}
	else if (t_type_id == type_id::of<unsigned int>())
	{
		m_state->set_unsigned_integer_number(narrow_cast<std::uint64_t>(*reinterpret_cast<unsigned int const*>(t_object), *this));
	}
	else if (t_type_id == type_id::of<unsigned char>())
	{
		m_state->set_unsigned_integer_number(narrow_cast<std::uint64_t>(*reinterpret_cast<unsigned char const*>(t_object), *this));
	}
	else if (t_type_id == type_id::of<unsigned short int>())
	{
		m_state->set_unsigned_integer_number(narrow_cast<std::uint64_t>(*reinterpret_cast<unsigned short int const*>(t_object), *this));
	}
	else if (t_type_id == type_id::of<unsigned long int>())
	{
		m_state->set_unsigned_integer_number(narrow_cast<std::uint64_t>(*reinterpret_cast<unsigned long int const*>(t_object), *this));
	}
	else if (t_type_id == type_id::of<unsigned long long int>())
	{
		m_state->set_unsigned_integer_number(narrow_cast<std::uint64_t>(*reinterpret_cast<unsigned long long int const*>(t_object), *this));
	}
	else if (t_type_id == type_id::of<float>())
	{
		// For floating points it's acceptable to lose precision.
		m_state->set_floating_point_number(static_cast<double>(*reinterpret_cast<float const*>(t_object)));
	}
	else if (t_type_id == type_id::of<double>())
	{
		m_state->set_floating_point_number(*reinterpret_cast<double const*>(t_object));
	}
	else if (t_type_id == type_id::of<long double>())
	{
		m_state->set_floating_point_number(static_cast<double>(*reinterpret_cast<long double const*>(t_object)));
	}
	else if (t_type_id == type_id::of<bool>())
	{
		m_state->set_boolean(*reinterpret_cast<bool const*>(t_object));
	}
	else if (t_type_id == type_id::of<char>())
	{
		m_state->set_unsigned_integer_number(narrow_cast<std::uint64_t>(*reinterpret_cast<char const*>(t_object), *this));
	}
	else if (t_type_id == type_id::of<wchar_t>())
	{
		m_state->set_unsigned_integer_number(narrow_cast<std::uint64_t>(*reinterpret_cast<wchar_t const*>(t_object), *this));
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<char8_t>())
	{
		m_state->set_unsigned_integer_number(narrow_cast<std::uint64_t>(*reinterpret_cast<char8_t const*>(t_object), *this));
	}
#endif
	else if (t_type_id == type_id::of<char16_t>())
	{
		m_state->set_unsigned_integer_number(narrow_cast<std::uint64_t>(*reinterpret_cast<char16_t const*>(t_object), *this));
	}
	else if (t_type_id == type_id::of<char32_t>())
	{
		m_state->set_unsigned_integer_number(narrow_cast<std::uint64_t>(*reinterpret_cast<char32_t const*>(t_object), *this));
	}
	else if (t_type_id == type_id::of<std::byte>())
	{
		m_state->set_unsigned_integer_number(narrow_cast<std::uint64_t>(static_cast<unsigned char>(*reinterpret_cast<std::byte const*>(t_object)), *this));
	}
	else if (t_type_id == type_id::of<string>())
	{
		auto const& string_object = *reinterpret_cast<string const*>(t_object);
		m_state->set_string(const_string_view{ string_object.get_data(), string_object.get_length() });
	}
	else if (t_type_id == type_id::of<wstring>())
	{
		auto const& string_object = *reinterpret_cast<wstring const*>(t_object);
		m_state->set_string(const_wstring_view{ string_object.get_data(), string_object.get_length() });
	}
#if KM_HAS_CHAR8
	else if (t_type_id == type_id::of<u8string>())
	{
		auto const& string_object = *reinterpret_cast<u8string const*>(t_object);
		m_state->set_string(const_u8string_view{ string.get_data(), string.get_length() });
	}
#endif
	else if (t_type_id == type_id::of<u16string>())
	{
		auto const& string_object = *reinterpret_cast<u16string const*>(t_object);
		m_state->set_string(const_u16string_view{ string_object.get_data(), string_object.get_length() });
	}
	else if (t_type_id == type_id::of<u32string>())
	{
		auto const& string_object = *reinterpret_cast<u32string const*>(t_object);
		m_state->set_string(const_u32string_view{ string_object.get_data(), string_object.get_length() });
	}
	else if (t_type_id == type_id::of<container>())
	{
		auto& container_object = *reinterpret_cast<container*>(t_object);
		m_state->set_array();
		std::size_t const container_size = container_object.get_size();
		detail_json_archives::container_element_frame current_element_frame{ *this };
		for (std::size_t i = 0; i < container_size; ++i)
		{
			current_element_frame.set_index(i);
			m_state->add_array_element_value();
			container_object.serialize_next_element(*this);
			m_state->force_object_if_null();
			m_state->close_value();
		}
	}
	else if (t_type_id == type_id::of<blob>())
	{
		auto& blob_object = *reinterpret_cast<blob const*>(t_object);
		span<std::byte const> const blob_span{ blob_object.get_const_data(), blob_object.get_size() };

		std::size_t const encoded_length = base64_encoded_length(blob_span);

		std::string base64_data;
		base64_data.resize(detail_json_archives::base64_prefix.get_length() + encoded_length);
		std::memcpy(base64_data.data(), detail_json_archives::base64_prefix.get_data(), detail_json_archives::base64_prefix.get_length());

		if (!to_base64(blob_span, { base64_data.data() + detail_json_archives::base64_prefix.get_length(), base64_data.length() - detail_json_archives::base64_prefix.get_length() }))
		{
			throw runtime_error{ *this, "km::serialization::json_output_archive failed base64 encoding of data." };
		}

		m_state->set_string(to_const_string_view(base64_data));
	}
	else if (t_type_id == type_id::of<bit_set>())
	{
		auto& bit_set_object = *reinterpret_cast<bit_set*>(t_object);

		std::size_t const bit_string_length = bit_set_object.get_size();

		std::string bit_string_data;
		bit_string_data.resize(detail_json_archives::bit_string_prefix.get_length() + bit_string_length);
		std::memcpy(bit_string_data.data(), detail_json_archives::bit_string_prefix.get_data(), detail_json_archives::bit_string_prefix.get_length());

		string_view const bit_string_data_view{ bit_string_data.data() + detail_json_archives::bit_string_prefix.get_length(), bit_string_length };
		for (std::size_t i = 0; i < bit_string_length; ++i)
		{
			bit_string_data_view[i] = bit_set_object.get_next_bit() ? '1' : '0';
		}

		m_state->set_string(to_const_string_view(bit_string_data));
	}
	else if (t_type_id == type_id::of<optional>())
	{
		auto& optional_object = *reinterpret_cast<optional*>(t_object);

		bool const create_new_scope = m_state->stack.back().is_optional_scope;
		if (create_new_scope)
		{
			m_state->set_object();
			m_state->add_object_member_value(detail_json_archives::optional_value_member_name);
		}
		m_state->stack.back().is_optional_scope = true;

		if (optional_object.has_value())
		{
			// Valid optional.
			optional_object.serialize_value(*this);
			m_state->force_object_if_null();
		}

		m_state->stack.back().is_optional_scope = false;
		if (create_new_scope)
		{
			m_state->close_value();
		}
	}
	else
	{
		// Value not handled.
		return false;
	}

	// Value handled.
	return true;
}

void json_output_archive::enter_section(char const* t_name)
{
	if ((m_state == nullptr) || (m_state->stack.empty()))
	{
		throw logic_error{ *this, "km::serialization::json_output_archive internal stack is corrupted." };
	}

	// The enclosing section is a JSON object.
	detail_json_archives::rapidjson_value& scope = m_state->stack.back().value;
	if (!scope.IsObject())
	{
		// This might be the first sub-section in the current scope.
		m_state->set_object();
	}

	// Create a new scope.
	m_state->add_object_member_value(t_name);
}

void json_output_archive::exit_section()
{
	if ((m_state == nullptr) || (m_state->stack.empty()))
	{
		throw logic_error{ *this, "km::serialization::json_output_archive internal stack is corrupted." };
	}

	// Close the current scope.
	m_state->force_object_if_null();
	m_state->close_value();
}

}
