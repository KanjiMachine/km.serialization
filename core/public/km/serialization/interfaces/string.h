//!
//! \file   km/serialization/interfaces/string.h
//! \author KanjiMachine
//! \brief  String serialization.
//!

#pragma once

// C++
#include <cstddef>
#include <string>

// km.common
#include <km/platform.h>

#include "../traits.h"

namespace km::serialization
{

//! \brief Available features for string serialization.
enum class string_feature
{
	//! \brief No additional features.
	none = 0,
	//! \brief The string requires the archive to serialize size information.
	include_size = bit(0)
};
KM_DEFINE_BIT_MASK_TYPE(string_features, (string_feature))

//! \brief Base interface for serialization of string types.
//! \tparam T The string's char type.
template<typename T, typename Traits = std::char_traits<T>>
class basic_string
{
	static_assert(!std::is_reference_v<T> && std::is_same_v<std::remove_cv_t<T>, T>, "km::serialization::basic_string: T cannot be cvr-qualified.");

public:
	using char_type = T;
	using char_traits = Traits;

public:
	virtual ~basic_string();

	//! \brief Check whether size information should be serialized or not.
	//! \return true if the size should be serialized; false otherwise.
	bool include_size() const noexcept;

	//! \brief Get the length of the string.
	//! \details This method is the same as get_length().
	//! \return The length of the string.
	std::size_t get_size() const noexcept;

	//! \brief Get the length of the string.
	//! \return The length of the string.
	virtual std::size_t get_length() const noexcept = 0;

	//! \brief Resize the string.
	//! \details This method will be called ONLY during input serialization if size info is included and the restored size doesn't match the current size.
	//! If the string cannot be resized to the specified size (e.g. operation not supported), then the method MUST throw an appropriate serialization exception.
	//! \param t_new_size The new size of the string.
	virtual void resize(std::size_t t_new_size) = 0;

	//! \brief Access the string data.
	//! \details If it's not possible to modify the string, then a serialization exception must be thrown.
	//! \return A pointer to the beginning of the string data.
	virtual char_type* get_data() = 0;

	//! \brief Access the string data.
	//! \return A const pointer to the beginning of the string data.
	char_type const* get_data() const;

	//! \brief Access the string data.
	//! \return A const pointer to the beginning of the string data.
	virtual char_type const* get_const_data() const noexcept = 0;

protected:
	//! \brief Initialize the string interface with the given features.
	//! \param t_features The string's features.
	explicit basic_string(string_features t_features) noexcept;

private:
	string_features m_features;
};

//! \brief Interface for string serialization.
//! \details The string's encoding is assumed to be UTF-8.
using string = basic_string<char>;

//! \brief Interface for wide string serialization.
//! \details The string's encoding is assumed to be either UCS-2 or UTF-32, depending on the size of wchar_t (32 bits: UTF-32; 16 bits: UCS-2).
using wstring = basic_string<wchar_t>;

#if KM_HAS_CHAR8
//! \brief Interface for UTF-8 string serialization.
using u8string = basic_string<char8_t>;
#endif

//! \brief Interface for UTF-16 string serialization.
using u16string = basic_string<char16_t>;

//! \brief Interface for UTF-32 string serialization.
using u32string = basic_string<char32_t>;

//! \brief Fallback serialization function used if the archive doesn't handle the string interface.
//! \details The string will be serialized as a generic container (km::serialization::container).
//! \param t_archive The archive to serialize through.
//! \param t_object The string object to serialize.
template<typename T, typename Traits>
void serialize(archive& t_archive, basic_string<T, Traits>& t_object);

}

template<typename T, typename Traits>
KM_SERIALIZATION_DISABLE_CONST_TEMPLATE((km::serialization::basic_string<T, Traits>))

#include "string.inl"
