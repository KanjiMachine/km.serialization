//!
//! @file   JsonInputArchive.cc
//! @author KanjiMachine
//! @brief  Input archive based on the JSON standard.
//!

#include "JsonInputArchive.h"

// KM.Common
#include <KM/FormatString.h>
#include <KM/Platform.h>
#include <KM/Span.h>

// KM.Serialization
#include <KM/Serialization/Error.h>
#include <KM/Serialization/Interfaces/Container.h>
#include <KM/Serialization/Interfaces/String.h>

// RapidJSON
#include <rapidjson/document.h>

// C++
#include <codecvt>
#include <functional>
#include <vector>

namespace km::serialization
{
namespace detail_JsonInputArchive
{
//! @brief Custom RapidJSON stream class that reads from the km::serialization::IStream object via memory mapped I/O.
//! Check the RapidJSON documentation for more details about the implemented member functions.
class MapStream
{
public:
	using Ch = char;

	MapStream(IStream& t_stream) :
		m_stream{ t_stream },
		m_cursor{},
		m_data{}
	{
		Span<std::byte const> streamSpan = m_stream.MapReadOnly(0, std::numeric_limits<std::size_t>::max());
		m_data = { reinterpret_cast<char const*>(streamSpan.GetData()), streamSpan.GetSize() };
	}

	~MapStream()
	{
		m_stream.Unmap({ reinterpret_cast<std::byte const*>(m_data.GetData()), m_data.GetSize() });
	}

	Ch Peek() const
	{
		if (m_cursor < m_data.GetSize())
		{
			return m_data[m_cursor];
		}

		// End of data.
		return '\0';
	}

	Ch Take()
	{
		if (m_cursor < m_data.GetSize())
		{
			return m_data[m_cursor++];
		}

		// End of data.
		return '\0';
	}

	std::size_t Tell() const
	{
		return m_cursor;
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
	IStream& m_stream;
	std::size_t m_cursor;
	Span<char const> m_data;
};

//! @brief Custom RapidJSON stream class that reads from the km::serialization::IStream object via Read().
//! Check the RapidJSON documentation for more details about the implemented member functions.
class Stream
{
public:
	using Ch = char;

	Stream(IStream& t_stream) :
		m_stream{ t_stream },
		m_peekByte{},
		m_hasPeekByte{ false }
	{
	}

	Ch Peek() const
	{
		// IStream doesn't have peek functionality. Read a byte and cache it.
		if (!m_hasPeekByte)
		{
			if (m_stream.Read({ reinterpret_cast<std::byte*>(&m_peekByte), 1 }) != 1)
			{
				// End of stream.
				return '\0';
			}

			m_hasPeekByte = true;
		}

		return m_peekByte;
	}

	Ch Take()
	{
		if (m_hasPeekByte)
		{
			// Return the byte we peeked previously.
			m_hasPeekByte = false;
			return m_peekByte;
		}

		char data;
		if (m_stream.Read({ reinterpret_cast<std::byte*>(&data), 1 }) != 1)
		{
			// End of stream.
			return '\0';
		}

		return data;
	}

	std::size_t Tell() const
	{
		return m_stream.Tell();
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
	IStream& m_stream;
	mutable char m_peekByte;
	mutable bool m_hasPeekByte;
};
}

struct JsonInputArchive::State
{
	struct StackEntry
	{
		rapidjson::Value const& value;
		rapidjson::Value::ConstMemberIterator nextObjectMember;

		StackEntry(rapidjson::Value const& t_value) :
			value{ t_value },
			nextObjectMember{}
		{
			if (t_value.IsObject())
			{
				nextObjectMember = t_value.MemberBegin();
			}
		}
	};

	rapidjson::Document document;
	std::vector<StackEntry> stack;

	std::int64_t ParseSignedIntegerNumber()
	{
		auto& scope = stack.back();
		if (!scope.value.IsInt64())
		{
			throw LogicError{ "km::serialization::JsonInputArchive expected a Number, but it found something else." };
		}

		return scope.value.GetInt64();
	}

	std::uint64_t ParseUnsignedIntegerNumber()
	{
		auto& scope = stack.back();
		if (!scope.value.IsUint64())
		{
			throw LogicError{ "km::serialization::JsonInputArchive expected a Number, but it found something else." };
		}

		return scope.value.GetUint64();
	}

	double ParseFloatingPointNumber()
	{
		auto& scope = stack.back();
		if (!scope.value.IsDouble())
		{
			throw LogicError{ "km::serialization::JsonInputArchive expected a Number, but it found something else." };
		}

		return scope.value.GetDouble();
	}

	bool ParseBoolean()
	{
		auto& scope = stack.back();
		if (!scope.value.IsBool())
		{
			throw LogicError{ "km::serialization::JsonInputArchive expected a Boolean, but it found something else." };
		}

		return scope.value.GetBool();
	}

	template<typename TChar>
	std::basic_string<TChar> ParseString()
	{
		auto& scope = stack.back();
		if (!scope.value.IsString())
		{
			throw LogicError{ "km::serialization::JsonInputArchive expected a String, but it found something else." };
		}

		if constexpr (std::is_same_v<TChar, char>)
		{
			// No conversion required.
			return { scope.value.GetString(), scope.value.GetString() + scope.value.GetStringLength() };
		}
		else
		{
			// Convert from UTF-8.
			try
			{
				std::wstring_convert<std::codecvt_utf8<TChar>, TChar> converter;
				return converter.from_bytes(scope.value.GetString(), scope.value.GetString() + scope.value.GetStringLength());
			}
			catch (std::range_error const&)
			{
				throw RuntimeError{ "km::serialization::JsonInputArchive failed conversion of string from UTF-8." };
			}
		}
	}

	std::size_t ParseArraySize()
	{
		auto& scope = stack.back();
		if (!scope.value.IsArray())
		{
			throw LogicError{ "km::serialization::JsonInputArchive expected an Array, but it found something else." };
		}

		return scope.value.Size();
	}

	void OpenObjectMemberValue(char const* t_szKey)
	{
		auto& scope = stack.back();
		if (!scope.value.IsObject())
		{
			throw LogicError{ formatString("km::serialization::JsonInputArchive couldn't find member '%s' in the current scope because it's not an object.", t_szKey) };
		}

		// Try with the next member; otherwise, search for it from the beginning (linear).
		if ((scope.nextObjectMember == scope.value.MemberEnd()) || (scope.nextObjectMember->name != t_szKey))
		{
			scope.nextObjectMember = scope.value.FindMember(t_szKey);
			if (scope.nextObjectMember == scope.value.MemberEnd())
			{
				throw LogicError{ formatString("km::serialization::JsonInputArchive couldn't find member '%s' in current scope because it doesn't contain such key.", t_szKey) };
			}
		}

		// Push the value as the current scope.
		stack.push_back(scope.nextObjectMember->value);

		// Prepare the iterator for the next element.
		++scope.nextObjectMember;
	}

	void OpenArrayElementValue(std::size_t t_index)
	{
		auto& scope = stack.back();
		if (!scope.value.IsArray())
		{
			throw LogicError{ "km::serialization::JsonInputArchive cannot access element of Array because the current value is not an Array." };
		}

		if (scope.value.Size() <= t_index)
		{
			throw LogicError{ "km::serialization::JsonInputArchive cannot access element of Array because the index is out of bounds." };
		}

		stack.push_back(scope.value.Begin()[t_index]);
	}

	void CloseValue()
	{
		stack.pop_back();
	}
};

JsonInputArchive::JsonInputArchive(IStream& t_inputStream) :
	IArchive{ ECapability::Input },
	m_pState{}
{
	std::unique_ptr<State> pState{ new State{} };

	// The stream must be an input stream.
	if (!t_inputStream.IsInput())
	{
		throw LogicError{ "km::serialization::JsonInputArchive requires an input stream." };
	}

	// We need to feed the entire JSON string to the parser.
	if (t_inputStream.IsMappable())
	{
		// Map the entire stream into memory and read it.
		detail_JsonInputArchive::MapStream stream{ t_inputStream };
		pState->document.ParseStream(stream);
	}
	else
	{
		detail_JsonInputArchive::Stream stream{ t_inputStream };
		pState->document.ParseStream(stream);
	}

	// The document value is the root scope.
	pState->stack.push_back(pState->document);
	m_pState = std::move(pState);
}

JsonInputArchive::JsonInputArchive(JsonInputArchive&&) noexcept = default;

JsonInputArchive::~JsonInputArchive() = default;

bool JsonInputArchive::Process(void* t_pObject, TypeId t_typeId)
{
	if ((m_pState == nullptr) || m_pState->stack.empty())
	{
		throw LogicError{ "km::serialization::JsonInputArchive internal state is corrupted." };
	}

	if (t_typeId == TypeId::Of<signed int>())
	{
		*reinterpret_cast<signed int*>(t_pObject) = static_cast<signed int>(m_pState->ParseSignedIntegerNumber());
	}
	else if (t_typeId == TypeId::Of<signed char>())
	{
		*reinterpret_cast<signed char*>(t_pObject) = static_cast<signed char>(m_pState->ParseSignedIntegerNumber());
	}
	else if (t_typeId == TypeId::Of<signed short int>())
	{
		*reinterpret_cast<signed short int*>(t_pObject) = static_cast<signed short int>(m_pState->ParseSignedIntegerNumber());
	}
	else if (t_typeId == TypeId::Of<signed long int>())
	{
		*reinterpret_cast<signed long int*>(t_pObject) = static_cast<signed long int>(m_pState->ParseSignedIntegerNumber());
	}
	else if (t_typeId == TypeId::Of<signed long long int>())
	{
		*reinterpret_cast<signed long long int*>(t_pObject) = static_cast<signed long long int>(m_pState->ParseSignedIntegerNumber());
	}
	else if (t_typeId == TypeId::Of<unsigned int>())
	{
		*reinterpret_cast<unsigned int*>(t_pObject) = static_cast<unsigned int>(m_pState->ParseUnsignedIntegerNumber());
	}
	else if (t_typeId == TypeId::Of<unsigned char>())
	{
		*reinterpret_cast<unsigned char*>(t_pObject) = static_cast<unsigned char>(m_pState->ParseUnsignedIntegerNumber());
	}
	else if (t_typeId == TypeId::Of<unsigned short int>())
	{
		*reinterpret_cast<unsigned short int*>(t_pObject) = static_cast<unsigned short int>(m_pState->ParseUnsignedIntegerNumber());
	}
	else if (t_typeId == TypeId::Of<unsigned long int>())
	{
		*reinterpret_cast<unsigned long int*>(t_pObject) = static_cast<unsigned long int>(m_pState->ParseUnsignedIntegerNumber());
	}
	else if (t_typeId == TypeId::Of<unsigned long long int>())
	{
		*reinterpret_cast<unsigned long long int*>(t_pObject) = static_cast<unsigned long long int>(m_pState->ParseUnsignedIntegerNumber());
	}
	else if (t_typeId == TypeId::Of<float>())
	{
		*reinterpret_cast<float*>(t_pObject) = static_cast<float>(m_pState->ParseFloatingPointNumber());
	}
	else if (t_typeId == TypeId::Of<double>())
	{
		*reinterpret_cast<double*>(t_pObject) = m_pState->ParseFloatingPointNumber();
	}
	else if (t_typeId == TypeId::Of<long double>())
	{
		*reinterpret_cast<long double*>(t_pObject) = static_cast<long double>(m_pState->ParseFloatingPointNumber());
	}
	else if (t_typeId == TypeId::Of<bool>())
	{
		*reinterpret_cast<bool*>(t_pObject) = m_pState->ParseBoolean();
	}
	else if (t_typeId == TypeId::Of<char>())
	{
		std::string const string = m_pState->ParseString<char>();
		if (string.size() != 1)
		{
			throw RuntimeError{ "km::serialization::JsonInputArchive failed to parse value because the found String doesn't contain a single char." };
		}

		*reinterpret_cast<char*>(t_pObject) = string[0];
	}
	else if (t_typeId == TypeId::Of<wchar_t>())
	{
		std::wstring const string = m_pState->ParseString<wchar_t>();
		if (string.size() != 1)
		{
			throw RuntimeError{ "km::serialization::JsonInputArchive failed to parse value because the found String doesn't contain a single char." };
		}

		*reinterpret_cast<wchar_t*>(t_pObject) = string[0];
	}
#if KM_HAS_CHAR8
	else if (t_typeId == TypeId::Of<char8_t>())
	{
		std::u8string const string = m_pState->ParseString<char8_t>();
		if (string.size() != 1)
		{
			throw RuntimeError{ "km::serialization::JsonInputArchive failed to parse value because the found String doesn't contain a single char." };
		}

		*reinterpret_cast<char8_t*>(t_pObject) = string[0];
	}
#endif
	else if (t_typeId == TypeId::Of<char16_t>())
	{
		std::u16string const string = m_pState->ParseString<char16_t>();
		if (string.size() != 1)
		{
			throw RuntimeError{ "km::serialization::JsonInputArchive failed to parse value because the found String doesn't contain a single char." };
		}

		*reinterpret_cast<char16_t*>(t_pObject) = string[0];
	}
	else if (t_typeId == TypeId::Of<char32_t>())
	{
		std::u32string const string = m_pState->ParseString<char32_t>();
		if (string.size() != 1)
		{
			throw RuntimeError{ "km::serialization::JsonInputArchive failed to parse value because the found String doesn't contain a single char." };
		}

		*reinterpret_cast<char32_t*>(t_pObject) = string[0];
	}
	else if (t_typeId == TypeId::Of<std::byte>())
	{
		*reinterpret_cast<std::byte*>(t_pObject) = static_cast<std::byte>(m_pState->ParseUnsignedIntegerNumber());
	}
	else if (t_typeId == TypeId::Of<IString>())
	{
		auto& string = *reinterpret_cast<IString*>(t_pObject);
		std::basic_string<IString::Char> const inputString = m_pState->ParseString<IString::Char>();
		if (string.IncludeSize())
		{
			string.Resize(inputString.size());
		}
		::memcpy(string.GetData(), inputString.data(), std::min(string.GetSize(), inputString.size()));
	}
	else if (t_typeId == TypeId::Of<IWString>())
	{
		auto& string = *reinterpret_cast<IWString*>(t_pObject);
		std::basic_string<IWString::Char> const inputString = m_pState->ParseString<IWString::Char>();
		if (string.IncludeSize())
		{
			string.Resize(inputString.size());
		}
		::memcpy(string.GetData(), inputString.data(), std::min(string.GetSize(), inputString.size()));
	}
#if KM_HAS_CHAR8
	else if (t_typeId == TypeId::Of<IU8String>())
	{
		auto& string = *reinterpret_cast<IU8String*>(t_pObject);
		std::basic_string<IU8String::Char> const inputString = m_pState->ParseString<IU8String::Char>();
		if (string.IncludeSize())
		{
			string.Resize(inputString.size());
		}
		::memcpy(string.GetData(), inputString.data(), std::min(string.GetSize(), inputString.size()));
	}
#endif
	else if (t_typeId == TypeId::Of<IU16String>())
	{
		auto& string = *reinterpret_cast<IU16String*>(t_pObject);
		std::basic_string<IU16String::Char> const inputString = m_pState->ParseString<IU16String::Char>();
		if (string.IncludeSize())
		{
			string.Resize(inputString.size());
		}
		::memcpy(string.GetData(), inputString.data(), std::min(string.GetSize(), inputString.size()));
	}
	else if (t_typeId == TypeId::Of<IU32String>())
	{
		auto& string = *reinterpret_cast<IU32String*>(t_pObject);
		std::basic_string<IU32String::Char> const inputString = m_pState->ParseString<IU32String::Char>();
		if (string.IncludeSize())
		{
			string.Resize(inputString.size());
		}
		::memcpy(string.GetData(), inputString.data(), std::min(string.GetSize(), inputString.size()));
	}
	else if (t_typeId == TypeId::Of<IContainer>())
	{
		auto& container = *reinterpret_cast<IContainer*>(t_pObject);
		if (container.IncludeSize())
		{
			container.Resize(m_pState->ParseArraySize());
		}

		std::size_t const size = container.GetSize();
		for (std::size_t i = 0; i < size; ++i)
		{
			m_pState->OpenArrayElementValue(i);
			container.SerializeNextElement(*this);
			m_pState->CloseValue();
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

void JsonInputArchive::EnterSection(char const* t_szName)
{
	if ((m_pState == nullptr) || m_pState->stack.empty())
	{
		throw LogicError{ "km::serialization::JsonInputArchive internal state is corrupted." };
	}

	m_pState->OpenObjectMemberValue(t_szName);
}

void JsonInputArchive::ExitSection()
{
	if ((m_pState == nullptr) || m_pState->stack.empty())
	{
		throw LogicError{ "km::serialization::JsonInputArchive internal state is corrupted." };
	}

	m_pState->CloseValue();
}
}
