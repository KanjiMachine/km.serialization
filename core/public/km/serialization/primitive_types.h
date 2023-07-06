//!
//! @file   km/serialization/primitive_types.h
//! @author KanjiMachine
//! @brief  Primitive serializable types.
//!

#pragma once

#include "error.h"

// KM.Common
#include <KM/Platform.h>

// C++
#include <cstddef>

namespace km::serialization
{
struct IArchive;
}

//! @brief Define an existing type as primitive serializable.
//! Primitive serializable types don't provide a custom serialization function and are expected to be handled directly by archives.
//! This macro defines the type as serializable for the purpose of IArchive, and it must be used only in the global namespace.
//! @param T_TYPE The type to define as primitive serializable; incomplete types are allowed.
#define KM_SERIALIZATION_PRIMITIVE_TYPE(T_TYPE) \
	namespace km::serialization { inline void serialize(IArchive&, T_TYPE&) { throw LogicError{ "Primitive type '" #T_TYPE "' is not handled by the archive." }; } }

KM_SERIALIZATION_PRIMITIVE_TYPE(signed int)
KM_SERIALIZATION_PRIMITIVE_TYPE(signed char)
KM_SERIALIZATION_PRIMITIVE_TYPE(signed short int)
KM_SERIALIZATION_PRIMITIVE_TYPE(signed long int)
KM_SERIALIZATION_PRIMITIVE_TYPE(signed long long int)
KM_SERIALIZATION_PRIMITIVE_TYPE(unsigned int)
KM_SERIALIZATION_PRIMITIVE_TYPE(unsigned char)
KM_SERIALIZATION_PRIMITIVE_TYPE(unsigned short int)
KM_SERIALIZATION_PRIMITIVE_TYPE(unsigned long int)
KM_SERIALIZATION_PRIMITIVE_TYPE(unsigned long long int)
KM_SERIALIZATION_PRIMITIVE_TYPE(float)
KM_SERIALIZATION_PRIMITIVE_TYPE(double)
KM_SERIALIZATION_PRIMITIVE_TYPE(long double)
KM_SERIALIZATION_PRIMITIVE_TYPE(bool)
KM_SERIALIZATION_PRIMITIVE_TYPE(char)
KM_SERIALIZATION_PRIMITIVE_TYPE(wchar_t)
#if KM_HAS_CHAR8
KM_SERIALIZATION_PRIMITIVE_TYPE(char8_t)
#endif
KM_SERIALIZATION_PRIMITIVE_TYPE(char16_t)
KM_SERIALIZATION_PRIMITIVE_TYPE(char32_t)
KM_SERIALIZATION_PRIMITIVE_TYPE(std::byte)
