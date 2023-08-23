//!
//! @file   km/serialization/types/km_bit_mask.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for enumeration types.
//!

#pragma once

#include "km_bit_mask.h"

// C++
#include <charconv>
#include <numeric>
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
}

template<typename T, typename>
void save(archive& t_archive, bit_mask<T> const& t_object)
{
	if (t_archive.is_binary())
	{
		// Binary serialization.
		t_archive(static_cast<std::underlying_type_t<T>>(t_object));
	}
	else
	{
		// Text serialization.
		using underlying_type = detail_enum::corrected_underlying_type_t<T>;

		// Convert the bitmask to a string obtained by concatenating all the enumerators that make the bitmask's value.
		auto value = static_cast<T>(t_object);

		enumerator_provider_proxy<T> const provider;
		std::vector<const_string_view> enumerators;
		const_string_view const enumerator = provider.value_to_name(value);
		if (enumerator.is_empty())
		{
			// Parse the value as a combination of enumerators.
			enumerators = provider.value_to_names(value);
		}
		else
		{
			// Found an exact match.
			enumerators = { enumerator };
			value = T{};
		}
		std::size_t total_length = std::accumulate(
			enumerators.cbegin(),
			enumerators.cend(),
			std::size_t{},
			[](std::size_t t_acc, const_string_view const& t_enumerator)
			{
				return t_acc + t_enumerator.get_length() + detail_km_bit_mask::_bit_mask_enumerator_separator_output.get_length();
			});

		// If there are unprocessed bits, we will write them as a single numeric value at the end.
		bool const process_unparsed_bits = enumerators.empty() || (value != T{});
		// The unprocessed bits will be written out as a single hexadecimal number (+2 for the '0x' prefix).
		constexpr std::size_t unprocessed_bits_string_length = 2 + (euclidean_div(sizeof(underlying_type) * CHAR_BIT, std::size_t(4)) + (euclidean_mod(sizeof(underlying_type) * CHAR_BIT, std::size_t(4)) > 0 ? 1 : 0));
		if (process_unparsed_bits)
		{
			total_length += detail_km_bit_mask::_bit_mask_enumerator_separator_output.get_length() + unprocessed_bits_string_length;
		}

		if (total_length > 0)
		{
			// Remove the extra separator we added.
			total_length -= detail_km_bit_mask::_bit_mask_enumerator_separator_output.get_length();
		}

		std::string string_value;
		string_value.reserve(total_length);
		if (!enumerators.empty())
		{
			std::size_t i = enumerators.size() - 1;
			const_string_view const& enumerator = enumerators[i];
			string_value.append(enumerator.get_data(), enumerator.get_length());
			for (; i > 0;)
			{
				--i;
				const_string_view const& current = enumerators[i];
				string_value.append(detail_km_bit_mask::_bit_mask_enumerator_separator_output.get_data(), detail_km_bit_mask::_bit_mask_enumerator_separator_output.get_length());
				string_value.append(current.get_data(), current.get_length());
			}
		}

		if (process_unparsed_bits)
		{
			if (!string_value.empty())
			{
				string_value.append(detail_km_bit_mask::_bit_mask_enumerator_separator_output.get_data(), detail_km_bit_mask::_bit_mask_enumerator_separator_output.get_length());
			}

			std::size_t const offset = string_value.size();
			string_value.resize(total_length);

			char* begin = string_value.data() + offset;
			char* const end = begin + unprocessed_bits_string_length;
			begin = number_to_string<number_to_string_format::hex>(detail_enum::to_corrected_underlying_value(value), begin, end);
			if (begin == nullptr)
			{
				// Conversion failed.
				const_string_view const bit_mask_type_name = type_id::of<bit_mask<T>>().to_string();
				if constexpr (std::is_signed_v<detail_enum::corrected_underlying_type_t<T>>)
				{
					throw runtime_error{
						t_archive,
						"Failed to convert value of bitmask type '" KM_FMT_STRING_VIEW "' to string; the underlying value '%jd' could not be converted to string.",
						KM_FMTARG_STRING_VIEW(bit_mask_type_name),
						static_cast<std::intmax_t>(value)
					};
				}
				else
				{
					throw runtime_error{
						t_archive,
						"Failed to convert value of bitmask type '" KM_FMT_STRING_VIEW "' to string; the underlying value '%ju' could not be converted to string.",
						KM_FMTARG_STRING_VIEW(bit_mask_type_name),
						static_cast<std::uintmax_t>(value)
					};
				}
			}

			// Make the string match the size of the actual data.
			string_value.resize(static_cast<std::size_t>(begin - string_value.data()));
		}

		t_archive(string_value);
	}
}

template<typename T, typename>
void restore(archive& t_archive, bit_mask<T>& t_object)
{
	if (t_archive.is_binary())
	{
		// Binary serialization.
		auto value = static_cast<std::underlying_type_t<T>>(t_object);
		t_archive(value);
		t_object = static_cast<T>(value);
	}
	else
	{
		// Text serialization.
		using underlying_type = detail_enum::corrected_underlying_type_t<T>;

		// Parse the bitmask string and convert it to the corresponding value.
		std::string string_value;
		t_archive(string_value);

		// Tokenize the string using the bitmask enumerator separator.
		std::unordered_set<const_string_view> enumerators;
		std::size_t current_offset = 0;
		std::size_t const string_length = string_value.length();
		while (current_offset < string_length)
		{
			std::size_t next_offset = string_value.find(detail_km_bit_mask::_bit_mask_enumerator_separator_input.get_data(), current_offset, detail_km_bit_mask::_bit_mask_enumerator_separator_input.get_length());
			if (next_offset == std::string::npos)
			{
				next_offset = string_length;
			}
			enumerators.emplace(trim(const_string_view{ string_value.data() + current_offset, next_offset - current_offset }));
			current_offset = next_offset + detail_km_bit_mask::_bit_mask_enumerator_separator_input.get_size();
		}

		enumerator_provider_proxy<T> const provider;
		T value = provider.names_to_value(enumerators);

		// If there are enumerators that haven't been processed, then try to parse them as numbers.
		for (const_string_view unprocessed_enumerator : enumerators)
		{
			// The string is not an enumerator name; treat it as the underlying value.
			underlying_type parsed_value{};
			char const* begin = unprocessed_enumerator.get_data();
			char const* const end = begin + unprocessed_enumerator.get_length();
			if (string_to_number(parsed_value, begin, end) == nullptr)
			{
				// Parsing failed.
				const_string_view const trimmed_value = trim(string_value);
				const_string_view const bit_mask_type_name = type_id::of<bit_mask<T>>().to_string();
				throw runtime_error{
					t_archive,
					"Failed to parse flag string '" KM_FMT_STRING_VIEW "' for bitmask type '" KM_FMT_STRING_VIEW "'; the enumerator '" KM_FMT_STRING_VIEW "' is not recognized.",
					KM_FMTARG_STRING_VIEW(trimmed_value),
					KM_FMTARG_STRING_VIEW(bit_mask_type_name),
					KM_FMTARG_STRING_VIEW(unprocessed_enumerator)
				};
			}

			// Combine it with the previous results.
			value = static_cast<T>(detail_enum::to_corrected_underlying_value(value) | parsed_value);
		}

		t_object = value;
	}
}

}
