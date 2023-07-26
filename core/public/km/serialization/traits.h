//!
//! @file   km/serialization/traits.h
//! @author KanjiMachine
//! @brief  Type traits for serializable types.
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

//! @brief Macro that disables serialization of const objects for a type.
//! Use this macro ONLY in the global namespace.
//! @param T_TYPE The type; it must be wrapped in an additional pair of parenthesis; incomplete types are allowed.
#define KM_SERIALIZATION_DISABLE_CONST(T_TYPE) \
	KM_SERIALIZATION_DISABLE_CONST_(T_TYPE)

//! @brief Macro that disables serialization of const objects for a type.
//! This macro should be used if the type is a template that requires template parameters; the macro should be preceded by a template declaration:
//!   template<typename T1, typename T2> KM_SERIALIZATION_DISABLE_CONST_TEMPLATE((MyDecorator<T1, T2>))
//! Use this macro ONLY in the global namespace.
//! @param T_TYPE The type; it must be wrapped in an additional pair of parenthesis; incomplete types are allowed.
#define KM_SERIALIZATION_DISABLE_CONST_TEMPLATE(T_TYPE) \
	KM_SERIALIZATION_DISABLE_CONST_TEMPLATE_(T_TYPE)

//! @brief Macro that declares a type as an implementation of a specific serialization interface.
//! Object of such type will be processed by the archive as if it was an object of the serialization interface type, which saves an additional serialization step
//! but at the same time prevents the archive from handling such type directly.
//! Use this macro ONLY in the global namespace.
//! @param T_IMPLEMENTATION_TYPE The implementation type; it must be wrapped in an additional pair of parenthesi.
//! @param T_INTERFACE_TYPE The serialization interface that T_IMPLEMENTATION_TYPE implements; it must be wrapped in an additional pair of parenthesi.
#define KM_SERIALIZATION_INTERFACE_IMPLEMENTATION(T_IMPLEMENTATION_TYPE, T_INTERFACE_TYPE) \
	KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_(T_IMPLEMENTATION_TYPE, T_INTERFACE_TYPE)

//! @brief Macro that declares a type as an implementation of a specific serialization interface.
//! Object of such type will be processed by the archive as if it was an object of the serialization interface type, which saves an additional serialization step
//! but at the same time prevents the archive from handling such type directly.
//! This macro should be used if the type is a template that requires template parameters; the macro should be preceded by a template declaration:
//!   template<typename T1, typename T2> KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((MyImplementation<T1, T2>), (IMyInterface))
//! Use this macro ONLY in the global namespace.
//! @param T_IMPLEMENTATION_TYPE The implementation type; it must be wrapped in an additional pair of parenthesi.
//! @param T_INTERFACE_TYPE The serialization interface that T_IMPLEMENTATION_TYPE implements; it must be wrapped in an additional pair of parenthesi.
#define KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE(T_IMPLEMENTATION_TYPE, T_INTERFACE_TYPE) \
	KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE_(T_IMPLEMENTATION_TYPE, T_INTERFACE_TYPE)

namespace km::serialization
{

//! @brief Namespace class that contains all the serialization traits tests.
class _traits
{
	//! @brief Helper class used to detect functions that should accept an argument only as non-const reference, thus ignoring potential overloads with const reference.
	//! For some reason that I wasn't able to nail out, it's only required for arguments of member functions (when ADL is not used).
	//! Using this helper when ADL kicks in will break detection of templated functions where the argument we're forcing as non-const reference is dependent on a type parameter.
	//! @tparam T The type of the argument that should be accepted only as a non-const reference.
	template<typename T>
	struct force_non_const_reference
	{
		operator T const&() = delete;
		operator T& ();
	};

	//! @brief Helper boolean flag that determines which types can be serialized when const.
	//! @tparam T The type.
	template<typename T>
	static constexpr bool allow_const_v = true;

public:
	//! @brief Trait class that tells which type will be fed to archive::process() when an object of a given type is being processed.
	//! This trait class can be specialized to customize the type to use when processing an object of the given type through an archive; if a different archive process type is provided, then it must be one of its base classes.
	//! @tparam T The type to check.
	template<typename T>
	struct archive_process_type : traits::type_identity<T> {};

	//! @brief Typedef for the archive process type for a given type.
	//! @tparam T The type to check.
	template<typename T>
	using archive_process_type_t = typename archive_process_type<T>::type;

	//! @brief Boolean trait that checks whether the archive process type is valid or not.
	//! DO NOT provide custom specializations for this trait.
	//! @tparam T The type to check.
	template<typename T>
	static constexpr bool is_archive_process_type_valid_v =
		std::is_same_v<archive_process_type_t<std::remove_cv_t<std::remove_reference_t<T>>>, std::remove_cv_t<std::remove_reference_t<T>>> ||
		std::is_base_of_v<archive_process_type_t<std::remove_cv_t<std::remove_reference_t<T>>>, std::remove_cv_t<std::remove_reference_t<T>>>;

	//! @brief Trait class that tells whether a type provides a visible member serialize function or not.
	//! DO NOT provide additional custom specializations for this trait.
	//! @tparam T The type to check.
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

	//! @brief Trait class that tells whether a type has a non-member serialize function or not.
	//! DO NOT provide additional custom specializations for this trait.
	//! @tparam T The type to check.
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

	//! @brief Trait class that tells whether a type provides a visible member save function or not.
	//! DO NOT provide additional custom specializations for this trait.
	//! @tparam T The type to check.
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

	//! @brief Trait class that tells whether a type has a non-member save function or not.
	//! DO NOT provide additional custom specializations for this trait.
	//! @tparam T The type to check.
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

	//! @brief Trait class that tells whether a type provides a visible member restore function or not.
	//! DO NOT provide additional custom specializations for this trait.
	//! @tparam T The type to check.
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

	//! @brief Trait class that tells whether a type has a non-member restore function or not.
	//! DO NOT provide additional custom specializations for this trait.
	//! @tparam T The type to check.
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

	//! @brief Trait class that tells whether serialization of objects of a certain type is allowed if the object is const.
	//! Some types (e.g. some decorators) might have their state changed even during output serialization, and they cannot work if the object is const.
	//! By default, every type can be serialized as const; it's possible to disable a specific type by using KM_SERIALIZATION_DISABLE_CONST().
	//! DO NOT provide custom specializations for this trait.
	//! @tparam T The type to check.
	template<typename T>
	struct can_serialize_const : std::bool_constant<
		allow_const_v<std::remove_cv_t<std::remove_reference_t<T>>> &&
		allow_const_v<typename archive_process_type<std::remove_cv_t<std::remove_reference_t<T>>>::type>
	> {};

	//! @brief Trait class that tells whether a type is serializable or not.
	//! The following combinations are allowed:
	//! - Only one between member and non-member serialize function;
	//! - Only one between member and non-member save function, and only one between member and non-member restore function.
	//! Some types (e.g. some serialization interfaces and decorators) might have serialization explicitly disabled for const objects.
	//! Some types (e.g. serialization interface implementations) might use a different type when the object is processed by archive::process().
	//! DO NOT provide additional custom specializations for this trait.
	//! @tparam T The type to check.
	template<typename T>
	struct is_serializable : std::bool_constant<
		is_archive_process_type_valid_v<T> &&
		(!std::is_const_v<std::remove_reference_t<T>> || can_serialize_const<T>::value) &&
		((int(has_member_serialize<T>::value) + int(has_non_member_serialize<T>::value)) < 2) &&
		((int(has_member_save<T>::value) + int(has_non_member_save<T>::value)) < 2) &&
		((int(has_member_restore<T>::value) + int(has_non_member_restore<T>::value)) < 2) &&
		traits::only_one_v<
			std::disjunction<
				has_member_serialize<T>,
				has_non_member_serialize<T>
			>,
			std::conjunction<
				std::disjunction<
					has_member_save<T>,
					has_non_member_save<T>
				>,
				std::disjunction<
					has_member_restore<T>,
					has_non_member_restore<T>
				>
			>
		>
	> {};
};

namespace traits
{

using namespace km::traits;

//! @brief Trait class that provides the type to use when the archive needs to process an object of a given type.
//! Objects of a given type are casted to its archive process type before being fed to archive::process().
//! The archive process type is either the type itself or one of its base classes.
//! @tparam T The type to check.
template<typename T>
using archive_process_type = _traits::archive_process_type<T>;

//! @brief Typedef that provides the type to use when the archive needs to process an object of a given type.
//! Objects of a given type are casted to its archive process type before being fed to archive::process().
//! The archive process type is either the type itself or one of its base classes.
//! @tparam T The type to check.
template<typename T>
using archive_process_type_t = typename archive_process_type<T>::type;

//! @brief Trait class that tells if the type provides a visible member serialize function or not.
//! DO NOT provide additional custom specializations for this trait.
//! @tparam T The type to check.
template<typename T>
using has_member_serialize = _traits::has_member_serialize<T>;

//! @brief Compile-time constant equal to true if the type provides a visible member serialize function or not.
//! DO NOT provide additional custom specializations for this trait.
//! @tparam T The type to check.
template<typename T>
constexpr bool has_member_serialize_v = has_member_serialize<T>::value;

//! @brief Trait class that tells if the type has a non-member serialize function or not.
//! DO NOT provide additional custom specializations for this trait.
//! @tparam T The type to check.
template<typename T>
using has_non_member_serialize = _traits::has_non_member_serialize<T>;

//! @brief Compile-time constant equal to true if the type has a non-member serialize function or not.
//! DO NOT provide additional custom specializations for this trait.
//! @tparam T The type to check.
template<typename T>
constexpr bool has_non_member_serialize_v = has_non_member_serialize<T>::value;

//! @brief Trait class that tells if the type provides a visible member save function or not.
//! DO NOT provide additional custom specializations for this trait.
//! @tparam T The type to check.
template<typename T>
using has_member_save = _traits::has_member_save<T>;

//! @brief Compile-time constant equal to true if the type provides a visible member save function or not.
//! DO NOT provide additional custom specializations for this trait.
//! @tparam T The type to check.
template<typename T>
constexpr bool has_member_save_v = has_member_save<T>::value;

//! @brief Trait class that tells if the type has a non-member save function or not.
//! DO NOT provide additional custom specializations for this trait.
//! @tparam T The type to check.
template<typename T>
using has_non_member_save = _traits::has_non_member_save<T>;

//! @brief Compile-time constant equal to true if the type has a non-member save function or not.
//! DO NOT provide additional custom specializations for this trait.
//! @tparam T The type to check.
template<typename T>
constexpr bool has_non_member_save_v = has_non_member_save<T>::value;

//! @brief Trait class that tells if the type provides a visible member restore function or not.
//! DO NOT provide additional custom specializations for this trait.
//! @tparam T The type to check.
template<typename T>
using has_member_restore = _traits::has_member_restore<T>;

//! @brief Compile-time constant equal to true if the type provides a visible member restore function or not.
//! DO NOT provide additional custom specializations for this trait.
//! @tparam T The type to check.
template<typename T>
constexpr bool has_member_restore_v = has_member_restore<T>::value;

//! @brief Trait class that tells if the type has a non-member restore function or not.
//! DO NOT provide additional custom specializations for this trait.
//! @tparam T The type to check.
template<typename T>
using has_non_member_restore = _traits::has_non_member_restore<T>;

//! @brief Compile-time constant equal to true if the type has a non-member restore function or not.
//! DO NOT provide additional custom specializations for this trait.
//! @tparam T The type to check.
template<typename T>
constexpr bool has_non_member_restore_v = has_non_member_restore<T>::value;

//! @brief Trait class that tells if the serialization of objects of a certain type is allowed if the object is const.
//! DO NOT provide additional custom specializations for this trait.
//! @tparam T The type to check.
template<typename T>
using can_serialize_const = _traits::can_serialize_const<T>;

//! @brief Compile-time constant equal to true if the serialization of objects of a certain type is allowed if the object is const.
//! DO NOT provide additional custom specializations for this trait.
//! @tparam T The type to check.
template<typename T>
constexpr bool can_serialize_const_v = can_serialize_const<T>::value;

//! @brief Trait class that tells if the type is serializable or not.
//! DO NOT provide additional custom specializations for this trait.
//! @tparam T The type to check.
template<typename T>
using is_serializable = _traits::is_serializable<T>;

//! @brief Compile-time constant equal to true if the type is serializable or not.
//! DO NOT provide additional custom specializations for this trait.
//! @tparam T The type to check.
template<typename T>
constexpr bool is_serializable_v = is_serializable<T>::value;

}

}

#include "traits.inl"
