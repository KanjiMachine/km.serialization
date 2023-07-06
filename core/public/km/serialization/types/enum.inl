//!
//! @file   km/serialization/types/enum.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for enumeration types.
//!

#pragma once

#include "enum.h"

#include "std_string.h"
#include "../archive.h"
#include "../error.h"
#include "../primitive_types.h"

// KM.Common
#include <KM/FormatString.h>
#include <KM/MacroUtils.h>
#include <KM/NumberToString.h>
#include <KM/SpanUtils.h>
#include <KM/StringViewUtils.h>
#include <KM/Traits.h>

// KM.TypeId
#include <KM/TypeId.h>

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
//! If the underlying type is bool, then the enum value is converted to unsigned int.
//! If the underlying type is a char type, then the enum value is converted to the corresponding int type.
//! @param t_value The enum value to convert.
//! @return A value of appropriate integral type that holds the underlying value of t_value.
template<typename T, typename = std::enable_if_t<std::is_enum_v<T>>>
auto toCorrectedUnderlyingValue(T t_value)
{
	using UnderlyingType = std::underlying_type_t<T>;
	if constexpr (std::is_same_v<bool, UnderlyingType>)
	{
		return static_cast<unsigned int>(t_value);
	}
	else if constexpr (traits::kIsCharType<UnderlyingType>)
	{
		return static_cast<typename std::char_traits<UnderlyingType>::int_type>(t_value);
	}
	else
	{
		return static_cast<UnderlyingType>(t_value);
	}
}

//! @brief Trait that gives the corrected underlying type according to toUnderlyingValueCorrected().
//! @tparam T The type to check.
template<typename T, typename = std::enable_if_t<std::is_enum_v<T>>>
using CorrectedUnderlyingType = decltype(toCorrectedUnderlyingValue(std::declval<T>()));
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

template<typename T, typename TEnable>
std::vector<ConstStringView> EnumeratorProviderProxy<T, TEnable>::ValueToNames(T& t_value) const
{
	using UnderlyingType = std::underlying_type_t<T>;

	std::vector<ConstStringView> result;

	if (m_pProvider)
	{
		auto value = static_cast<UnderlyingType>(t_value);
		// Iterate through the enumerators from the end in order to give higher priority to compound enumerators (they're usually listed at the end).
		for (std::size_t i = m_pProvider->GetEnumeratorsCount(); i > 0;)
		{
			--i;
			EnumeratorInfo const info = m_pProvider->GetEnumeratorInfo(i);
			if (info.IsValid())
			{
				auto const enumeratorValue = static_cast<UnderlyingType>(*static_cast<T const*>(info.pValue));
				if (enumeratorValue == static_cast<UnderlyingType>(t_value))
				{
					// Exact match that uses all the bits (including a value of 0).
					// We early out here.
					value = UnderlyingType{};
					result = { info.name };
					break;
				}

				if ((enumeratorValue != UnderlyingType{}) && (enumeratorValue & value) == enumeratorValue)
				{
					// Remove the bits from value;
					value &= ~enumeratorValue;
					result.push_back(info.name);
				}
			}
		}
		t_value = static_cast<T>(value);
	}

	return result;
}

template<typename T, typename TEnable>
T EnumeratorProviderProxy<T, TEnable>::NamesToValue(std::unordered_set<ConstStringView>& t_names) const
{
	using UnderlyingType = std::underlying_type_t<T>;

	UnderlyingType result{};

	if (m_pProvider && !t_names.empty())
	{
		for (std::size_t i = 0, count = m_pProvider->GetEnumeratorsCount(); i < count; ++i)
		{
			EnumeratorInfo const info = m_pProvider->GetEnumeratorInfo(i);
			if (info.IsValid())
			{
				auto const it = t_names.find(info.name);
				if (it != t_names.end())
				{
					// Add the bits to the value.
					result |= static_cast<UnderlyingType>(*static_cast<T const*>(info.pValue));
					// Remove the enumerator from the list.
					t_names.erase(it);
				}
			}
		}
	}

	return static_cast<T>(result);
}

template<typename T, typename>
EnumeratorProviderRegistration::EnumeratorProviderRegistration(traits::type_identity<T>, std::unique_ptr<IEnumeratorProvider> t_pEnumeratorServer, std::size_t t_priority) :
	EnumeratorProviderRegistration{ TypeId::Of<T>(), std::move(t_pEnumeratorServer), t_priority }
{
}

template<typename T, typename>
void save(IArchive& t_archive, T const& t_enumObject)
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
			// The value will be written as a decimal number; accomodate for 1 more digit and the minus sign.
			stringValue.resize(std::numeric_limits<T>::digits10 + 2);
			StringView stringView = toStringView(stringValue);
			if (!numberToString<ENumberToStringFormat::Decimal>(stringView, detail_serialization::toCorrectedUnderlyingValue(t_enumObject)))
			{
				// Conversion failed.
				ConstStringView const typeName = TypeId::Of<T>().ToString();
				throw RuntimeError{
					formatString(
						"The enumerator value '%lld' of enum type '" KM_FMT_STRINGVIEW "' could not be converted to string.",
						static_cast<long long int>(t_enumObject),
						KM_FMTARG_STRINGVIEW(typeName)
					)
				};
			}

			// Make sure the string's size matches the actual data.
			stringValue.resize(stringView.GetLength());
		}

		t_archive(stringValue);
	}
}

template<typename T, typename>
void restore(IArchive& t_archive, T& t_enumObject)
{
	if (t_archive.IsRaw())
	{
		// For raw archives, serialize the underlying value.
		auto value = static_cast<std::underlying_type_t<T>>(t_enumObject);
		t_archive(value);
		t_enumObject = static_cast<T>(value);
	}
	else
	{
		using UnderlyingType = detail_serialization::CorrectedUnderlyingType<T>;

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
			UnderlyingType parsedValue{};
			if (!stringToNumber(trimmedStringValue, parsedValue))
			{
				// Parsing failed.
				ConstStringView const typeName = TypeId::Of<T>().ToString();
				throw RuntimeError{
					formatString(
						"Unrecognized enumerator '" KM_FMT_STRINGVIEW "' for enum type '" KM_FMT_STRINGVIEW "'.",
						KM_FMTARG_STRINGVIEW(trimmedStringValue),
						KM_FMTARG_STRINGVIEW(typeName)
					)
				};
			}

			t_enumObject = static_cast<T>(parsedValue);
		}
	}
}
}
