//!
//! \file   km/serialization/types/enum.inl
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for enumeration types.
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
	KM_USED static ::km::serialization::detail_enum::_enumerator_provider<KM_UNPACK T_ENUM_TYPE> const KM_JOIN(km_serialization_enum_provider_, __COUNTER__){

#define KM_SERIALIZATION_ENUMERATOR_(T_ENUMERATOR_VALUE, T_ENUMERATOR_NAME) \
				{ (KM_UNPACK T_ENUMERATOR_VALUE), ::km::to_const_string_view(T_ENUMERATOR_NAME) },

#define KM_SERIALIZATION_ENUMERATION_END_() \
	};

#define KM_SERIALIZATION_DISABLE_DEFAULT_ENUM_SERIALIZATION_(T_ENUM_TYPE) \
	template<> \
	struct km::serialization::detail_enum::allow_default_enum_serialization<KM_UNPACK T_ENUM_TYPE> : std::false_type {};

namespace km::serialization
{

namespace detail_enum
{

template<typename T, std::enable_if_t<std::is_enum_v<T>>* = nullptr>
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
		m_info{ t_list },
		m_is_registered{ register_enumerator_provider(type_id::of<T>(), default_enum_provider_priority, this) }
	{
	}

	~_enumerator_provider()
	{
		if (m_is_registered)
		{
			unregister_enumerator_provider(type_id::of<T>(), this);
		}
	}

	// enumerator_provider
	virtual std::size_t get_enumerators_count() const noexcept override
	{
		return m_info.size();
	}

	virtual const_string_view get_enumerator_name(std::size_t t_index) const noexcept override
	{
		if (t_index < m_info.size())
		{
			return m_info[t_index].name;
		}
		return {};
	}

	virtual void get_enumerator_value(std::size_t t_index, void* t_out_value) const noexcept override
	{
		if (t_index < m_info.size())
		{
			*static_cast<T*>(t_out_value) = m_info[t_index].value;
		}
	}
	// ~enumerator_provider

private:
	std::vector<info> m_info;
	bool m_is_registered;
};

//! \brief Type trait that maps an integral type to the numeric type that it must be converted to when performing number <-> string conversions.
//! \tparam T The type.
template<typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
struct numeric_type : traits::type_identity<T> {};

template<>
struct numeric_type<bool> : traits::type_identity<unsigned int> {};

template<typename T>
struct numeric_type<T, std::enable_if_t<traits::is_char_type_v<T>>> : traits::type_identity<typename std::char_traits<T>::int_type> {};

//! \brief Type trait that maps an integral type to the numeric type that it must be converted to when performing number <-> string conversions.
//! \tparam T The type.
template<typename T>
using numeric_type_t = typename numeric_type<T>::type;

template<typename T>
std::string value_to_string(T const& t_value, archive& t_archive)
{
	using underlying_type = std::underlying_type_t<T>;
	using numeric_type = numeric_type_t<underlying_type>;

	enumerator_provider const* const provider = find_enumerator_provider(type_id::of<T>());
	if (provider)
	{
		std::size_t const count = provider->get_enumerators_count();
		for (std::size_t i = 0; i < count; ++i)
		{
			T value;
			provider->get_enumerator_value(i, &value);
			if (value == t_value)
			{
				return to_std_string(provider->get_enumerator_name(i));
			}
		}
	}

	// Stringify the underlying value.
	std::string result;
	auto const value = static_cast<underlying_type>(t_value);
	result.resize(get_number_to_string_minimum_string_length<numeric_type, number_to_string_format::decimal>());
	char* const begin = result.data();
	char* end = begin + result.size();
	end = number_to_string<number_to_string_format::decimal>(static_cast<numeric_type>(value), begin, end);
	if (end != nullptr)
	{
		result.resize(static_cast<std::size_t>(end - begin));
		return result;
	}
	else
	{
		const_string_view const type_name = type_id::of<T>().to_string();
		if constexpr (std::is_signed_v<numeric_type>)
		{
			throw runtime_error{
				t_archive,
				"The enumerator value '%jd' of enum type '" KM_FMT_STRING_VIEW "' could not be converted to string.",
				static_cast<std::intmax_t>(value),
				KM_FMTARG_STRING_VIEW(type_name)
			};
		}
		else
		{
			throw runtime_error{
				t_archive,
				"The enumerator value '%ju' of enum type '" KM_FMT_STRING_VIEW "' could not be converted to string.",
				static_cast<std::uintmax_t>(value),
				KM_FMTARG_STRING_VIEW(type_name)
			};
		}
	}
}

template<typename T>
T string_to_value(std::string const& t_string, archive& t_archive)
{
	using underlying_type = std::underlying_type_t<T>;
	using numeric_type = numeric_type_t<underlying_type>;

	const_string_view const trimmed_string = trim(t_string);
	enumerator_provider const* const provider = find_enumerator_provider(type_id::of<T>());
	if (provider)
	{
		std::size_t const count = provider->get_enumerators_count();
		for (std::size_t i = 0; i < count; ++i)
		{
			const_string_view const name = provider->get_enumerator_name(i);
			if (trimmed_string == name)
			{
				T value;
				provider->get_enumerator_value(i, &value);
				return value;
			}
		}
	}

	// Parse it as number.
	numeric_type value{};
	char const* const begin = trimmed_string.get_data();
	char const* const end = begin + trimmed_string.get_length();
	if (end == string_to_number(value, begin, end))
	{
		return static_cast<T>(static_cast<underlying_type>(value));
	}
	else
	{
		const_string_view const type_name = type_id::of<T>().to_string();
		throw runtime_error{
			t_archive,
			"Unrecognized enumerator '" KM_FMT_STRING_VIEW "' for enum type '" KM_FMT_STRING_VIEW "'.",
			KM_FMTARG_STRING_VIEW(trimmed_string),
			KM_FMTARG_STRING_VIEW(type_name)
		};
	}
}

}

template<typename T, std::enable_if_t<traits::is_default_serializable_enum_type_v<T>>*>
void save(archive& t_archive, T const& t_object)
{
	using underlying_type = std::underlying_type_t<T>;

	if (t_archive.is_binary())
	{
		t_archive(static_cast<underlying_type>(t_object));
	}
	else // Text serialization.
	{
		t_archive(detail_enum::value_to_string(t_object, t_archive));
	}
}

template<typename T, std::enable_if_t<traits::is_default_serializable_enum_type_v<T>>*>
void restore(archive& t_archive, T& t_object)
{
	using underlying_type = std::underlying_type_t<T>;

	if (t_archive.is_binary())
	{
		auto value = static_cast<underlying_type>(t_object);
		t_archive(value);
		t_object = static_cast<T>(value);
	}
	else // Text serialization.
	{
		std::string enum_string;
		t_archive(enum_string);
		t_object = detail_enum::string_to_value<T>(enum_string, t_archive);
	}
}

}

// std::byte is a primitive serializable type.
KM_SERIALIZATION_DISABLE_DEFAULT_ENUM_SERIALIZATION((std::byte))
