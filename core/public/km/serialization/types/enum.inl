//!
//! @file   km/serialization/types/enum.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for enumeration types.
//!

#pragma once

#include "enum.h"

// C++
#include <charconv>
#include <initializer_list>
#include <limits>
#include <string>
#include <vector>

// km.common
#include <km/format_string.h>
#include <km/macro_utils.h>
#include <km/number_utils.h>
#include <km/span_utils.h>
#include <km/string_view_utils.h>
#include <km/traits.h>

// km.type_id
#include <km/type_id.h>

#include "std_string.h"
#include "../archive.h"
#include "../error.h"
#include "../primitive_types.h"

#define KM_SERIALIZATION_ENUMERATION_BEGIN_(T_ENUM_TYPE) \
	template<> \
	KM_USED ::km::serialization::enumerator_provider_registration km::serialization::detail_enum::_enumerator_provider<T_ENUM_TYPE>::m_registration{ \
		::km::traits::type_identity<T_ENUM_TYPE>{}, \
		::std::unique_ptr<::km::serialization::enumerator_provider>{ \
			new ::km::serialization::detail_enum::_enumerator_provider<T_ENUM_TYPE>{

#define KM_SERIALIZATION_ENUMERATOR_(T_ENUMERATOR_VALUE, T_ENUMERATOR_NAME) \
				{ (T_ENUMERATOR_VALUE), ::km::to_const_string_view(T_ENUMERATOR_NAME) },

#define KM_SERIALIZATION_ENUMERATION_END_() \
			} \
		}, \
		::km::serialization::default_enum_provider_priority \
	}; \

#define KM_SERIALIZATION_DISABLE_DEFAULT_ENUM_SERIALIZATION_(T_ENUM_TYPE) \
	template<> \
	struct km::serialization::detail_enum::allow_default_enum_serialization<KM_UNPACK T_ENUM_TYPE> : std::false_type {};

namespace km::serialization
{

namespace detail_enum
{

template<typename T, typename = std::enable_if_t<std::is_enum_v<T>>>
class _enumerator_provider final : public enumerator_provider
{
public:
	struct info
	{
		T value;
		const_string_view name;
	};

public:
	_enumerator_provider(std::initializer_list<info> t_list) :
		m_info{ t_list }
	{
	}

	// enumerator_provider
	virtual std::size_t get_enumerators_count() const noexcept override
	{
		return m_info.size();
	}

	virtual enumerator_info get_enumerator_info(std::size_t t_index) const noexcept override
	{
		if (t_index >= m_info.size())
		{
			return {};
		}

		info const& enumerator_info = m_info[t_index];
		return { &enumerator_info.value, enumerator_info.name };
	}
	// ~enumerator_provider

private:
	static enumerator_provider_registration m_registration;
	std::vector<info> m_info;
};

//! @brief Convert an enum value to a value of its underlying type.
//! If the underlying type is bool, then the enum value is converted to unsigned int.
//! If the underlying type is a char type, then the enum value is converted to the corresponding int type.
//! @param t_value The enum value to convert.
//! @return A value of appropriate integral type that holds the underlying value of t_value.
template<typename T, typename = std::enable_if_t<std::is_enum_v<T>>>
auto to_corrected_underlying_value(T t_value)
{
	using underlying_type = std::underlying_type_t<T>;
	if constexpr (std::is_same_v<bool, underlying_type>)
	{
		return static_cast<unsigned int>(t_value);
	}
	else if constexpr (traits::is_char_type_v<underlying_type>)
	{
		return static_cast<typename std::char_traits<underlying_type>::int_type>(t_value);
	}
	else
	{
		return static_cast<underlying_type>(t_value);
	}
}

//! @brief Trait that gives the corrected underlying type according to toUnderlyingValueCorrected().
//! @tparam T The type to check.
template<typename T, typename = std::enable_if_t<std::is_enum_v<T>>>
using corrected_underlying_type_t = decltype(to_corrected_underlying_value(std::declval<T>()));

KM_SERIALIZATION_API enumerator_provider const* _query_provider(type_id t_enum_type_id) noexcept;

}

template<typename T, typename E>
enumerator_provider_proxy<T, E>::enumerator_provider_proxy() noexcept :
	m_provider{ detail_enum::_query_provider(type_id::of<T>()) }
{
}

template<typename T, typename E>
const_string_view enumerator_provider_proxy<T, E>::value_to_name(T t_value) const noexcept
{
	using underlying_type = std::underlying_type_t<T>;

	if (m_provider)
	{
		auto const value = static_cast<underlying_type>(t_value);
		std::size_t const enumerators_count = m_provider->get_enumerators_count();
		for (std::size_t i = 0; i < enumerators_count; ++i)
		{
			enumerator_info const info = m_provider->get_enumerator_info(i);
			if (info.is_valid() && (static_cast<underlying_type>(*static_cast<T const*>(info.value)) == value))
			{
				return info.name;
			}
		}
	}

	return {};
}

template<typename T, typename E>
std::optional<T> enumerator_provider_proxy<T, E>::name_to_value(const_string_view t_name) const noexcept
{
	if (m_provider && !t_name.is_empty())
	{
		std::size_t const enumerators_count = m_provider->get_enumerators_count();
		for (std::size_t i = 0; i < enumerators_count; ++i)
		{
			enumerator_info const info = m_provider->get_enumerator_info(i);
			if (info.is_valid() && (info.name == t_name))
			{
				return std::make_optional<T>(*static_cast<T const*>(info.value));
			}
		}
	}

	return std::nullopt;
}

template<typename T, typename E>
std::vector<const_string_view> enumerator_provider_proxy<T, E>::value_to_names(T& t_value) const
{
	using underlying_type = std::underlying_type_t<T>;

	std::vector<const_string_view> result;

	if (m_provider)
	{
		// Iterate through the enumerators.
		auto value = static_cast<underlying_type>(t_value);
		std::size_t const enumerators_count = m_provider->get_enumerators_count();
		for (std::size_t i = enumerators_count; i > 0;)
		{
			--i;
			enumerator_info const info = m_provider->get_enumerator_info(i);
			if (info.is_valid())
			{
				auto const enumerator_value = static_cast<underlying_type>(*static_cast<T const*>(info.value));
				if ((enumerator_value != underlying_type{}) && ((enumerator_value & value) == enumerator_value))
				{
					// Remove the bits from value;
					value &= ~enumerator_value;
					result.push_back(info.name);
				}
			}
		}
		t_value = static_cast<T>(value);
	}

	return result;
}

template<typename T, typename E>
T enumerator_provider_proxy<T, E>::names_to_value(std::unordered_set<const_string_view>& t_names) const
{
	using underlying_type = std::underlying_type_t<T>;

	underlying_type result{};

	if (m_provider && !t_names.empty())
	{
		for (std::size_t i = 0, count = m_provider->get_enumerators_count(); i < count; ++i)
		{
			enumerator_info const info = m_provider->get_enumerator_info(i);
			if (info.is_valid())
			{
				auto const it = t_names.find(info.name);
				if (it != t_names.end())
				{
					// Add the bits to the value.
					result |= static_cast<underlying_type>(*static_cast<T const*>(info.value));
					// Remove the enumerator from the list.
					t_names.erase(it);
				}
			}
		}
	}

	return static_cast<T>(result);
}

template<typename T, typename>
enumerator_provider_registration::enumerator_provider_registration(traits::type_identity<T>, std::unique_ptr<enumerator_provider> t_provider, std::size_t t_priority) :
	enumerator_provider_registration{ type_id::of<T>(), std::move(t_provider), t_priority }
{
}

template<typename T, typename>
void save(archive& t_archive, T const& t_enum_object)
{
	if (t_archive.is_binary())
	{
		// Binary serialization.
		t_archive(static_cast<std::underlying_type_t<T>>(t_enum_object));
	}
	else
	{
		// Text serialization.
		// Convert the value to string; use an enumerator name if possible.
		enumerator_provider_proxy<T> const provider;
		std::string string_value = to_std_string(provider.value_to_name(t_enum_object));
		if (string_value.empty())
		{
			// No matching enumerator; convert the underlying value to string.
			// The value will be written as a decimal number; accomodate for 1 more digit and the minus sign.
			string_value.resize(std::numeric_limits<T>::digits10 + 2);
			char* begin = string_value.data();
			char* const end = begin + string_value.length();
			begin = number_to_string<number_to_string_format::decimal>(detail_enum::to_corrected_underlying_value(t_enum_object), begin, end);
			if (begin == nullptr)
			{
				// Conversion failed.
				const_string_view const enum_type_name = type_id::of<T>().to_string();
				if constexpr (std::is_signed_v<detail_enum::corrected_underlying_type_t<T>>)
				{
					throw runtime_error{
						t_archive,
						"The enumerator value '%jd' of enum type '" KM_FMT_STRING_VIEW "' could not be converted to string.",
						static_cast<std::intmax_t>(t_enum_object),
						KM_FMTARG_STRING_VIEW(enum_type_name)
					};
				}
				else
				{
					throw runtime_error{
						t_archive,
						"The enumerator value '%ju' of enum type '" KM_FMT_STRING_VIEW "' could not be converted to string.",
						static_cast<std::uintmax_t>(t_enum_object),
						KM_FMTARG_STRING_VIEW(enum_type_name)
					};
				}
			}

			// Make sure the string's size matches the actual data.
			string_value.resize(static_cast<std::size_t>(begin - string_value.data()));
		}

		t_archive(string_value);
	}
}

template<typename T, typename>
void restore(archive& t_archive, T& t_enum_object)
{
	if (t_archive.is_binary())
	{
		// Binary serialization.
		auto value = static_cast<std::underlying_type_t<T>>(t_enum_object);
		t_archive(value);
		t_enum_object = static_cast<T>(value);
	}
	else
	{
		// Text serialization.
		using underlying_type = detail_enum::corrected_underlying_type_t<T>;

		// Convert the string to value; match an enumerator name if possible.
		std::string string_value;
		t_archive(string_value);
		// Ignore leading and trailing white spaces.
		const_string_view const trimmed_string_value = trim(string_value);

		enumerator_provider_proxy<T> const provider;
		std::optional<T> const enumerator_value = provider.name_to_value(trimmed_string_value);
		if (enumerator_value.has_value())
		{
			// The string was a valid enumerator name.
			t_enum_object = *enumerator_value;
		}
		else
		{
			// The string is not an enumerator name; treat it as the underlying value.
			underlying_type parsed_value{};
			char const* const begin = trimmed_string_value.get_data();
			char const* const end = begin + trimmed_string_value.get_length();
			if (string_to_number(parsed_value, begin, end) == nullptr)
			{
				// Parsing failed.
				const_string_view const enum_type_name = type_id::of<T>().to_string();
				throw runtime_error{
					t_archive,
					"Unrecognized enumerator '" KM_FMT_STRING_VIEW "' for enum type '" KM_FMT_STRING_VIEW "'.",
					KM_FMTARG_STRING_VIEW(trimmed_string_value),
					KM_FMTARG_STRING_VIEW(enum_type_name)
				};
			}

			t_enum_object = static_cast<T>(parsed_value);
		}
	}
}

}

// std::byte is a primitive serializable type.
KM_SERIALIZATION_DISABLE_DEFAULT_ENUM_SERIALIZATION((std::byte))
