//!
//! @file   archives/json_output_archive.cc
//! @author KanjiMachine
//! @brief  Output archive based on the JSON standard.
//!

#include "archives/json_output_archive.h"

#include "common.h"

// KM.Common
#include <KM/Base64.h>
#include <KM/FormatString.h>
#include <KM/Platform.h>
#include <KM/Span.h>

// KM.Serialization
#include <km/serialization/error.h>
#include <km/serialization/interfaces/blob.h>
#include <km/serialization/interfaces/container.h>
#include <km/serialization/interfaces/string.h>

// RapidJSON
#include <rapidjson/document.h>
#include <rapidjson/prettywriter.h>
#include <rapidjson/writer.h>

// C++
#include <codecvt>
#include <functional>
#include <vector>

namespace km::serialization
{
namespace detail_JsonOutputArchive
{
//! @brief Custom RapidJSON stream class that funnels the output through the km::serialization::IStream object.
//! Check the RapidJSON documentation for more details about the implemented member functions.
class Stream
{
public:
	using Ch = char;

	Stream(IStream& t_stream) :
		m_stream{ t_stream },
		m_tempBuffer{}
	{
	}

	~Stream()
	{
		// Ensure that the stream is flushed, even if Flush() is not called explicitly at the end.
		FlushInternal();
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
		m_tempBuffer.emplace_back(c);
	}

	void Flush()
	{
		FlushInternal();
	}

	std::size_t PutEnd(Ch*)
	{
		// Not used.
		return 0;
	}

private:
	void FlushInternal()
	{
		if (!m_tempBuffer.empty())
		{
			m_stream.Write({ reinterpret_cast<std::byte const*>(m_tempBuffer.data()), m_tempBuffer.size() });
			m_tempBuffer.clear();
		}
	}

private:
	//! @brief The serialization stream object where the data will be written.
	IStream& m_stream;
	//! @brief An intermediate buffer that stores the data received from the writer before being written into the serialization stream object.
	std::vector<char> m_tempBuffer;
};
}

//! @brief Struct storing the internal state of the JSON output archive.
struct JsonOutputArchive::State
{
	//! @brief The output stream.
	IStream& outputStream;

	//! @brief The JSON document object that is being built.
	rapidjson::Document document;

	//! @brief Scope stack of JSON values.
	std::vector<std::reference_wrapper<rapidjson::Value>> stack;

	//! @brief Output indentation settings.
	//! A negative value disables indentation.
	int indent;

	//! @brief Whether or not to use tabs instead of spaces for indentation.
	//! It's meaningful only if indent is non-negative.
	bool indentWithTabs;

	//! @brief Uncaught exceptions count. Used to determine whether exceptions should be rethrown by the destructor.
	int uncaughtExceptions = std::uncaught_exceptions();

	//! @brief Check whether the current scope represents a null value.
	//! The archive never outputs null values, so they're used as sentinel for fresh values that needs to be initialized.
	void CheckNullScope()
	{
		rapidjson::Value& value = stack.back();
		if (!value.IsNull())
		{
			throw LogicError{ "km::serialization::JsonOutputArchive cannot set more than one value in the same scope." };
		}
	}

	//! @brief Set the current scope's value to be a Number.
	//! This function makes the writer output the value as a signed integer.
	//! @param t_value The value to set.
	void SetSignedIntegerNumber(std::int64_t t_value)
	{
		CheckNullScope();
		rapidjson::Value& value = stack.back();
		value.SetInt64(t_value);
	}

	//! @brief Set the current scope's value to be a Number.
	//! This function makes the writer output the value as an unsigned integer.
	//! @param t_value The value to set.
	void SetUnsignedIntegerNumber(std::uint64_t t_value)
	{
		CheckNullScope();
		rapidjson::Value& value = stack.back();
		value.SetUint64(t_value);
	}

	//! @brief Set the current scope's value to be a Number.
	//! This function keeps the output as an integer.
	//! This function makes the writer output the value as a floating-point number.
	//! @param t_value The value to set.
	void SetFloatingPointNumber(double t_value)
	{
		CheckNullScope();
		rapidjson::Value& value = stack.back();
		value.SetDouble(t_value);
	}

	//! @brief Set the current scope's value to be a Boolean.
	//! A Boolean can hold the value true or false.
	//! @param t_value The value to set.
	void SetBoolean(bool t_value)
	{
		CheckNullScope();
		rapidjson::Value& value = stack.back();
		value.SetBool(t_value);
	}

	//! @brief Set the current scope's value to be a String.
	//! @tparam TChar The value's char type; conversion will be attempted if appropriate.
	//! @param t_value The value to set.
	template<typename TChar>
	void SetString(km::BasicStringView<TChar const> t_value)
	{
		CheckNullScope();
		rapidjson::Value& value = stack.back();
		if constexpr (std::is_same_v<char, TChar>)
		{
			// No conversion required.
			// Value::SetString() requires a non-null string as parameter, but StringView::GetData() returns nullptr if it's empty.
			if (t_value.IsEmpty())
			{
				value.SetString("", 0, document.GetAllocator());
			}
			else
			{
				value.SetString(t_value.GetData(), t_value.GetSize(), document.GetAllocator());
			}
		}
		else
		{
			// Convert to UTF-8.
			std::string result;
			try
			{
				std::wstring_convert<std::codecvt_utf8<TChar>, TChar> converter;
				result = converter.to_bytes(t_value.GetData(), t_value.GetData() + t_value.GetSize());
			}
			catch (std::range_error const&)
			{
				throw RuntimeError{ "km::serialization::JsonOutputArchive failed conversion of string to UTF-8." };
			}
			value.SetString(result.c_str(), result.size(), document.GetAllocator());
		}
	}

	//! @brief Set the current scope's value to be an Object.
	void SetObject()
	{
		CheckNullScope();
		rapidjson::Value& value = stack.back();
		value.SetObject();
	}

	//! @brief Set the current scope's value to be an Array.
	void SetArray()
	{
		CheckNullScope();
		rapidjson::Value& value = stack.back();
		value.SetArray();
	}

	//! @brief Add a new member to the current Object scope.
	//! @param t_szKey The key to use for the new value.
	void AddObjectMemberValue(char const* t_szKey)
	{
		rapidjson::Value& scope = stack.back();
		if (scope.HasMember(t_szKey))
		{
			throw RuntimeError{ formatString("km::serialization::JsonOutputArchive cannot add value with duplicate key '%s'.", t_szKey) };
		}

		scope.AddMember(rapidjson::Value(t_szKey, document.GetAllocator()).Move(), rapidjson::Value{}, document.GetAllocator());
		rapidjson::Value& newScope = scope.MemberBegin()[scope.MemberCount() - 1].value;
		stack.push_back(std::ref(newScope));
	}

	//! @brief Add a new element to the current Array scope.
	void AddArrayElementValue()
	{
		rapidjson::Value& scope = stack.back();
		scope.PushBack(rapidjson::Value{}, document.GetAllocator());
		rapidjson::Value& newScope = scope.Begin()[scope.Size() - 1];
		stack.push_back(std::ref(newScope));
	}

	//! @brief Close the value corresponding to the current scope.
	//! If the current scope contains a Null value, then it's an empty scope and it will be forced to Object.
	//! The parent of this value will become the current scope.
	void CloseValue()
	{
		rapidjson::Value& scope = stack.back();
		if (scope.IsNull())
		{
			scope.SetObject();
		}

		stack.pop_back();
	}
};

JsonOutputArchive::JsonOutputArchive(IStream& t_outputStream, int t_indent, bool t_indentWithTabs) :
	IArchive{ ECapability::Output },
	m_pState{}
{
	std::unique_ptr<State> pState{ new State{ t_outputStream } };
	// The stream must be an input stream.
	if (!pState->outputStream.IsOutput())
	{
		throw LogicError{ "km::serialization::JsonOutputArchive requires an output stream." };
	}

	// The document value is the root scope.
	pState->indent = t_indent;
	pState->indentWithTabs = t_indentWithTabs;
	pState->stack.push_back(std::ref<rapidjson::Value>(pState->document));
	m_pState = std::move(pState);
}

JsonOutputArchive::JsonOutputArchive(JsonOutputArchive&&) noexcept = default;

JsonOutputArchive::~JsonOutputArchive() noexcept(false)
try
{
	if (m_pState)
	{
		// Close all the remaining scopes.
		while (!m_pState->stack.empty())
		{
			m_pState->CloseValue();
		}

		bool isSuccessful;
		{
			// Finalize the document and write it in the output stream.
			detail_JsonOutputArchive::Stream stream{ m_pState->outputStream };
			if (m_pState->indent >= 0)
			{
				// Generate indented output.
				rapidjson::PrettyWriter<detail_JsonOutputArchive::Stream> writer{ stream };
				writer.SetIndent(m_pState->indentWithTabs ? '\t' : ' ', static_cast<unsigned int>(m_pState->indent));
				isSuccessful = m_pState->document.Accept(writer);
			}
			else
			{
				// Don't indent the output. Make it as compact as possible.
				rapidjson::Writer<detail_JsonOutputArchive::Stream> writer{ stream };
				isSuccessful = m_pState->document.Accept(writer);
			}
		}

		if (!isSuccessful)
		{
			throw RuntimeError{ "km::serialization::JsonOutputArchive failed to finalize JSON document." };
		}
	}
}
catch (...)
{
	// Ensure that the state object is freed correctly.
	bool const shouldRethrow = (m_pState->uncaughtExceptions == std::uncaught_exceptions());
	m_pState.reset();
	if (shouldRethrow)
	{
		throw;
	}
}

bool JsonOutputArchive::Process(void* t_pObject, TypeId t_typeId)
{
	if ((m_pState == nullptr) || (m_pState->stack.empty()))
	{
		throw LogicError{ "km::serialization::JsonOutputArchive internal stack is corrupted." };
	}

	if (t_typeId == TypeId::Of<signed int>())
	{
		m_pState->SetSignedIntegerNumber(static_cast<std::int64_t>(*reinterpret_cast<signed int const*>(t_pObject)));
	}
	else if (t_typeId == TypeId::Of<signed char>())
	{
		m_pState->SetSignedIntegerNumber(static_cast<std::int64_t>(*reinterpret_cast<signed char const*>(t_pObject)));
	}
	else if (t_typeId == TypeId::Of<signed short int>())
	{
		m_pState->SetSignedIntegerNumber(static_cast<std::int64_t>(*reinterpret_cast<signed short int const*>(t_pObject)));
	}
	else if (t_typeId == TypeId::Of<signed long int>())
	{
		m_pState->SetSignedIntegerNumber(static_cast<std::int64_t>(*reinterpret_cast<signed long int const*>(t_pObject)));
	}
	else if (t_typeId == TypeId::Of<signed long long int>())
	{
		m_pState->SetSignedIntegerNumber(static_cast<std::int64_t>(*reinterpret_cast<signed long long int const*>(t_pObject)));
	}
	else if (t_typeId == TypeId::Of<unsigned int>())
	{
		m_pState->SetUnsignedIntegerNumber(static_cast<std::uint64_t>(*reinterpret_cast<unsigned int const*>(t_pObject)));
	}
	else if (t_typeId == TypeId::Of<unsigned char>())
	{
		m_pState->SetUnsignedIntegerNumber(static_cast<std::uint64_t>(*reinterpret_cast<unsigned char const*>(t_pObject)));
	}
	else if (t_typeId == TypeId::Of<unsigned short int>())
	{
		m_pState->SetUnsignedIntegerNumber(static_cast<std::uint64_t>(*reinterpret_cast<unsigned short int const*>(t_pObject)));
	}
	else if (t_typeId == TypeId::Of<unsigned long int>())
	{
		m_pState->SetUnsignedIntegerNumber(static_cast<std::uint64_t>(*reinterpret_cast<unsigned long int const*>(t_pObject)));
	}
	else if (t_typeId == TypeId::Of<unsigned long long int>())
	{
		m_pState->SetUnsignedIntegerNumber(static_cast<std::uint64_t>(*reinterpret_cast<unsigned long long int const*>(t_pObject)));
	}
	else if (t_typeId == TypeId::Of<float>())
	{
		m_pState->SetFloatingPointNumber(static_cast<double>(*reinterpret_cast<float const*>(t_pObject)));
	}
	else if (t_typeId == TypeId::Of<double>())
	{
		m_pState->SetFloatingPointNumber(*reinterpret_cast<double const*>(t_pObject));
	}
	else if (t_typeId == TypeId::Of<long double>())
	{
		m_pState->SetFloatingPointNumber(static_cast<double>(*reinterpret_cast<long double const*>(t_pObject)));
	}
	else if (t_typeId == TypeId::Of<bool>())
	{
		m_pState->SetBoolean(*reinterpret_cast<bool const*>(t_pObject));
	}
	else if (t_typeId == TypeId::Of<char>())
	{
		m_pState->SetString(ConstStringView{ reinterpret_cast<char const*>(t_pObject), 1 });
	}
	else if (t_typeId == TypeId::Of<wchar_t>())
	{
		m_pState->SetString(ConstWStringView{ reinterpret_cast<wchar_t const*>(t_pObject), 1 });
	}
#if KM_HAS_CHAR8
	else if (t_typeId == TypeId::Of<char8_t>())
	{
		m_pState->SetString(ConstU8StringView{ reinterpret_cast<char8_t const*>(t_pObject), 1 });
	}
#endif
	else if (t_typeId == TypeId::Of<char16_t>())
	{
		m_pState->SetString(ConstU16StringView{ reinterpret_cast<char16_t const*>(t_pObject), 1 });
	}
	else if (t_typeId == TypeId::Of<char32_t>())
	{
		m_pState->SetString(ConstU32StringView{ reinterpret_cast<char32_t const*>(t_pObject), 1 });
	}
	else if (t_typeId == TypeId::Of<std::byte>())
	{
		m_pState->SetUnsignedIntegerNumber(static_cast<std::uint64_t>(*reinterpret_cast<std::byte const*>(t_pObject)));
	}
	else if (t_typeId == TypeId::Of<km::serialization::IString>())
	{
		auto const& string = *reinterpret_cast<km::serialization::IString const*>(t_pObject);
		m_pState->SetString(ConstStringView{ string.GetData(), string.GetLength() });
	}
	else if (t_typeId == TypeId::Of<km::serialization::IWString>())
	{
		auto const& string = *reinterpret_cast<km::serialization::IWString const*>(t_pObject);
		m_pState->SetString(ConstWStringView{ string.GetData(), string.GetLength() });
	}
#if KM_HAS_CHAR8
	else if (t_typeId == TypeId::Of<km::serialization::IU8String>())
	{
		auto const& string = *reinterpret_cast<km::serialization::IU8String const*>(t_pObject);
		m_pState->SetString(ConstU8StringView{ string.GetData(), string.GetLength() });
	}
#endif
	else if (t_typeId == TypeId::Of<km::serialization::IU16String>())
	{
		auto const& string = *reinterpret_cast<km::serialization::IU16String const*>(t_pObject);
		m_pState->SetString(ConstU16StringView{ string.GetData(), string.GetLength() });
	}
	else if (t_typeId == TypeId::Of<km::serialization::IU32String>())
	{
		auto const& string = *reinterpret_cast<km::serialization::IU32String const*>(t_pObject);
		m_pState->SetString(ConstU32StringView{ string.GetData(), string.GetLength() });
	}
	else if (t_typeId == TypeId::Of<km::serialization::IContainer>())
	{
		auto& container = *reinterpret_cast<km::serialization::IContainer*>(t_pObject);
		m_pState->SetArray();
		std::size_t const containerSize = container.GetSize();
		for (std::size_t i = 0; i < containerSize; ++i)
		{
			m_pState->AddArrayElementValue();
			container.SerializeNextElement(*this);
			m_pState->CloseValue();
		}
	}
	else if (t_typeId == TypeId::Of<km::serialization::IBlob>())
	{
		auto& blob = *reinterpret_cast<km::serialization::IBlob const*>(t_pObject);
		Span<std::byte const> const blobSpan{ blob.GetConstData(), blob.GetSize() };

		std::size_t const encodedLength = base64EncodedLength(blobSpan);

		std::string base64Data;
		base64Data.resize(json_archive_constants::kBase64BlobPrefix.GetLength() + encodedLength);
		::strncpy(base64Data.data(), json_archive_constants::kBase64BlobPrefix.GetData(), json_archive_constants::kBase64BlobPrefix.GetLength());
		if (!toBase64(blobSpan, { base64Data.data() + json_archive_constants::kBase64BlobPrefix.GetLength(), base64Data.length() - json_archive_constants::kBase64BlobPrefix.GetLength() }))
		{
			throw RuntimeError{ "km::serialization::JsonOutputArchive failed base64 encoding of data." };
		}

		m_pState->SetString(toConstStringView(base64Data));
	}
	else
	{
		// Value not handled.
		return false;
	}

	// Value handled.
	return true;
}

void JsonOutputArchive::EnterSection(char const* t_szName)
{
	if ((m_pState == nullptr) || (m_pState->stack.empty()))
	{
		throw LogicError{ "km::serialization::JsonOutputArchive internal stack is corrupted." };
	}

	// The enclosing section is a JSON object.
	rapidjson::Value& scope = m_pState->stack.back();
	if (!scope.IsObject())
	{
		// This might be the first sub-section in the current scope.
		m_pState->SetObject();
	}

	// Create a new scope.
	m_pState->AddObjectMemberValue(t_szName);
}

void JsonOutputArchive::ExitSection()
{
	if ((m_pState == nullptr) || (m_pState->stack.empty()))
	{
		throw LogicError{ "km::serialization::JsonOutputArchive internal stack is corrupted." };
	}

	// Close the current scope.
	m_pState->CloseValue();
}
}
