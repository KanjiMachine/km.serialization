//!
//! @file   km/serialization/interfaces/string.h
//! @author KanjiMachine
//! @brief  String serialization.
//!

#pragma once

// C++
#include <cstddef>
#include <string>

// km.common
#include <km/platform.h>

#include "block.h"
#include "../traits.h"

namespace km::serialization
{

//! @brief Available features for string serialization.
using string_feature = block_feature;

using string_features = block_features;

//! @brief Base interface for serialization of string types.
//! @tparam T The string's char type.
template<typename T, typename Traits = std::char_traits<T>>
class basic_string : public block<T>
{
public:
	using char_type = T;
	using char_traits = Traits;

public:
	//! @brief Get the length of the string.
	//! @return The length of the string.
	std::size_t get_length() const noexcept;

protected:
	//! @brief Initialize the string interface with the given features.
	//! @param t_features The string's features.
	explicit basic_string(string_features t_features) noexcept;
};

//! @brief Interface for string serialization.
using string = basic_string<char>;

//! @brief Interface for wide string serialization.
using wstring = basic_string<wchar_t>;

#if KM_HAS_CHAR8
//! @brief Interface for UTF-8 string serialization.
using u8string = basic_string<char8_t>;
#endif

//! @brief Interface for UTF-16 string serialization.
using u16string = basic_string<char16_t>;

//! @brief Interface for UTF-32 string serialization.
using u32string = basic_string<char32_t>;

}

template<typename T, typename Traits>
KM_SERIALIZATION_DISABLE_CONST_TEMPLATE((km::serialization::basic_string<T, Traits>))

#include "string.inl"
