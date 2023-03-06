//!
//! @file   KM/Serialization/Traits.h
//! @author KanjiMachine
//! @brief  Type traits for serializable types.
//!

#pragma once

// KM.Common
#include <KM/Traits.h>

// C++
#include <type_traits>

namespace km::serialization
{
struct IArchive;
}

namespace km::serialization
{
//! @brief Namespace class that contains all the serialization traits tests.
class Traits
{
	//! @brief Helper class used to detect functions that should accept an argument only as non-const reference, thus ignoring potential overloads with const reference.
	//! For some reason that I wasn't able to nail out, it's only required for arguments of member functions (when ADL is not used).
	//! Using this helper when ADL kicks in will break detection of templated functions where the argument we're forcing as non-const reference is dependent on a type parameter.
	//! @tparam T The type of the argument that should be accepted only as a non-const reference.
	template<typename T>
	struct ForceNonConstReference
	{
		operator T const&() = delete;
		operator T& ();
	};

public:
	//! @brief Trait class that tells whether a type provides a visible member serialize function or not.
	//! @tparam T The type to check.
	template<typename T, typename = void>
	struct HasMemberSerialize : std::false_type
	{
	};

	template<typename T>
	struct HasMemberSerialize<T, std::enable_if_t<std::is_same_v<decltype(std::declval<std::remove_const_t<std::remove_reference_t<T>>&>().Serialize(ForceNonConstReference<IArchive>{})), bool>>> : std::true_type
	{
	};

	//! @brief Trait class that tells whether a type has a non-member serialize function or not.
	//! @tparam T The type to check.
	template<typename T, typename = void>
	struct HasFunctionSerialize : std::false_type
	{
	};

	template<typename T>
	struct HasFunctionSerialize<T, std::enable_if_t<std::is_same_v<decltype(serialize(std::declval<IArchive&>(), std::declval<std::remove_const_t<std::remove_reference_t<T>>&>())), bool>>> : std::true_type
	{
	};

	//! @brief Trait class that tells whether a type provides a visible member save function or not.
	//! @tparam T The type to check.
	template<typename T, typename = void>
	struct HasMemberSave : std::false_type
	{
	};

	template<typename T>
	struct HasMemberSave<T, std::enable_if_t<std::is_same_v<decltype(std::declval<std::add_const_t<std::remove_reference_t<T>>&>().Save(ForceNonConstReference<IArchive>{})), bool>>> : std::true_type
	{
	};

	//! @brief Trait class that tells whether a type has a non-member save function or not.
	//! @tparam T The type to check.
	template<typename T, typename = void>
	struct HasFunctionSave : std::false_type
	{
	};

	template<typename T>
	struct HasFunctionSave<T, std::enable_if_t<std::is_same_v<decltype(save(std::declval<IArchive&>(), std::declval<std::add_const_t<std::remove_reference_t<T>>&>())), bool>>> : std::true_type
	{
	};

	//! @brief Trait class that tells whether a type provides a visible member restore function or not.
	//! @tparam T The type to check.
	template<typename T, typename = void>
	struct HasMemberRestore : std::false_type
	{
	};

	template<typename T>
	struct HasMemberRestore<T, std::enable_if_t<std::is_same_v<decltype(std::declval<std::remove_const_t<std::remove_reference_t<T>>&>().Restore(ForceNonConstReference<IArchive>{})), bool>>> : std::true_type
	{
	};

	//! @brief Trait class that tells whether a type has a non-member restore function or not.
	//! @tparam T The type to check.
	template<typename T, typename = void>
	struct HasFunctionRestore : std::false_type
	{
	};

	template<typename T>
	struct HasFunctionRestore<T, std::enable_if_t<std::is_same_v<decltype(restore(std::declval<IArchive&>(), std::declval<std::remove_const_t<std::remove_reference_t<T>>&>())), bool>>> : std::true_type
	{
	};

	//! @brief Trait class that tells whether a type is serializable or not.
	//! The following combinations are allowed:
	//! - Only one between member and non-member serialize function;
	//! - Only one between member and non-member save function, and only one between member and non-member restore function.
	//! @tparam T The type to check.
	template<typename T>
	struct IsSerializable : std::bool_constant <
		((int(HasMemberSerialize<T>::value) + int(HasFunctionSerialize<T>::value)) < 2) &&
		((int(HasMemberSave<T>::value) + int(HasFunctionSave<T>::value)) < 2) &&
		((int(HasMemberRestore<T>::value) + int(HasFunctionRestore<T>::value)) < 2) &&
		km::traits::kOnlyOne<
			std::disjunction<
				HasMemberSerialize<T>,
				HasFunctionSerialize<T>
			>,
			std::conjunction<
				std::disjunction<
					HasMemberSave<T>,
					HasFunctionSave<T>
				>,
				std::disjunction<
					HasMemberRestore<T>,
					HasFunctionRestore<T>
				>
			>
		>
	>
	{
	};
};

namespace traits
{
//! @brief Boolean trait that tells whether a type provides a visible member serialize function or not.
//! @tparam T The type to check.
template<typename T>
constexpr bool kHasMemberSerialize = Traits::HasMemberSerialize<T>::value;

//! @brief Boolean trait that tells whether a type has a non-member serialize function or not.
//! @tparam T The type to check.
template<typename T>
constexpr bool kHasFunctionSerialize = Traits::HasFunctionSerialize<T>::value;

//! @brief Boolean trait that tells whether a type provides a visible member save function or not.
//! @tparam T The type to check.
template<typename T>
constexpr bool kHasMemberSave = Traits::HasMemberSave<T>::value;

//! @brief Boolean trait that tells whether a type has a non-member save function or not.
//! @tparam T The type to check.
template<typename T>
constexpr bool kHasFunctionSave = Traits::HasFunctionSave<T>::value;

//! @brief Boolean trait that tells whether a type provides a visible member restore function or not.
//! @tparam T The type to check.
template<typename T>
constexpr bool kHasMemberRestore = Traits::HasMemberRestore<T>::value;

//! @brief Boolean trait that tells whether a type has a non-member restore function or not.
//! @tparam T The type to check.
template<typename T>
constexpr bool kHasFunctionRestore = Traits::HasFunctionRestore<T>::value;

//! @brief Boolean trait that tells whether a type is serializable or not.
//! @tparam T The type to check.
template<typename T>
constexpr bool kIsSerializable = Traits::IsSerializable<T>::value;
}
}

#include "Traits.inl"
