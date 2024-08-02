//!
//! \file   km/serialization/traits.h
//! \author KanjiMachine
//! \brief  Type traits for serializable types.
//!

#pragma once

// C++
#include <type_traits>

// km.common
#include <km/traits.h>

namespace km::serialization
{
class archive;
}

//! \brief Macro that disables serialization of const objects for a type.
//! \details Use this macro ONLY in the global namespace.
//! \param T_TYPE The type, without cvr-qualifiers; it must be wrapped in an additional pair of parenthesis; incomplete types are allowed.
#define KM_SERIALIZATION_DISABLE_CONST(T_TYPE) \
	KM_SERIALIZATION_DISABLE_CONST_(T_TYPE)

//! \brief Macro that disables serialization of const objects for a type.
//! \details This macro should be used if the type is a template that requires template parameters.
//! Use this macro ONLY in the global namespace.
//! The macro should be preceded by a template declaration:
//! \code{.cpp}
//!   template<typename T1, typename T2> KM_SERIALIZATION_DISABLE_CONST_TEMPLATE((MyDecorator<T1, T2>))
//! \endcode
//! \param T_TYPE The type, without cvr-qualifiers; it must be wrapped in an additional pair of parenthesis; incomplete types are allowed.
#define KM_SERIALIZATION_DISABLE_CONST_TEMPLATE(T_TYPE) \
	KM_SERIALIZATION_DISABLE_CONST_TEMPLATE_(T_TYPE)

//! \brief Macro that declares a type as an implementation of a specific serialization interface.
//! \details Object of such type will be processed by the archive as if it was an object of the serialization interface type, which saves an additional serialization step
//! but at the same time prevents the archive from handling such type directly.
//! This macro is mutually exclusive with KM_SERIALIZATION_TRANSPARENT_DECORATOR() for the same type.
//! Use this macro ONLY in the global namespace.
//! \param T_IMPLEMENTATION_TYPE The implementation type, without cvr-qualifiers; it must be wrapped in an additional pair of parenthesis.
//! \param T_INTERFACE_TYPE The serialization interface that T_IMPLEMENTATION_TYPE implements, without cvr-qualifiers; it must be wrapped in an additional pair of parenthesi.
#define KM_SERIALIZATION_INTERFACE_IMPLEMENTATION(T_IMPLEMENTATION_TYPE, T_INTERFACE_TYPE) \
	KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_(T_IMPLEMENTATION_TYPE, T_INTERFACE_TYPE)

//! \brief Macro that declares a type as an implementation of a specific serialization interface.
//! \details Object of such type will be processed by the archive as if it was an object of the serialization interface type, which saves an additional serialization step
//! but at the same time prevents the archive from handling such type directly.
//! This macro should be used if the type is a template that requires template parameters;
//! This macro is mutually exclusive with KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE() for the same type.
//! Use this macro ONLY in the global namespace.
//! The macro should be preceded by a template declaration:
//! \code{.cpp}
//!   template<typename T1, typename T2> KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((MyImplementation<T1, T2>), (IMyInterface))
//! \endcode
//! \param T_IMPLEMENTATION_TYPE The implementation type, without cvr-qualifiers; it must be wrapped in an additional pair of parenthesis.
//! \param T_INTERFACE_TYPE The serialization interface that T_IMPLEMENTATION_TYPE implements, without cvr-qualifiers; it must be wrapped in an additional pair of parenthesi.
#define KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE(T_IMPLEMENTATION_TYPE, T_INTERFACE_TYPE) \
	KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE_(T_IMPLEMENTATION_TYPE, T_INTERFACE_TYPE)

//! \brief Macro that declares a type as a 'transparent' serialization decorator.
//! \details Transparent decorators are not passed to archive::process(); instead, their serialization function is invoked directly (the archive doesn't actually 'see' those types).
//! This macro is mutually exclusive with KM_SERIALIZATION_INTERFACE_IMPLEMENTATION() for the same type.
//! Use this macro ONLY in the global namespace.
//! \param T_DECORATOR_TYPE The transparent decorator type, without cvr-qualifiers; it must be wrapped in an additional pair of parenthesis.
#define KM_SERIALIZATION_TRANSPARENT_DECORATOR(T_DECORATOR_TYPE) \
	KM_SERIALIZATION_TRANSPARENT_DECORATOR_(T_DECORATOR_TYPE)

//! \brief Macro that declares a type as a 'transparent' serialization decorator.
//! \details Transparent decorators are not passed to archive::process(); instead, their serialization function is invoked directly (the archive doesn't actually 'see' those types).
//! This macro should be used if the type is a template that requires template parameters.
//! This macro is mutually exclusive with KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE() for the same type.
//! Use this macro ONLY in the global namespace.
//! The macro should be preceded by a template declaration:
//! \code{.cpp}
//!   template<typename T1, typename T2> KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE((MyTransparentDecorator<T1, T2>))
//! \endcode
//! \param T_DECORATOR_TYPE The transparent decorator type, without cvr-qualifiers; it must be wrapped in an additional pair of parenthesis.
#define KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE(T_DECORATOR_TYPE) \
	KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE_(T_DECORATOR_TYPE)

namespace km::serialization
{

//! \brief Namespace with custom trait types and constants for km.serialization.
namespace traits
{

using namespace km::traits;

}

//! \brief Namespace class that contains all the implementation details for serialization traits .
class _traits
{
	//! \brief Helper class used to detect functions that should accept an argument only as non-const reference, thus ignoring potential overloads with const reference.
	//! \details For some reason that I wasn't able to nail out, it's only required for arguments of member functions (when ADL is not used).
	//! Using this helper when ADL kicks in will break detection of templated functions where the argument we're forcing as non-const reference is dependent on a type parameter.
	//! \tparam T The type of the argument that should be accepted only as a non-const reference.
	template<typename T>
	struct force_non_const_reference
	{
		operator T const&() = delete;
		operator T& ();
	};

	//! \brief Helper trait class that determines if a type can be serialized when const.
	//! \tparam T The type, without cvr-qualifiers.
	template<typename T>
	struct allow_const : std::true_type {};

public:
	template<typename T>
	struct archive_process_type : traits::type_identity<T> {};

	template<typename T>
	using archive_process_type_t = typename archive_process_type<T>::type;

	template<typename T, typename = void>
	struct has_member_serialize : std::false_type {};

	template<typename T>
	struct has_member_serialize<
		T,
		std::enable_if_t<
			std::is_same_v<
				decltype(std::declval<std::remove_const_t<std::remove_reference_t<T>>&>().serialize(force_non_const_reference<archive>{})),
				void
			>
		>
	> : std::true_type {};

	template<typename T, typename = void>
	struct has_non_member_serialize : std::false_type {};

	template<typename T>
	struct has_non_member_serialize<
		T,
		std::enable_if_t<
			std::is_same_v<
				decltype(serialize(std::declval<archive&>(), std::declval<std::remove_const_t<std::remove_reference_t<T>>&>())),
				void
			>
		>
	> : std::true_type {};

	template<typename T, typename = void>
	struct has_member_save : std::false_type {};

	template<typename T>
	struct has_member_save<
		T,
		std::enable_if_t<
			std::is_same_v<
				decltype(std::declval<std::add_const_t<std::remove_reference_t<T>>&>().save(force_non_const_reference<archive>{})),
				void
			>
		>
	> : std::true_type {};

	template<typename T, typename = void>
	struct has_non_member_save : std::false_type {};

	template<typename T>
	struct has_non_member_save<
		T,
		std::enable_if_t<
			std::is_same_v<
				decltype(save(std::declval<archive&>(), std::declval<std::add_const_t<std::remove_reference_t<T>>&>())),
				void
			>
		>
	> : std::true_type {};

	template<typename T, typename = void>
	struct has_member_restore : std::false_type {};

	template<typename T>
	struct has_member_restore<
		T,
		std::enable_if_t<
			std::is_same_v<
				decltype(std::declval<std::remove_const_t<std::remove_reference_t<T>>&>().restore(force_non_const_reference<archive>{})),
				void
			>
		>
	> : std::true_type {};

	template<typename T, typename = void>
	struct has_non_member_restore : std::false_type {};

	template<typename T>
	struct has_non_member_restore<
		T,
		std::enable_if_t<
			std::is_same_v<
				decltype(restore(std::declval<archive&>(), std::declval<std::remove_const_t<std::remove_reference_t<T>>&>())),
				void
			>
		>
	> : std::true_type {};

	template<typename T>
	struct is_serializable : std::conjunction<
		// Validate archive process type.
		std::disjunction<
			std::is_void<archive_process_type_t<traits::remove_cvref_t<T>>>,
			std::is_same<archive_process_type_t<traits::remove_cvref_t<T>>, traits::remove_cvref_t<T>>,
			std::is_base_of<archive_process_type_t<traits::remove_cvref_t<T>>, traits::remove_cvref_t<T>>
		>,
		// If const, then the type must be serializable as const.
		std::disjunction<
			std::negation<std::is_const<T>>,
			std::is_void<archive_process_type_t<traits::remove_cvref_t<T>>>,
			allow_const<archive_process_type_t<traits::remove_cvref_t<T>>>
		>,
		// Either it's serialize() or save()/restore() (even if it's not a valid function pair).
		traits::only_one<
			// 1. Member serialize().
			has_member_serialize<T>,
			// 2. Non-member serialize().
			has_non_member_serialize<T>,
			// 3. Any of the save()/restore() functions.
			std::disjunction<
				has_member_save<T>,
				has_non_member_save<T>,
				has_member_restore<T>,
				has_non_member_restore<T>
			>
		>,
		// Either it's serialize() or a valid save()/restore() pair.
		traits::only_one<
			// 1. Member serialize().
			has_member_serialize<T>,
			// 2. Non-member serialize().
			has_non_member_serialize<T>,
			// 3. Either member or non-member save() function and either member or non-member restore function.
			std::conjunction<
				traits::exclusive_disjunction<
					has_member_save<T>,
					has_non_member_save<T>
				>,
				traits::exclusive_disjunction<
					has_member_restore<T>,
					has_non_member_restore<T>
				>
			>
		>
	> {};
};

namespace traits
{

//! \brief Trait class that provides the type to use when the archive needs to process an object of a given type.
//! \details Objects of a given type are casted to its archive process type before being fed to archive::process().
//! The archive process type for type T is either one of the following:
//! - T (the type itself; e.g. most of the types).
//! - A base class of T (e.g. implementations of serialization interfaces).
//! - void (the type cannot be processed by an archive; the archive won't 'see' objects of that type; e.g. transparent serialization decorators).
//! \tparam T The type to check, without cvr-qualifiers.
template<typename T>
using archive_process_type = _traits::archive_process_type<T>;

//! \brief Typedef that provides the type to use when the archive needs to process an object of a given type.
//! \details Objects of a given type are casted to its archive process type before being fed to archive::process().
//! The archive process type for type T is either one of the following:
//! - T (the type itself; e.g. most of the types).
//! - A base class of T (e.g. implementations of serialization interfaces).
//! - void (the type cannot be processed by an archive; the archive won't 'see' objects of that type; e.g. transparent serialization decorators).
//! \tparam T The type to check, without cvr-qualifiers.
template<typename T>
using archive_process_type_t = typename archive_process_type<T>::type;

//! \brief Trait class that tells if the type provides a visible member serialize function or not.
//! \tparam T The type to check.
template<typename T>
using has_member_serialize = _traits::has_member_serialize<T>;

//! \brief Compile-time constant equal to true if the type provides a visible member serialize function.
//! \tparam T The type to check.
template<typename T>
constexpr bool has_member_serialize_v = has_member_serialize<T>::value;

//! \brief Trait class that tells if the type has a non-member serialize function or not.
//! \tparam T The type to check.
template<typename T>
using has_non_member_serialize = _traits::has_non_member_serialize<T>;

//! \brief Compile-time constant equal to true if the type has a non-member serialize function.
//! \tparam T The type to check.
template<typename T>
constexpr bool has_non_member_serialize_v = has_non_member_serialize<T>::value;

//! \brief Trait class that tells if the type provides a visible member save function or not.
//! \tparam T The type to check.
template<typename T>
using has_member_save = _traits::has_member_save<T>;

//! \brief Compile-time constant equal to true if the type provides a visible member save function.
//! \tparam T The type to check.
template<typename T>
constexpr bool has_member_save_v = has_member_save<T>::value;

//! \brief Trait class that tells if the type has a non-member save function or not.
//! \tparam T The type to check.
template<typename T>
using has_non_member_save = _traits::has_non_member_save<T>;

//! \brief Compile-time constant equal to true if the type has a non-member save function.
//! \tparam T The type to check.
template<typename T>
constexpr bool has_non_member_save_v = has_non_member_save<T>::value;

//! \brief Trait class that tells if the type provides a visible member restore function or not.
//! \tparam T The type to check.
template<typename T>
using has_member_restore = _traits::has_member_restore<T>;

//! \brief Compile-time constant equal to true if the type provides a visible member restore function.
//! \tparam T The type to check.
template<typename T>
constexpr bool has_member_restore_v = has_member_restore<T>::value;

//! \brief Trait class that tells if the type has a non-member restore function or not.
//! \tparam T The type to check.
template<typename T>
using has_non_member_restore = _traits::has_non_member_restore<T>;

//! \brief Compile-time constant equal to true if the type has a non-member restore function.
//! \tparam T The type to check.
template<typename T>
constexpr bool has_non_member_restore_v = has_non_member_restore<T>::value;

//! \brief Trait class that tells if the type is serializable or not.
//! \details Type T must meet the following requirements in order to be serializable:
//! - It has a valid archive process type.
//! - If T is const, then it must be serializable as const.
//! - If must have either a serialize function or a save/restore function pair (only one function of the pair is sufficient).
//! - It cannot have both member and non-member serialize/save/restore function of the same kind.
//! \tparam T The type to check.
template<typename T>
using is_serializable = _traits::is_serializable<T>;

//! \brief Compile-time constant equal to true if the type is serializable.
//! \details Type T must meet the following requirements in order to be serializable:
//! - It has a valid archive process type.
//! - If T is const, then it must be serializable as const.
//! - If must have either a serialize function or a save/restore function pair (only one function of the pair is sufficient).
//! - It cannot have both member and non-member serialize/save/restore function of the same kind.
//! \tparam T The type to check.
template<typename T>
constexpr bool is_serializable_v = is_serializable<T>::value;

}

}

#include "traits.inl"
