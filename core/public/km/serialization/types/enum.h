//!
//! \file   km/serialization/types/enum.h
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for enumeration types.
//!

#pragma once

// C++
#include <cstddef>
#include <memory>
#include <optional>
#include <type_traits>
#include <unordered_set>
#include <vector>

// km.common
#include <km/macro_utils.h>
#include <km/string_view.h>

// km.type_id
#include <km/type_id.h>

#include "../traits.h"

namespace km::serialization
{
class archive;
}

//! \brief Begin an enumerator declaration block for a specific enum type.
//! \details The block can contain any number of KM_SERIALIZATION_ENUMERATOR() calls, and MUST be closed by KM_SERIALIZATION_ENUMERATION_END()
//! The enumerator declaration block registers an enumerator provider for the enum type with a priority of km::serialization::default_enum_provider_priority.
//! \param T_ENUM_TYPE The enum type; it must be wrapped with an additional pair of parenthesis.
//! \sa KM_SERIALIZATION_ENUMERATOR()
//! \sa KM_SERIALIZATION_ENUMERATION_END()
#define KM_SERIALIZATION_ENUMERATION_BEGIN(T_ENUM_TYPE) \
	KM_SERIALIZATION_ENUMERATION_BEGIN_(T_ENUM_TYPE)

//! \brief Declare an enumerator in the current declaration block.
//! \param T_ENUMERATOR_VALUE The enumerator to use; it must be wrapped with an additional pair of parenthesis.
//! \param T_ENUMERATOR_NAME A string literal containing the name to use for the enumerator; the string must be a valid C identifier.
//! \sa KM_SERIALIZATION_ENUMERATION_BEGIN()
#define KM_SERIALIZATION_ENUMERATOR(T_ENUMERATOR_VALUE, T_ENUMERATOR_NAME) \
	KM_SERIALIZATION_ENUMERATOR_(T_ENUMERATOR_VALUE, T_ENUMERATOR_NAME)

//! \brief End an enumerator declaration block.
//! \sa KM_SERIALIZATION_ENUMERATION_BEGIN()
#define KM_SERIALIZATION_ENUMERATION_END() \
	KM_SERIALIZATION_ENUMERATION_END_()

//! \brief Macro that disables serialization via the default serialization function for a specific enum type.
//! \details Such types must define their own serialization function in order to be serializable.
//! \param T_ENUM_TYPE The enum type; it must be wrapped with an additional pair of parenthesis.
#define KM_SERIALIZATION_DISABLE_DEFAULT_ENUM_SERIALIZATION(T_ENUM_TYPE) \
	KM_SERIALIZATION_DISABLE_DEFAULT_ENUM_SERIALIZATION_(T_ENUM_TYPE)

namespace km::serialization
{

namespace detail_enum
{

template<typename T>
struct allow_default_enum_serialization : std::true_type {};

}

inline namespace traits
{

//! \brief Trait class that tells if an enum type should be serialized using the default serialization function for enums or not.
//! \details By default, all the enum types use the default serialization function for enums.
//! Use KM_SERIALIZATION_DISABLE_DEFAULT_ENUM_SERIALIZATION() to disable it, then provide your own serialization function for the enum type.
//! \tparam T The type.
template<typename T>
struct is_default_serializable_enum_type : std::conjunction<
	std::is_enum<T>,
	detail_enum::allow_default_enum_serialization<remove_cvref_t<T>>
> {};

//! \brief Compile-time constant equal to true if the enum type should be serialized using the default serialization function for enums.
//! \tparam T The type.
template<typename T>
constexpr bool is_default_serializable_enum_type_v = is_default_serializable_enum_type<T>::value;

}

//! \brief Enumerator provider.
//! \details It provides information about enumerators (name and value) for a specific enumeration type.
class enumerator_provider
{
	KM_NO_MOVE(enumerator_provider)

public:
	explicit enumerator_provider() noexcept = default;
	virtual ~enumerator_provider() = default;

	//! \brief Get the number of enumerators.
	//! \return The number of enumerators.
	virtual std::size_t get_enumerators_count() const noexcept = 0;

	//! \brief Get the name of an enumerator.
	//! \param t_index The enumerator's index.
	//! \return The enumerator's name.
	virtual const_string_view get_enumerator_name(std::size_t t_index) const = 0;

	//! \brief Get the value of an enumerator.
	//! \param t_index The enumerator's index.
	//! \param t_out_value Pointer to a value of enumeration type to copy-assign with the enumerator's value.
	virtual void get_enumerator_value(std::size_t t_index, void* t_out_value) const = 0;
};

//! \brief The priority used by enum providers registered with KM_SERIALIZATION_ENUMERATION_BEGIN().
static std::size_t constexpr default_enum_provider_priority = 1000;

//! \brief Find the enumerator provider for the enum type.
//! \param t_enum_type_id The enum type ID.
//! \return A pointer to the enum type's enumerator provider on success; nullptr otherwise.
KM_SERIALIZATION_API enumerator_provider const* find_enumerator_provider(type_id t_enum_type_id) noexcept;

//! \brief Register an enumerator provider for an enum type.
//! \details Ownership of the provider is not transferred.
//! \param t_enum_type_id The enum type ID.
//! \param t_priority The provider's priority; if another provider with higher priority is already registered, then registration will fail.
//! \param t_provider The provider to register.
//! \return true if the provider was registered; false otherwise.
KM_SERIALIZATION_API bool register_enumerator_provider(type_id t_enum_type_id, std::size_t t_priority, enumerator_provider const* t_provider);

//! \brief Unregister an enumerator provider previously registered.
//! \param t_enum_type_id The enum type ID.
//! \param t_provider The provider previously registered.
KM_SERIALIZATION_API void unregister_enumerator_provider(type_id t_enum_type_id, enumerator_provider const* t_provider);

//! \brief Save an object of enumerated type.
//! \details For binary archives, enum values are serialized in the same way as the enum's underlying type.
//! For non-binary archives, enum values are serialized as string, using the following logic:
//! - If there's a registered enumerator whose value matches the enum object's value, then the name of the enumerator is used.
//! - Otherwise, the numeric representation of the enum object's value is used.
//! This method participates in overload resolution for any enum type unless explicitly disabled with KM_SERIALIZATION_DISABLE_DEFAULT_ENUM_SERIALIZATION().
//! \sa km::serialization::enumerator_provider
//! \param t_archive The archive to serialize through.
//! \param t_object The enum object to save.
template<typename T, std::enable_if_t<is_default_serializable_enum_type_v<T>>* = nullptr>
void save(archive& t_archive, T const& t_object);

//! \brief Restore an object of enumerated type.
//! \details The object must have been saved using the default save function for enums.
//! This method participates in overload resolution for any enum type unless explicitly disabled with KM_SERIALIZATION_DISABLE_DEFAULT_ENUM_SERIALIZATION().
//! \param t_archive The archive to serialize through.
//! \param t_object The enum object to restore.
template<typename T, std::enable_if_t<is_default_serializable_enum_type_v<T>>* = nullptr>
void restore(archive& t_archive, T& t_object);

}

#include "enum.inl"
