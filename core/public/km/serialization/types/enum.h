//!
//! @file   km/serialization/types/enum.h
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for enumeration types.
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
#include <km/string_view.h>

// km.type_id
#include <km/type_id.h>

#include "../traits.h"

namespace km::serialization
{
class archive;
}

//! @brief Begin an enumerator declaration block for a specific enum type.
//! The block can contain any number of KM_SERIALIZATION_ENUMERATOR() calls, and MUST be closed by KM_SERIALIZATION_ENUMERATION_END()
//! The enumerator declaration block registers an enumerator provider for the enum type with a priority of km::serialization::default_enum_provider_priority.
//! @param T_ENUM_TYPE The enum type.
//! @see KM_SERIALIZATION_ENUMERATOR()
//! @see KM_SERIALIZATION_ENUMERATION_END()
#define KM_SERIALIZATION_ENUMERATION_BEGIN(T_ENUM_TYPE) \
	KM_SERIALIZATION_ENUMERATION_BEGIN_(T_ENUM_TYPE)

//! @brief Declare an enumerator in the current declaration block.
//! @param T_ENUMERATOR_VALUE The enumerator to use.
//! @param T_ENUMERATOR_NAME A string literal containing the name to use for the enumerator; the string must be a valid C identifier.
//! @see KM_SERIALIZATION_ENUMERATION_BEGIN()
#define KM_SERIALIZATION_ENUMERATOR(T_ENUMERATOR_VALUE, T_ENUMERATOR_NAME) \
	KM_SERIALIZATION_ENUMERATOR_(T_ENUMERATOR_VALUE, T_ENUMERATOR_NAME)

//! @brief End an enumerator declaration block.
//! @see KM_SERIALIZATION_ENUMERATION_BEGIN()
#define KM_SERIALIZATION_ENUMERATION_END() \
	KM_SERIALIZATION_ENUMERATION_END_()

//! @brief Macro that disables serialization via the default serialization function for a specific enum type.
//! Such types must define their own serialization function in order to be serializable.
#define KM_SERIALIZATION_DISABLE_DEFAULT_ENUM_SERIALIZATION(T_ENUM_TYPE) \
	KM_SERIALIZATION_DISABLE_DEFAULT_ENUM_SERIALIZATION_(T_ENUM_TYPE)

namespace km::serialization
{

namespace detail_enum
{

template<typename T>
struct allow_default_enum_serialization : std::true_type {};

}

namespace traits
{

//! @brief Trait class that tells if an enum type should be serialized using the default serialization function for enums or not.
//! By default, all the enum types use the default serialization function for enums.
//! Use KM_SERIALIZATION_DISABLE_DEFAULT_ENUM_SERIALIZATION() to disable it, then provide your own serialization function for the enum type.
//! @tparam T The type.
template<typename T>
struct is_default_serializable_enum_type : std::conjunction<
	std::is_enum<T>,
	detail_enum::allow_default_enum_serialization<remove_cvref_t<T>>
> {};

//! @brief Compile-time constant equal to true if the enum type should be serialized using the default serialization function for enums.
//! @tparam T The type.
template<typename T>
constexpr bool is_default_serializable_enum_type_v = is_default_serializable_enum_type<T>::value;

}

//! @brief The priority used by enum providers registered with KM_SERIALIZATION_ENUMERATION_BEGIN().
static constexpr std::size_t default_enum_provider_priority = 1000;

//! @brief Struct describing an enumerator.
struct enumerator_info
{
	//! @brief The value of the enumerator; it points to a value of the enumerator's type.
	void const* value = nullptr;

	//! @brief The name of the enumerator; it must be a valid C identifier.
	const_string_view name;

	//! @brief Check if this object contains valid information.
	//! In order to be valid, the pointer must be valid and the name must be a valid C identifier.
	//! @return true if it's valid; false otherwise.
	KM_SERIALIZATION_API bool is_valid() const;
};

//! @brief Interface for enumerator providers.
//! It provides information about registered enumerators for a specific enum type.
class enumerator_provider
{
public:
	virtual ~enumerator_provider() noexcept {}

	//! @brief Get the number of registered enumerators.
	//! @return The number of registered enumerators.
	virtual std::size_t get_enumerators_count() const noexcept = 0;

	//! @brief Get information about a specific registered enumerator.
	//! @param t_index The index of the enumerator info to get.
	//! @return A valid enumerator info on success; an invalid info otherwise.
	virtual enumerator_info get_enumerator_info(std::size_t t_index) const noexcept = 0;
};

//! @brief Proxy class that provides a safe typed API to interact with enumerator providers.
//! @tparam T The enum type.
template<typename T, typename = std::enable_if_t<std::is_enum_v<T>>>
class enumerator_provider_proxy
{
public:
	enumerator_provider_proxy() noexcept;

	//! @brief Get the enumerator name from its value.
	//! @param t_value The enumerator value to map.
	//! @return The corresponding name if t_value is a registered enumerator; an empty string otherwise.
	const_string_view value_to_name(T t_value) const noexcept;

	//! @brief Get the enumerator value from its name.
	//! @param t_name The enumerator name to map.
	//! @return An optional containing the corresponding value if t_name is a registered enumerator; an empty optional otherwise.
	std::optional<T> name_to_value(const_string_view t_name) const noexcept;

	//! @brief Split a bitmask enum value into its enumerators.
	//! @param t_value The bitmask enum value to parse; the processed bits will be unset.
	//! @return A vector containing the recognized enumerators, starting from the last registered one to the first.
	std::vector<const_string_view> value_to_names(T& t_value) const;

	//! @brief Parse a list of enumerator names corresponding to bit flags and convert them to the corresponding enum value.
	//! @param t_names The list of enumerator names to parse, as an unordered set (for fast lookup); recognized enumerators will be removed from the set.
	//! @return The combination of the parsed enumerators as a value of the enum type.
	T names_to_value(std::unordered_set<const_string_view>& t_names) const;

private:
	enumerator_provider const* m_provider;
};

//! @brief Class that encapsulates the registration of an enumerator provider for a specific enum type.
class enumerator_provider_registration
{
public:
	//! @brief Register a provider for an enum type.
	//! @tparam T The type for which the provider will be registered.
	//! @param t_provider The provider instance to register.
	//! @param t_priority The priority associated with the registration; if an existing registration with same or higher priority exists, then the registration will fail.
	template<typename T, typename = std::enable_if_t<std::is_enum_v<T>>>
	enumerator_provider_registration(traits::type_identity<T>, std::unique_ptr<enumerator_provider> t_provider, std::size_t t_priority);

	//! @brief Unregister the provider if previously registered.
	KM_SERIALIZATION_API ~enumerator_provider_registration();

private:
	//! @brief Register a provider for an enum type.
	//! @param t_enum_type_id The ID of the enum type.
	//! @param t_provider The provider instance to register.
	//! @param t_priority The priority associated with the registration; if an existing registration with same or higher priority exists, then the registration will fail.
	KM_SERIALIZATION_API enumerator_provider_registration(type_id t_enum_type_id, std::unique_ptr<enumerator_provider> t_provider, std::size_t t_priority);

private:
	type_id m_enum_type_id;
	std::size_t m_priority;
};

//! @brief Save an object of enumerated type.
//! For binary archives, enum values are serialized in the same way as the enum's underlying type.
//! For non-binary archives, enum values are serialized as string, using the following logic:
//! - If there's a registered enumerator whose value matches the enum object's value, then the name of the enumerator is used.
//! - Otherwise, the numeric representation of the enum object's value is used.
//! This method participates in overload resolution for any enum type unless explicitly disabled with KM_SERIALIZATION_DISABLE_DEFAULT_ENUM_SERIALIZATION().
//! @see km::serialization::enumerator_provider
//! @param t_archive The archive to serialize through.
//! @param t_object The enum object to save.
template<typename T, typename = std::enable_if_t<traits::is_default_serializable_enum_type_v<T>>>
void save(archive& t_archive, T const& t_object);

//! @brief Restore an object of enumerated type.
//! The object must have been saved using the default save function for enums.
//! This method participates in overload resolution for any enum type unless explicitly disabled with KM_SERIALIZATION_DISABLE_DEFAULT_ENUM_SERIALIZATION().
//! @param t_archive The archive to serialize through.
//! @param t_object The enum object to restore.
template<typename T, typename = std::enable_if_t<traits::is_default_serializable_enum_type_v<T>>>
void restore(archive& t_archive, T& t_object);

}

#include "enum.inl"
