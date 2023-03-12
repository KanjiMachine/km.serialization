//!
//! @file   KM/Serialization/Interfaces/String.h
//! @author KanjiMachine
//! @brief  String serialization.
//!

#pragma once

#include "Block.h"
#include "../Traits.h"

// KM.Common
#include <KM/Platform.h>

// C++
#include <cstddef>
#include <string>

namespace km::serialization
{
//! @brief Base interface for serialization of string types.
//! @tparam TChar The string's char type.
template<typename TChar, typename TCharTraits = std::char_traits<TChar>>
struct IBasicString : IBlock<TChar>
{
	using Char = TChar;
	using CharTraits = TCharTraits;

	using EFeature = typename IBlock<TChar>::EFeature;
	using Features = typename IBlock<TChar>::Features;

	using IBlock<TChar>::IBlock;

	//! @brief Get the length of the string.
	//! @return The length of the string.
	std::size_t GetLength() const noexcept;
};

//! @brief Interface for string serialization.
using IString = IBasicString<char>;

//! @brief Interface for wide string serialization.
using IWString = IBasicString<wchar_t>;

#if KM_HAS_CHAR8
//! @brief Interface for UTF-8 string serialization.
using IU8String = IBasicString<char8_t>;
#endif

//! @brief Interface for UTF-16 string serialization.
using IU16String = IBasicString<char16_t>;

//! @brief Interface for UTF-32 string serialization.
using IU32String = IBasicString<char32_t>;
}

template<typename TChar, typename TCharTraits>
KM_SERIALIZATION_DISABLE_CONST_TEMPLATE((km::serialization::IBasicString<TChar, TCharTraits>))

#include "String.inl"
