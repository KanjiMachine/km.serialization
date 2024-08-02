//!
//! \file   km/serialization/primitive_types.h
//! \author KanjiMachine
//! \brief  Primitive serializable types.
//!

#pragma once

#include "error.h"

// C++
#include <cstddef>

// km.common
#include <km/macro_utils.h>
#include <km/platform.h>

namespace km::serialization
{
class archive;
}

//! \brief Define an existing type as primitive serializable.
//! \details Primitive serializable types don't provide a custom serialization function and are expected to be handled directly by archives.
//! This macro must be used only in the global namespace.
//! \param T_TYPE The type to define as primitive serializable; it must be wrapped in an additional pair of parenthesis; incomplete types are allowed.
#define KM_SERIALIZATION_PRIMITIVE_TYPE(T_TYPE) \
	KM_SERIALIZATION_PRIMITIVE_TYPE_IMPL_WRAP_(T_TYPE, KM_UNPACK T_TYPE)

#define KM_SERIALIZATION_PRIMITIVE_TYPE_IMPL_WRAP_(T_TYPE, ...) \
	KM_SERIALIZATION_PRIMITIVE_TYPE_IMPL_(T_TYPE, __VA_ARGS__)

#define KM_SERIALIZATION_PRIMITIVE_TYPE_IMPL_(T_TYPE, ...) \
	namespace km::serialization \
	{ \
		inline void serialize(archive& t_archive, KM_UNPACK T_TYPE&) \
		{ \
			throw logic_error{ t_archive, "Primitive type '" #__VA_ARGS__ "' is not handled by the archive." }; \
		} \
	}

KM_SERIALIZATION_PRIMITIVE_TYPE((signed int))
KM_SERIALIZATION_PRIMITIVE_TYPE((signed char))
KM_SERIALIZATION_PRIMITIVE_TYPE((signed short int))
KM_SERIALIZATION_PRIMITIVE_TYPE((signed long int))
KM_SERIALIZATION_PRIMITIVE_TYPE((signed long long int))
KM_SERIALIZATION_PRIMITIVE_TYPE((unsigned int))
KM_SERIALIZATION_PRIMITIVE_TYPE((unsigned char))
KM_SERIALIZATION_PRIMITIVE_TYPE((unsigned short int))
KM_SERIALIZATION_PRIMITIVE_TYPE((unsigned long int))
KM_SERIALIZATION_PRIMITIVE_TYPE((unsigned long long int))
KM_SERIALIZATION_PRIMITIVE_TYPE((float))
KM_SERIALIZATION_PRIMITIVE_TYPE((double))
KM_SERIALIZATION_PRIMITIVE_TYPE((long double))
KM_SERIALIZATION_PRIMITIVE_TYPE((bool))
KM_SERIALIZATION_PRIMITIVE_TYPE((char))
KM_SERIALIZATION_PRIMITIVE_TYPE((wchar_t))
#if KM_HAS_CHAR8
KM_SERIALIZATION_PRIMITIVE_TYPE((char8_t))
#endif
KM_SERIALIZATION_PRIMITIVE_TYPE((char16_t))
KM_SERIALIZATION_PRIMITIVE_TYPE((char32_t))
KM_SERIALIZATION_PRIMITIVE_TYPE((std::byte))
