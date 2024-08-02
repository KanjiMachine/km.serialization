//!
//! \file   km/serialization/versioned_class.h
//! \author KanjiMachine
//! \brief  Helper macros to define classes with versioned state and upgrade logic.
//!

#pragma once

// C++
#include <cstddef>

#include "interfaces/versioned_data.h"

namespace km::serialization
{
class archive;
}

//! \brief Declare the current class as a versioned class.
//! \details The macro defines some private helper types and functions and the public constants kMembersCurrentVersion and kMembersOldestVersion, equal to the oldest and the current version number passed as argument.
//! Always use this macro inside the private section of a class.
//! \param T_VERSION_CURRENT The current version of the class members; it must be a constant of type std::size_t.
//! \param T_VERSION_OLDEST The oldest version of the class members that is supported by the serialization and upgrade logic; it must be a constant of type std::size_t.
#define KM_SERIALIZATION_VERSIONED_CLASS(T_VERSION_CURRENT, T_VERSION_OLDEST) \
	KM_SERIALIZATION_VERSIONED_CLASS_(T_VERSION_CURRENT, T_VERSION_OLDEST)

//! \brief Define versioned members.
//! \details The macro acts as the beginning of a struct definition.
//! Always use this macro inside the private section of a class.
//! Versioned members for version X are defined in the following way:
//! \code{.cpp}
//!   KM_SERIALIZATION_VERSIONED_MEMBERS(X)
//!   {
//!     // Members for version X here.
//!   };
//! \endcode
//! \param T_VERSION The members' version; it must be a constant of type std::size_t in range between the oldest supported version (included) and the current version (included).
#define KM_SERIALIZATION_VERSIONED_MEMBERS(T_VERSION) \
	KM_SERIALIZATION_VERSIONED_MEMBERS_(T_VERSION)

//! \brief An alias for the type corresponding to the versioned class members' current version.
//! \details Use it to declare the actual members inside the versioned class, in the following way (the actual name of the variable can be customized).
//! \code{.cpp}
//!   KM_SERIALIZATION_CURRENT_MEMBERS_TYPE m_members;
//! \endcode
#define KM_SERIALIZATION_CURRENT_MEMBERS_TYPE \
	KM_SERIALIZATION_CURRENT_MEMBERS_TYPE_

//! \brief Define the serialization logic for versioned class members of a specific version.
//! \details The macro acts as the beginning of a function definition.
//! For versions older than the current version, the members object is default-initialized before the serialization logic is executed.
//! Serialization logic for version X of class C is defined in the following way:
//! \code{.cpp}
//!   KM_SERIALIZATION_VERSIONED_MEMBERS_SERIALIZE((C), X, t_archive, t_members)
//!   {
//!     // t_members is the objects containing the members for version X.
//!     // Use t_archive to serialize the content of t_members.
//!   }
//! \endcode
//! \param T_VERSIONED_CLASS The name of the versioned class; it must be wrapped in an additional pair of parenthesis, which allows templated versioned classes to be used.
//! \param T_VERSION The version number for which the serialization logic will be defined; it must be a constant of type std::size_t in range between the oldest supported version (included) and the current version (included).
//! \param T_ARCHIVE_PARAM_NAME The name of the param of type km::serialization::archive& that the function will use.
//! \param T_MEMBERS_PARAM_NAME The name of the versioned members instance that the function will use.
#define KM_SERIALIZATION_VERSIONED_MEMBERS_SERIALIZE(T_VERSIONED_CLASS, T_VERSION, T_ARCHIVE_PARAM_NAME, T_MEMBERS_PARAM_NAME) \
	KM_SERIALIZATION_VERSIONED_MEMBERS_SERIALIZE_(T_VERSIONED_CLASS, T_VERSION, T_ARCHIVE_PARAM_NAME, T_MEMBERS_PARAM_NAME)

//! \brief Define the upgrade logic for versioned class members of a specific version to the next one.
//! \details The macro acts as the beginning of a function definition.
//! For versions older than the current version, the new version's members object is default-initialized before the upgrade logic is executed.
//! Upgrade logic from version X-1 to version X of class C is defined in the following way:
//! \code{.cpp}
//!   KM_SERIALIZATION_VERSIONED_MEMBERS_UPGRADE((C), X, t_newMembers, t_oldMembers)
//!   {
//!     // t_oldMembers is the objects containing the members for version X-1.
//!     // t_newMembers is the objects containing the members for version X.
//!     // Initialize t_newMembers from t_oldMembers.
//!   }
//! \endcode
//! \param T_VERSIONED_CLASS The name of the versioned class; it must be wrapped in an additional pair of parenthesis, which allows templated versioned classes to be used.
//! \param T_VERSION The version number for which the upgrade logic from the preceding version will be defined; it must be a constant of type std::size_t in range between the oldest supported version (excluded) and the current version (included).
//! \param T_NEW_VERSION_MEMBERS_PARAM_NAME The name of the versioned members instance of the new version that the function will use.
//! \param T_PREVIOUS_VERSION_MEMBERS_PARAM_NAME The name of the versioned members instance of the previous version that the function will use.
#define KM_SERIALIZATION_VERSIONED_MEMBERS_UPGRADE(T_VERSIONED_CLASS, T_NEW_VERSION, T_NEW_VERSION_MEMBERS_PARAM_NAME, T_PREVIOUS_VERSION_MEMBERS_PARAM_NAME) \
	KM_SERIALIZATION_VERSIONED_MEMBERS_UPGRADE_(T_VERSIONED_CLASS, T_NEW_VERSION, T_NEW_VERSION_MEMBERS_PARAM_NAME, T_PREVIOUS_VERSION_MEMBERS_PARAM_NAME)

//! \brief Declare a decorator that serializes the versioned members of a class.
//! \details Use this decorator inside the serialize function of the versioned class in order to perform versioned serialization of the members and automatically deal with version upgrading.
//! Always place the definition of the serialize function of the versioned class after the definition of the serialization and upgrade logic for all the necessary versions, as it requires those functions to be already defined.
//! If those functions are defined in a source file, then the serialize function MUST be also defined there.
//! Assuming a serialize function with the archive parameter named t_archive and the members variable named m_members, use this macro in the following way:
//! \code{.cpp}
//!   t_archive(KM_SERIALIZATION_VERSIONED_DATA(m_members));
//! \endcode
//! \param T_CURRENT_MEMBERS_NAME The name of the member field containing the current version members.
#define KM_SERIALIZATION_VERSIONED_DATA(T_CURRENT_MEMBERS_NAME) \
	KM_SERIALIZATION_VERSIONED_DATA_(T_CURRENT_MEMBERS_NAME)

#include "versioned_class.inl"
