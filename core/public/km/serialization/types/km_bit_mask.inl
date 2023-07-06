//!
//! @file   km/serialization/types/km_bit_mask.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for enumeration types.
//!

#pragma once

#include "km_bit_mask.h"

#include "enum.h"
#include "std_string.h"
#include "../archive.h"
#include "../error.h"

// KM.Common
#include <KM/FormatString.h>
#include <KM/NumberToString.h>
#include <KM/StringViewUtils.h>

// KM.TypeId
#include <KM/TypeId.h>

// C++
#include <charconv>
#include <numeric>
#include <string>

namespace km::serialization
{
namespace detail_serialization
{
static constexpr ConstStringView kBitMaskEnumeratorSeparatorOutput = " | "_sv;
static constexpr ConstStringView kBitMaskEnumeratorSeparatorInput = trim(kBitMaskEnumeratorSeparatorOutput);
}

template<typename TEnum>
void save(IArchive& t_archive, BitMask<TEnum> const& t_object)
{
	if (t_archive.IsRaw())
	{
		// For raw archives, serialize the underlying value.
		t_archive(static_cast<std::underlying_type_t<TEnum>>(t_object));
	}
	else
	{
		using UnderlyingType = detail_serialization::CorrectedUnderlyingType<TEnum>;

		// Convert the bitmask to a string obtained by concatenating all the enumerators that make the bitmask's value.
		auto value = static_cast<TEnum>(t_object);

		EnumeratorProviderProxy<TEnum> const provider;
		std::vector<ConstStringView> const enumerators = provider.ValueToNames(value);
		std::size_t totalLength = std::accumulate(
			enumerators.cbegin(),
			enumerators.cend(),
			std::size_t{},
			[](std::size_t t_acc, ConstStringView const& t_enumerator)
			{
				return t_acc + t_enumerator.GetLength() + detail_serialization::kBitMaskEnumeratorSeparatorOutput.GetLength();
			});

		// If there are unprocessed bits, we will write them as a single numeric value at the end.
		bool const processUnparsedBits = enumerators.empty() || (value != TEnum{});
		// The unprocessed bits will be written out as a single hexadecimal number (+2 for the '0x' prefix).
		constexpr std::size_t kUnprocessedBitsStringLength = 2 + (euclideanDiv(sizeof(UnderlyingType) * CHAR_BIT, std::size_t(4)) + (euclideanMod(sizeof(UnderlyingType) * CHAR_BIT, std::size_t(4)) > 0 ? 1 : 0));
		if (processUnparsedBits)
		{
			totalLength += detail_serialization::kBitMaskEnumeratorSeparatorOutput.GetLength() + kUnprocessedBitsStringLength;
		}

		if (totalLength > 0)
		{
			// Remove the extra separator we added.
			totalLength -= detail_serialization::kBitMaskEnumeratorSeparatorOutput.GetLength();
		}

		std::string stringValue;
		stringValue.reserve(totalLength);
		if (!enumerators.empty())
		{
			std::size_t i = enumerators.size() - 1;
			ConstStringView const& enumerator = enumerators[i];
			stringValue.append(enumerator.GetData(), enumerator.GetLength());
			for (; i > 0;)
			{
				--i;
				ConstStringView const& current = enumerators[i];
				stringValue.append(detail_serialization::kBitMaskEnumeratorSeparatorOutput.GetData(), detail_serialization::kBitMaskEnumeratorSeparatorOutput.GetLength());
				stringValue.append(current.GetData(), current.GetLength());
			}
		}

		if (processUnparsedBits)
		{
			if (!stringValue.empty())
			{
				stringValue.append(detail_serialization::kBitMaskEnumeratorSeparatorOutput.GetData(), detail_serialization::kBitMaskEnumeratorSeparatorOutput.GetLength());
			}

			std::size_t const offset = stringValue.size();
			stringValue.resize(totalLength);

			StringView stringView{ stringValue.data() + offset, kUnprocessedBitsStringLength };
			if (!numberToString<ENumberToStringFormat::Hex>(stringView, detail_serialization::toCorrectedUnderlyingValue(value)))
			{
				// Conversion failed.
				ConstStringView const typeName = TypeId::Of<BitMask<TEnum>>().ToString();
				throw RuntimeError{
					formatString(
						"Failed to convert value of bitmask type '" KM_FMT_STRINGVIEW "' to string; the underlying value '%lld' could not be converted to string.",
						KM_FMTARG_STRINGVIEW(typeName),
						static_cast<long long>(value)
					)
				};
			}

			// Make the string match the size of the actual data.
			stringValue.resize(offset + stringView.GetLength());
		}

		t_archive(stringValue);
	}
}

template<typename TEnum>
void restore(IArchive& t_archive, BitMask<TEnum>& t_object)
{
	if (t_archive.IsRaw())
	{
		// For raw archives, serialize the underlying value.
		auto value = static_cast<std::underlying_type_t<TEnum>>(t_object);
		t_archive(value);
		t_object = static_cast<TEnum>(value);
	}
	else
	{
		using UnderlyingType = detail_serialization::CorrectedUnderlyingType<TEnum>;

		// Parse the bitmask string and convert it to the corresponding value.
		std::string stringValue;
		t_archive(stringValue);

		// Tokenize the string using the bitmask enumerator separator.
		std::unordered_set<ConstStringView> enumerators;
		std::size_t currentOffset = 0;
		std::size_t const stringLength = stringValue.length();
		while (currentOffset < stringLength)
		{
			std::size_t nextOffset = stringValue.find(detail_serialization::kBitMaskEnumeratorSeparatorInput.GetData(), currentOffset, detail_serialization::kBitMaskEnumeratorSeparatorInput.GetLength());
			if (nextOffset == std::string::npos)
			{
				nextOffset = stringLength;
			}
			enumerators.emplace(trim(ConstStringView{ stringValue.data() + currentOffset, nextOffset - currentOffset }));
			currentOffset = nextOffset + detail_serialization::kBitMaskEnumeratorSeparatorInput.GetSize();
		}

		EnumeratorProviderProxy<TEnum> const provider;
		TEnum value = provider.NamesToValue(enumerators);

		// If there are enumerators that haven't been processed, then try to parse them as numbers.
		for (ConstStringView unprocessedEnumerator : enumerators)
		{
			// The string is not an enumerator name; treat it as the underlying value.
			UnderlyingType parsedValue{};
			if (!stringToNumber(unprocessedEnumerator, parsedValue))
			{
				// Parsing failed.
				ConstStringView const trimmedValue = trim(stringValue);
				ConstStringView const typeName = TypeId::Of<BitMask<TEnum>>().ToString();
				throw RuntimeError{
					formatString(
						"Failed to parse flag string '" KM_FMT_STRINGVIEW "' for bitmask type '" KM_FMT_STRINGVIEW "'; the enumerator '" KM_FMT_STRINGVIEW "' is not recognized.",
						KM_FMTARG_STRINGVIEW(trimmedValue),
						KM_FMTARG_STRINGVIEW(typeName),
						KM_FMTARG_STRINGVIEW(unprocessedEnumerator)
					)
				};
			}

			// Combine it with the previous results.
			value = static_cast<TEnum>(detail_serialization::toCorrectedUnderlyingValue(value) | parsedValue);
		}

		t_object = value;
	}
}
}
