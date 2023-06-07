//!
//! @file   KM/Serialization/Types/Enum.h
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for enumeration types.
//!

#pragma once

// KM.Common
#include <KM/StringView.h>

// KM.TypeId
#include <KM/TypeId.h>

// C++
#include <cstddef>
#include <memory>
#include <optional>
#include <type_traits>
#include <unordered_set>
#include <vector>

namespace km::serialization
{
struct IArchive;
}

//! @brief Begin an enumerator declaration block for a specific enum type.
//! The block can contain any number of KM_SERIALIZATION_ENUMERATOR() calls, and MUST be closed by KM_SERIALIZATION_ENUMERATION_END()
//! The enumerator declaration block registers an enumerator provider for the enum type with a priority of km::serialization::kDefaultEnumProviderPriority.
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

namespace km::serialization
{
//! @brief The priority used by enum providers registered with KM_SERIALIZATION_ENUMERATION_BEGIN().
static constexpr std::size_t kDefaultEnumProviderPriority = 1;

//! @brief Struct describing an enumerator.
struct EnumeratorInfo
{
	//! @brief The value of the enumerator; it points to a value of the enumerator's type.
	void const* pValue = nullptr;
	//! @brief The name of the enumerator; it must be a valid C identifier.
	ConstStringView name;

	//! @brief Check if this object contains valid information.
	//! In order to be valid, the pointer must be valid and the name must be a valid C identifier.
	//! @return true if it's valid; false otherwise.
	KM_SERIALIZATION_API bool IsValid() const;
};

//! @brief Interface for enumerator providers.
//! It provides information about registered enumerators for a specific enum type.
struct IEnumeratorProvider
{
	virtual ~IEnumeratorProvider() noexcept;

	//! @brief Get the number of registered enumerators.
	//! @return The number of registered enumerators.
	virtual std::size_t GetEnumeratorsCount() const noexcept = 0;

	//! @brief Get information about a specific registered enumerator.
	//! @param t_index The index of the enumerator info to get.
	//! @return A valid enumerator info on success; an invalid info otherwise.
	virtual EnumeratorInfo GetEnumeratorInfo(std::size_t t_index) const noexcept = 0;
};

//! @brief Base non-templated class used by EnumeratorProviderProxy.
//! It provides shared functionality.
class EnumeratorProviderProxyFeatures
{
protected:
	EnumeratorProviderProxyFeatures() noexcept;

	//! @brief Get the enumerator provider for the given enumeration type.
	//! @param t_enumTypeId The type ID of the enumeration type.
	//! @return A pointer to the corresponding enumerator provider on success; nullptr otherwise.
	KM_SERIALIZATION_API IEnumeratorProvider const* QueryProvider(TypeId t_enumTypeId) noexcept;
};

//! @brief Proxy class that provides a safe typed API to interact with enumerator providers.
//! @tparam T The enum type.
template<typename T, typename = std::enable_if_t<std::is_enum_v<T>>>
class EnumeratorProviderProxy : protected EnumeratorProviderProxyFeatures
{
public:
	EnumeratorProviderProxy() noexcept;

	//! @brief Get the enumerator name from its value.
	//! @param t_value The enumerator value to map.
	//! @return The corresponding name if t_value is a registered enumerator; an empty string otherwise.
	ConstStringView ValueToName(T t_value) const noexcept;

	//! @brief Get the enumerator value from its name.
	//! @param t_name The enumerator name to map.
	//! @return An optional containing the corresponding value if t_name is a registered enumerator; an empty optional otherwise.
	std::optional<T> NameToValue(ConstStringView t_name) const noexcept;

	//! @brief Split a bitmask enum value into its enumerators.
	//! @param t_value The bitmask enum value to parse; the processed bits will be unset.
	//! @return A vector containing the recognized enumerators, starting from the last registered one to the first.
	std::vector<ConstStringView> ValueToNames(T& t_value) const;

	//! @brief Parse a list of enumerator names corresponding to bit flags and convert them to the corresponding enum value.
	//! @param t_names The list of enumerator names to parse, as an unordered set (for fast lookup); recognized enumerators will be removed from the set.
	//! @return The combination of the parsed enumerators as a value of the enum type.
	T NamesToValue(std::unordered_set<ConstStringView>& t_names) const;

private:
	IEnumeratorProvider const* m_pProvider;
};

//! @brief Class that encapsulates the registration of an enumerator provider for a specific enum type.
class EnumeratorProviderRegistration
{
public:
	//! @brief Register a provider for an enum type.
	//! @tparam T The type for which the provider will be registered.
	//! @param t_pProvider The provider instance to register.
	//! @param t_priority The priority associated with the registration; if an existing registration with same or higher priority exists, then the registration will fail.
	template<typename T, typename = std::enable_if_t<std::is_enum_v<T>>>
	EnumeratorProviderRegistration(traits::type_identity<T>, std::unique_ptr<IEnumeratorProvider> t_pProvider, std::size_t t_priority);

	//! @brief Unregister the provider if previously registered.
	KM_SERIALIZATION_API ~EnumeratorProviderRegistration();

private:
	//! @brief Register a provider for an enum type.
	//! @param t_enumTypeId The ID of the enum type.
	//! @param t_pProvider The provider instance to register.
	//! @param t_priority The priority associated with the registration; if an existing registration with same or higher priority exists, then the registration will fail.
	KM_SERIALIZATION_API EnumeratorProviderRegistration(TypeId t_enumTypeId, std::unique_ptr<IEnumeratorProvider> t_pServer, std::size_t t_priority);

private:
	TypeId m_enumTypeId;
	std::size_t m_priority;
};

template<typename T, typename = std::enable_if_t<std::conjunction_v<std::is_enum<T>, std::negation<std::is_same<T, std::byte>>>>>
void save(IArchive& t_archive, T const& t_enumObject);

template<typename T, typename = std::enable_if_t<std::conjunction_v<std::is_enum<T>, std::negation<std::is_same<T, std::byte>>>>>
void restore(IArchive& t_archive, T& t_enumObject);
}

#include "Enum.inl"
