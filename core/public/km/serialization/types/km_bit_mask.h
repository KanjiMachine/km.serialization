//!
//! \file   km/serialization/types/km_bit_mask.h
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for km::bit_mask.
//!

#pragma once

// km.common
#include <km/bit_mask.h>

#include "enum.h"

namespace km::serialization
{
class archive;
}

namespace km::serialization
{

//! \brief Save a bit mask object.
//! \details For binary archives, bit mask values are serialized in the same way as the bit mask's underlying value type.
//! For non-binary archives, bit mask values are serialized as string, using the following logic:
//! - If there's a registered enumerator whose value exactly matches the bit mask's value, then the serialized string is the enumerator's name.
//! - Otherwise:
//!   - For each registered enumerator (in reverse order of registration) whose bits are also set in the bit mask's value, the enumerator's name is added to the list of "strings", and those bits are not considered anymore for further matches; enumerators with a value of 0 are ignored.
//!   - If there are still some bits set in the bit mask value, then the numeric representation of those bit is added to the list of "strings".
//!   - The serialized string is obtained by joining the list of "strings" using '|' as a separator; spaces might be inserted around the separator for formatting purpose.
//! \note This method participates in overload resolution for a bit mask type iff the default save function for enums participates in overload resolution for the bit mask's underlying enum type.
//! \param t_archive The archive to serialize through.
//! \param t_object The bit mask object to save.
template<typename T, std::enable_if_t<traits::is_default_serializable_enum_type_v<T>>* = nullptr>
void save(archive& t_archive, bit_mask<T> const& t_object);

//! \brief Restore a bit mask object.
//! \details The object must have been saved using the default save function for bit masks.
//! \note This method participates in overload resolution for a bit mask type iff the default restore function for enums participates in overload resolution for the bit mask's underlying enum type.
//! \param t_archive The archive to serialize through.
//! \param t_object The bit mask object to restore.
template<typename T, std::enable_if_t<traits::is_default_serializable_enum_type_v<T>>* = nullptr>
void restore(archive& t_archive, bit_mask<T>& t_object);

}

#include "km_bit_mask.inl"
