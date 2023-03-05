//!
//! @file   KM/Serialization/IString.h
//! @author KanjiMachine
//! @brief  String serialization.
//!

#pragma once

#include "PrimitiveTypes.h"

// KM.Common
#include <KM/BitMask.h>
#include <KM/Platform.h>

// C++
#include <cstddef>
#include <string>

namespace km::serialization
{
//! @brief Interface for string serialization.
//! This is a primitive serializable type; archives are required to handle it directly in order to support serialization of strings.
//! @tparam TChar The char type.
//! @tparam TCharTraits The char type's traits.
template<typename TChar, typename TCharTraits = std::char_traits<TChar>>
struct IBasicString
{
	using CharType = TChar;
	using CharTraits = TCharTraits;

	virtual ~IBasicString() noexcept {}

	//! @brief Access the beginning of the string.
	//! @return A pointer to the beginning of the string.
	virtual CharType* GetData() const noexcept = 0;

	//! @brief Get the length of the string.
	//! @return The length of the string.
	virtual std::size_t GetLength() const noexcept = 0;

	//! @brief Resize the string.
	//! Even if this function returns true, don't assume that the size of the string has been set correctly (there might be limitations); always use the value returned by GetLength().
	//! Implementations are not required to support this operation (e.g. string views cannot be resized).
	//! @param t_newSize The new size.
	//! @return true if the operation is supported; false otherwise.
	virtual bool Resize(std::size_t t_newSize) = 0;
};

using IString = IBasicString<char>;
using IWString = IBasicString<wchar_t>;
#if KM_HAS_CHAR8
using IU8String = IBasicString<char8_t>;
#endif
using IU16String = IBasicString<char16_t>;
using IU32String = IBasicString<char32_t>;
}

KM_SERIALIZATION_PRIMITIVE_TYPE(km::serialization::IString)
KM_SERIALIZATION_PRIMITIVE_TYPE(km::serialization::IWString)
#if KM_HAS_CHAR8
KM_SERIALIZATION_PRIMITIVE_TYPE(km::serialization::IU8String)
#endif
KM_SERIALIZATION_PRIMITIVE_TYPE(km::serialization::IU16String)
KM_SERIALIZATION_PRIMITIVE_TYPE(km::serialization::IU32String)
