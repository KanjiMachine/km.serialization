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

//! @brief Macro that disables serialization of const objects for a type.
//! Use this macro ONLY in the global namespace.
//! @param T_TYPE The type; incomplete types are allowed.
#define KM_SERIALIZATION_DISABLE_CONST(T_TYPE) KM_SERIALIZATION_DISABLE_CONST_(T_TYPE)

//! @brief Macro that disables serialization of const objects for a type.
//! This macro should be used if the type is a template; the macro should be preceded by a template declaration:
//!   template<typename T> KM_SERIALIZATION_DISABLE_CONST_TEMPLATE(MyClass, T)
//! Use this macro ONLY in the global namespace.
//! @param T_TYPE The type name, excluding its template parameters; incomplete types are allowed.
//! @param ... The template parameters.
#define KM_SERIALIZATION_DISABLE_CONST_TEMPLATE(T_TYPE, ...) KM_SERIALIZATION_DISABLE_CONST_TEMPLATE_(T_TYPE, __VA_ARGS__)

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

	//! @brief Helper boolean flag that determines which types can be serialized when const.
	//! @tparam T The type.
	template<typename T>
	static constexpr bool kAllowConst = true;

public:
	//! @brief Trait class that tells whether a type provides a visible member serialize function or not.
	//! @tparam T The type to check.
	template<typename T, typename = void>
	struct HasMemberSerialize : std::false_type
	{
	};

	template<typename T>
	struct HasMemberSerialize<T, std::enable_if_t<std::is_same_v<decltype(std::declval<std::remove_const_t<std::remove_reference_t<T>>&>().Serialize(ForceNonConstReference<IArchive>{})), void>>> : std::true_type
	{
	};

	//! @brief Trait class that tells whether a type has a non-member serialize function or not.
	//! @tparam T The type to check.
	template<typename T, typename = void>
	struct HasFunctionSerialize : std::false_type
	{
	};

	template<typename T>
	struct HasFunctionSerialize<T, std::enable_if_t<std::is_same_v<decltype(serialize(std::declval<IArchive&>(), std::declval<std::remove_const_t<std::remove_reference_t<T>>&>())), void>>> : std::true_type
	{
	};

	//! @brief Trait class that tells whether a type provides a visible member save function or not.
	//! @tparam T The type to check.
	template<typename T, typename = void>
	struct HasMemberSave : std::false_type
	{
	};

	template<typename T>
	struct HasMemberSave<T, std::enable_if_t<std::is_same_v<decltype(std::declval<std::add_const_t<std::remove_reference_t<T>>&>().Save(ForceNonConstReference<IArchive>{})), void>>> : std::true_type
	{
	};

	//! @brief Trait class that tells whether a type has a non-member save function or not.
	//! @tparam T The type to check.
	template<typename T, typename = void>
	struct HasFunctionSave : std::false_type
	{
	};

	template<typename T>
	struct HasFunctionSave<T, std::enable_if_t<std::is_same_v<decltype(save(std::declval<IArchive&>(), std::declval<std::add_const_t<std::remove_reference_t<T>>&>())), void>>> : std::true_type
	{
	};

	//! @brief Trait class that tells whether a type provides a visible member restore function or not.
	//! @tparam T The type to check.
	template<typename T, typename = void>
	struct HasMemberRestore : std::false_type
	{
	};

	template<typename T>
	struct HasMemberRestore<T, std::enable_if_t<std::is_same_v<decltype(std::declval<std::remove_const_t<std::remove_reference_t<T>>&>().Restore(ForceNonConstReference<IArchive>{})), void>>> : std::true_type
	{
	};

	//! @brief Trait class that tells whether a type has a non-member restore function or not.
	//! @tparam T The type to check.
	template<typename T, typename = void>
	struct HasFunctionRestore : std::false_type
	{
	};

	template<typename T>
	struct HasFunctionRestore<T, std::enable_if_t<std::is_same_v<decltype(restore(std::declval<IArchive&>(), std::declval<std::remove_const_t<std::remove_reference_t<T>>&>())), void>>> : std::true_type
	{
	};

	//! @brief Trait class that tells whether serialization of objects of a certain type is allowed if the object is const.
	//! Some types (e.g. some decorators) might have their state changed even during output serialization, and they cannot work if the object is const.
	//! By default, every type can be serialized as const; it's possible to disable a specific type by using KM_SERIALIZATION_DISABLE_CONST().
	//! @tparam T The type to check.
	template<typename T>
	struct CanSerializeConst : std::bool_constant<kAllowConst<std::remove_cv_t<std::remove_reference_t<T>>>>
	{
	};

	//! @brief Trait class that tells whether a type is serializable or not.
	//! The following combinations are allowed:
	//! - Only one between member and non-member serialize function;
	//! - Only one between member and non-member save function, and only one between member and non-member restore function.
	//! Some types (e.g. some decorators) might have serialization explicitly disabled for const objects.
	//! @tparam T The type to check.
	template<typename T>
	struct IsSerializable : std::bool_constant<
		(!std::is_const_v<std::remove_reference_t<T>> || CanSerializeConst<T>::value) &&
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

//! @brief Boolean trait that tells whether serialization of objects of a certain type is allowed if the object is const.
//! @tparam T The type to check.
template<typename T>
constexpr bool kCanSerializeConst = Traits::CanSerializeConst<T>::value;

//! @brief Boolean trait that tells whether a type is serializable or not.
//! @tparam T The type to check.
template<typename T>
constexpr bool kIsSerializable = Traits::IsSerializable<T>::value;
}
}

#include "Traits.inl"
