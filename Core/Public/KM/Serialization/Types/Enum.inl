//!
//! @file   KM/Serialization/Types/Enum.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for enumeration types.
//!

#pragma once

#include "Enum.h"

#include "StdString.h"
#include "../Archive.h"
#include "../Error.h"

// KM.Common
#include <KM/MacroUtils.h>
#include <KM/SpanUtils.h>
#include <KM/StringViewUtils.h>

// C++
#include <charconv>
#include <initializer_list>
#include <limits>
#include <string>
#include <vector>

#define KM_SERIALIZATION_ENUMERATION_BEGIN_(T_ENUM_TYPE) \
	template<> \
	KM_USED ::km::serialization::EnumeratorProviderRegistration km::serialization::detail_serialization::EnumeratorProvider<T_ENUM_TYPE>::s_registration{ \
		::km::traits::type_identity<T_ENUM_TYPE>{}, \
		::std::unique_ptr<::km::serialization::IEnumeratorProvider>{ \
			new ::km::serialization::detail_serialization::EnumeratorProvider<T_ENUM_TYPE>{

#define KM_SERIALIZATION_ENUMERATOR_(T_ENUMERATOR_VALUE, T_ENUMERATOR_NAME) \
				{ (T_ENUMERATOR_VALUE), ::km::toConstStringView(T_ENUMERATOR_NAME) },

#define KM_SERIALIZATION_ENUMERATION_END_() \
			} \
		}, \
		::km::serialization::kDefaultEnumProviderPriority \
	}; \

namespace km::serialization
{
namespace detail_serialization
{
template<typename T, typename = std::enable_if_t<std::is_enum_v<T>>>
class EnumeratorProvider : public IEnumeratorProvider
{
public:
	struct Info
	{
		T value;
		ConstStringView name;
	};

public:
	EnumeratorProvider(std::initializer_list<Info> t_list) :
		m_info{ t_list }
	{
	}

	// IEnumeratorProvider
	virtual std::size_t GetEnumeratorsCount() const noexcept override
	{
		return m_info.size();
	}

	virtual EnumeratorInfo GetEnumeratorInfo(std::size_t t_index) const noexcept override
	{
		if (t_index >= m_info.size())
		{
			return {};
		}

		Info const& info = m_info[t_index];
		return { &info.value, info.name };
	}
	// ~IEnumeratorProvider

private:
	static EnumeratorProviderRegistration s_registration;
	std::vector<Info> m_info;
};

//! @brief Convert an enum value to a value of its underlying type.
//! If the underlying type is bool, then the enum value is converted to unsigned char.
//! @param t_value The enum value to convert.
//! @return A value of appropriate integral type that holds the underlying value of t_value.
template<typename T, typename = std::enable_if_t<std::is_enum_v<T>>>
auto toUnderlyingValueCorrected(T t_value)
{
	using UnderlyingType = std::underlying_type_t<T>;
	if constexpr (std::is_same_v<bool, UnderlyingType>)
	{
		return static_cast<unsigned char>(t_value);
	}
	else
	{
		return static_cast<UnderlyingType>(t_value);
	}
}

//! @brief Trait that gives the corrected underlying type according to toUnderlyingValueCorrected().
//! @tparam T The type to check.
template<typename T, typename = std::enable_if_t<std::is_enum_v<T>>>
using CorrectedUnderlyingType = decltype(toUnderlyingValueCorrected(std::declval<T>()));

//! @brief Minimum size required by a buffer used as destination for std::to_chars.
//! @tparam T The integral type to check.
template<typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
static constexpr std::size_t kToCharsBufferSize = std::numeric_limits<T>::digits10 + 2; // Accomodate for 1 more digit and the minus sign.
}

inline IEnumeratorProvider::~IEnumeratorProvider() noexcept
{
}

inline EnumeratorProviderProxyFeatures::EnumeratorProviderProxyFeatures() noexcept
{
}

template<typename T, typename TEnable>
EnumeratorProviderProxy<T, TEnable>::EnumeratorProviderProxy() noexcept :
	m_pProvider{ QueryProvider(TypeId::Of<T>()) }
{
}

template<typename T, typename TEnable>
ConstStringView EnumeratorProviderProxy<T, TEnable>::ValueToName(T t_value) const noexcept
{
	if (m_pProvider)
	{
		for (std::size_t i = 0, count = m_pProvider->GetEnumeratorsCount(); i < count; ++i)
		{
			EnumeratorInfo const info = m_pProvider->GetEnumeratorInfo(i);
			if (info.IsValid() && (*static_cast<T const*>(info.pValue) == t_value))
			{
				return info.name;
			}
		}
	}

	return {};
}

template<typename T, typename TEnable>
std::optional<T> EnumeratorProviderProxy<T, TEnable>::NameToValue(ConstStringView t_name) const noexcept
{
	if (m_pProvider && !t_name.IsEmpty())
	{
		for (std::size_t i = 0, count = m_pProvider->GetEnumeratorsCount(); i < count; ++i)
		{
			EnumeratorInfo const info = m_pProvider->GetEnumeratorInfo(i);
			if (info.IsValid() && (info.name == t_name))
			{
				return std::make_optional<T>(*static_cast<T const*>(info.pValue));
			}
		}
	}

	return std::nullopt;
}

template<typename T, typename>
EnumeratorProviderRegistration::EnumeratorProviderRegistration(km::traits::type_identity<T>, std::unique_ptr<IEnumeratorProvider> t_pEnumeratorServer, std::size_t t_priority) :
	EnumeratorProviderRegistration{ TypeId::Of<T>(), std::move(t_pEnumeratorServer), t_priority }
{
}

template<typename T, typename>
ConstStringView enumeratorValueToName(T t_value) noexcept
{
	return enumeratorValueToName(TypeId::Of<T>(), &t_value);
}

template<typename T, typename>
std::optional<T> enumeratorNameToValue(ConstStringView t_enumeratorName) noexcept
{
	void const* const pEnumeratorValue = enumeratorNameToValue(TypeId::Of<T>(), t_enumeratorName);
	if (pEnumeratorValue)
	{
		return std::make_optional<T>(*static_cast<T const*>(pEnumeratorValue));
	}

	return std::nullopt;
}

template<typename T, typename>
void save(IArchive& t_archive, T& t_enumObject)
{
	if (t_archive.IsRaw())
	{
		// For raw archives, serialize the underlying value.
		t_archive(static_cast<std::underlying_type_t<T>>(t_enumObject));
	}
	else
	{
		// Convert the value to string; use an enumerator name if possible.
		EnumeratorProviderProxy<T> const provider;
		std::string stringValue = toStdString(provider.ValueToName(t_enumObject));
		if (stringValue.empty())
		{
			// No matching enumerator; convert the underlying value to string.
			stringValue.resize(detail_serialization::kToCharsBufferSize<detail_serialization::CorrectedUnderlyingType<T>>);
			char* const pBegin = stringValue.data();
			auto const [pLast, ec] = std::to_chars(pBegin, pBegin + stringValue.size(), detail_serialization::toUnderlyingValueCorrected(t_enumObject));
			if (ec != std::errc{})
			{
				// Conversion failed.
				throw LogicError{ "Failed conversion of underlying value to string." };
			}
			// Make the string match the size of the actual data.
			stringValue.resize(pLast - pBegin);
		}

		t_archive(stringValue);
	}
}

template<typename T, typename>
void restore(IArchive& t_archive, T& t_enumObject)
{
	if (t_archive.IsRaw())
	{
		// For raw archives, serialize as a value of the enum's underlying type.
		auto value = static_cast<std::underlying_type_t<T>>(t_enumObject);
		t_archive(value);
		t_enumObject = static_cast<T>(value);
	}
	else
	{
		// Convert the string to value; match an enumerator name if possible.
		std::string stringValue;
		t_archive(stringValue);
		// Ignore leading and trailing white spaces.
		ConstStringView const trimmedStringValue = trim(stringValue);

		EnumeratorProviderProxy<T> const provider;
		std::optional<T> const enumeratorValue = provider.NameToValue(trimmedStringValue);
		if (enumeratorValue.has_value())
		{
			// The string was a valid enumerator name.
			t_enumObject = *enumeratorValue;
		}
		else
		{
			// The string is not an enumerator name; treat it as the underlying value.
			detail_serialization::CorrectedUnderlyingType<T> parsedValue{};
			char const* const pBegin = trimmedStringValue.GetData();
			char const* const pEnd = pBegin + trimmedStringValue.GetLength();
			auto const [pLast, ec] = std::from_chars(pBegin, pEnd, parsedValue);
			if ((ec != std::errc{}) || (pLast != pEnd))
			{
				// Parsing failed.
				throw LogicError{ "Failed parsing of string to underlying value." };
			}

			t_enumObject = static_cast<T>(parsedValue);
		}
	}
}
}
