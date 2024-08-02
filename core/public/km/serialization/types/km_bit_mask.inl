//!
//! \file   km/serialization/types/km_bit_mask.inl
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for enumeration types.
//!

#pragma once

#include "km_bit_mask.h"

// C++
#include <deque>
#include <numeric>
#include <set>
#include <string>

// km.common
#include <km/format_string.h>
#include <km/number_utils.h>
#include <km/string_view_utils.h>

// km.type_id
#include <km/type_id.h>

#include "enum.h"
#include "std_string.h"
#include "../archive.h"
#include "../error.h"

namespace km::serialization
{

namespace detail_km_bit_mask
{

constexpr const_string_view _bit_mask_enumerator_separator_output = " | "_sv;
constexpr const_string_view _bit_mask_enumerator_separator_input = _bit_mask_enumerator_separator_output.trim();

// Borrowing this typedef from 'enum.inl'.
using detail_enum::numeric_type_t;

template<typename T>
std::string value_to_string(bit_mask<T> const& t_value, archive& t_archive)
{
	using underlying_type = std::underlying_type_t<T>;
	using numeric_type = numeric_type_t<underlying_type>;

	auto value = static_cast<underlying_type>(t_value);
	std::deque<const_string_view> tokens;
	enumerator_provider const* const provider = find_enumerator_provider(type_id::of<T>());
	if (provider)
	{
		// Look for an enumerator that matches exactly.
		std::size_t const count = provider->get_enumerators_count();
		for (std::size_t i = 0; i < count; ++i)
		{
			T enumerator;
			provider->get_enumerator_value(i, &enumerator);
			if (static_cast<underlying_type>(enumerator) == value)
			{
				return to_std_string(provider->get_enumerator_name(i));
			}
		}

		// Break down the value into a list of enumerators, starting from the end.
		for (std::size_t i = count; i > 0;)
		{
			--i;
			T enumerator;
			provider->get_enumerator_value(i, &enumerator);
			auto const enumerator_value = static_cast<underlying_type>(enumerator);
			if ((enumerator_value != underlying_type{}) && (enumerator_value == (value & enumerator_value)))
			{
				tokens.push_front(provider->get_enumerator_name(i));
				value &= ~enumerator_value;
			}
		}
	}

	char numeric_token[get_number_to_string_minimum_string_length<numeric_type, number_to_string_format::decimal>()];
	if (value != 0)
	{
		// Convert the remaining bits to a numeric token.
		char* const end = number_to_string<number_to_string_format::decimal>(
			static_cast<numeric_type>(value),
			numeric_token,
			numeric_token + sizeof(numeric_token)
		);
		if (end != nullptr)
		{
			tokens.emplace_back(numeric_token, static_cast<std::size_t>(end - numeric_token));
		}
		else
		{
			const_string_view const type_name = type_id::of<bit_mask<T>>().to_string();
			if constexpr (std::is_signed_v<numeric_type>)
			{
				throw runtime_error{
					t_archive,
					"Failed to save value of bit mask type '" KM_FMT_STRING_VIEW "'; failed to convert value '%jd' to string.",
					KM_FMTARG_STRING_VIEW(type_name),
					static_cast<std::intmax_t>(value)
				};
			}
			else
			{
				throw runtime_error{
					t_archive,
					"Failed to save value of bit mask type '" KM_FMT_STRING_VIEW "'; failed to convert value '%ju' to string.",
					KM_FMTARG_STRING_VIEW(type_name),
					static_cast<std::uintmax_t>(value)
				};
			}
		}
	}

	if (!tokens.empty())
	{
		// Combine the tokens.
		std::size_t const tokens_count = tokens.size();
		std::size_t const total_length = std::accumulate(
			tokens.cbegin(),
			tokens.cend(),
			(tokens_count - 1) * _bit_mask_enumerator_separator_output.get_size(),
			[](std::size_t t_value, const_string_view const& t_token) { return t_value + t_token.get_size(); }
		);
		std::string result;
		result.reserve(total_length);
		result.append(tokens[0].cbegin(), tokens[0].cend());
		for (std::size_t i = 1; i < tokens_count; ++i)
		{
			result.append(_bit_mask_enumerator_separator_output.cbegin(), _bit_mask_enumerator_separator_output.cend());
			result.append(tokens[i].cbegin(), tokens[i].cend());
		}
		return result;
	}
	else
	{
		using namespace std::string_literals;
		return "0"s;
	}
}

template<typename T>
T string_to_value(std::string const& t_string, archive& t_archive)
{
	using underlying_type = std::underlying_type_t<T>;
	using numeric_type = numeric_type_t<underlying_type>;

	// Tokenize the string.
	std::set<const_string_view> tokens;
	{
		std::size_t current_offset = 0;
		std::size_t const string_length = t_string.length();
		while (current_offset < string_length)
		{
			std::size_t const next_offset = t_string.find(_bit_mask_enumerator_separator_input.get_data(), current_offset, _bit_mask_enumerator_separator_input.get_length());
			if (next_offset != std::string::npos)
			{
				tokens.emplace(const_string_view{ t_string.data() + current_offset, next_offset - current_offset }.trim());
				current_offset = next_offset + _bit_mask_enumerator_separator_input.get_size();
			}
			else
			{
				tokens.emplace(const_string_view{ t_string.data() + current_offset, string_length - current_offset }.trim());
				current_offset = string_length;
			}
		}
	}

	underlying_type result{};
	enumerator_provider const* const provider = find_enumerator_provider(type_id::of<T>());
	if (provider)
	{
		// Match tokens with enumerator names.
		std::size_t const count = provider->get_enumerators_count();
		for (std::size_t i = 0; i < count; ++i)
		{
			const_string_view const name = provider->get_enumerator_name(i);
			auto const it = tokens.find(name);
			if (it != tokens.cend())
			{
				tokens.erase(it);
				T enumerator;
				provider->get_enumerator_value(i, &enumerator);
				result |= static_cast<underlying_type>(enumerator);
			}
		}
	}

	// Parse the remaining tokens as numbers.
	for (const_string_view const& token : tokens)
	{
		numeric_type value{};
		char const* const begin = token.get_data();
		char const* const end = begin + token.get_length();
		if (end == string_to_number(value, begin, end))
		{
			result |= static_cast<underlying_type>(value);
		}
		else
		{
			const_string_view const type_name = type_id::of<bit_mask<T>>().to_string();
			throw runtime_error{
				t_archive,
				"Failed to restore value of bit mask type '" KM_FMT_STRING_VIEW "'; the enumerator '" KM_FMT_STRING_VIEW "' is not recognized.",
				KM_FMTARG_STRING_VIEW(type_name),
				KM_FMTARG_STRING_VIEW(token)
			};
		}
	}

	return static_cast<T>(result);
}

}

template<typename T, std::enable_if_t<traits::is_default_serializable_enum_type_v<T>>*>
void save(archive& t_archive, bit_mask<T> const& t_object)
{
	using underlying_type = std::underlying_type_t<T>;

	if (t_archive.is_binary())
	{
		t_archive(static_cast<underlying_type>(t_object));
	}
	else // Text serialization.
	{
		t_archive(detail_km_bit_mask::value_to_string(t_object, t_archive));
	}
}

template<typename T, std::enable_if_t<traits::is_default_serializable_enum_type_v<T>>*>
void restore(archive& t_archive, bit_mask<T>& t_object)
{
	using underlying_type = std::underlying_type_t<T>;

	if (t_archive.is_binary())
	{
		auto value = static_cast<underlying_type>(t_object);
		t_archive(value);
		t_object = bit_mask<T>{ value };
	}
	else // Text serialization.
	{
		std::string bit_mask_string;
		t_archive(bit_mask_string);
		t_object = bit_mask<T>{ detail_km_bit_mask::string_to_value<T>(bit_mask_string, t_archive) };
	}
}

}
