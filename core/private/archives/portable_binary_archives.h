//!
//! \file   archives/portable_binary_archives.h
//! \author KanjiMachine
//! \brief  Implementation details shared by portable binary archives implementations.
//!

#pragma once

// C++
#include <cstdint>

// km.common
#include <km/endian.h>
#include <km/platform.h>
#include <km/traits.h>

#include "stack_frame.h"
#include "traits.h"

#if CHAR_BIT != 8
#error "Portable binary archives require a platform with 8-bit bytes."
#endif

#if !KM_HAS_UINT8 || !KM_HAS_UINT16 || !KM_HAS_UINT32
#error "Portable binary archives require 8-bit, 16-bit and 32-bit fixed-width integer types, but the target platform doesn't define all of them."
#endif

namespace km::serialization::detail_portable_binary_archives
{

//! \brief Trait class that provides the fixed-size integer type that will be used for a specific char type.
//! \tparam T The type to check.
template<typename T>
struct char_fixed_size_type {};

template<>
struct char_fixed_size_type<char> : traits::type_identity<std::uint8_t> {};

#if KM_HAS_CHAR8
template<>
struct char_fixed_size_type<char8_t> : traits::type_identity<std::uint8_t> {};
#endif

template<>
struct char_fixed_size_type<char16_t> : traits::type_identity<std::uint16_t> {};

template<>
struct char_fixed_size_type<char32_t> : traits::type_identity<std::uint32_t> {};

//! \brief Typedef that provides the fixed-size integer type that will be used for a specific char type.
//! \tparam T The type to check.
template<typename T>
using char_fixed_size_type_t = typename char_fixed_size_type<T>::type;

//! \brief Write multi-byte values as little-endian.
constexpr endian multibyte_endian = endian::little;

//! \brief Fixed-width integer type used for serializing size values.
//! \details std::size_t could have a different bit size in different platforms, so it's not good for raw (binary) serialization.
//! Containe/string sizes usually fit a 32-bit integer, so we use std::uint32_t.
using size_t = std::uint32_t;

//! \brief Custom stack frame representing container elements.
class container_element_frame : public stack_frame
{
public:
	container_element_frame(archive& t_archive) noexcept :
		stack_frame{ t_archive },
		m_index{}
	{
	}

	void set_index(size_t t_index)
	{
		m_index = t_index;
	}

protected:
	// stack_frame
	virtual void append_frame_name(std::string& t_path) const override
	{
		t_path.append(format_string("[%zu]", static_cast<std::size_t>(m_index)));
	}
	// ~stack_frame

private:
	size_t m_index;
};

}
