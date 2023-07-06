//!
//! @file   km/serialization/versioned_class.inl
//! @author KanjiMachine
//! @brief  Helper macros to define classes with versioned state and upgrade logic.
//!

#pragma once

#include "versioned_class.h"

#include "error.h"

// KM.Common
#include <KM/FormatString.h>
#include <KM/MacroUtils.h>
#include <KM/StringView.h>

// KM.TypeId
#include <KM/TypeId.h>

#define KM_SERIALIZATION_VERSIONED_CLASS_(T_VERSION_CURRENT, T_VERSION_OLDEST) \
	public: \
		static constexpr ::std::size_t kMembersOldestVersion = (T_VERSION_OLDEST); \
		static constexpr ::std::size_t kMembersCurrentVersion = (T_VERSION_CURRENT); \
		static_assert(kMembersOldestVersion <= kMembersCurrentVersion, "KM_SERIALIZATION_VERSIONED_CLASS: Current version must be greater or equal than the oldest supported version."); \
 \
	private: \
		template<::std::size_t KVersion, typename = void> \
		struct Members; \
 \
		template<::std::size_t KVersion> \
		void SerializeMembers(::km::serialization::IArchive&, Members<KVersion>&); \
 \
		template<::std::size_t KVersion> \
		void UpgradeMembers(Members<KVersion>&, Members<KVersion - 1>&&); \
 \
		template<::std::size_t KVersion> \
		void SerializeMembersFromVersion(Members<KVersion>& t_members, ::std::size_t t_version, ::km::serialization::IArchive& t_archive) \
		{ \
			if (KVersion == t_version) \
			{ \
				this->SerializeMembers(t_archive, t_members); \
			} \
			else \
			{ \
				if constexpr (KVersion > kMembersOldestVersion) \
				{ \
					Members<KVersion - 1> oldMembers; \
					this->SerializeMembersFromVersion(oldMembers, t_version, t_archive); \
					this->UpgradeMembers(t_members, ::std::move(oldMembers)); \
				} \
				else \
				{ \
					::km::ConstStringView const typeName = ::km::TypeId::Of<decltype(*this)>().ToString(); \
					throw ::km::serialization::RuntimeError{ \
						::km::formatString( \
							"The restored data's version (%zu) for the object of type '" KM_FMT_STRINGVIEW "' is too old (< %zu) ; data cannot be restored.", \
							t_version, \
							KM_FMTARG_STRINGVIEW(typeName), \
							kMembersOldestVersion \
						) \
					}; \
				} \
			} \
		}

// As of GCC 12, there's a bug (https://gcc.gnu.org/bugzilla/show_bug.cgi?id=85282) that doesn't allow full template specialization in non-namespace scope for C++17 code.
// As a workaround, we use SFINAE and partial specialization to define the different members versions.
#define KM_SERIALIZATION_VERSIONED_MEMBERS_(T_VERSION) \
	private: \
		static_assert(((T_VERSION) >= kMembersOldestVersion) && ((T_VERSION) <= kMembersCurrentVersion), "KM_SERIALIZATION_VERSIONED_MEMBERS: Version number is out of range."); \
		template<::std::size_t KVersion> \
		struct Members<KVersion, ::std::enable_if_t<KVersion == (T_VERSION)>> \

#define KM_SERIALIZATION_CURRENT_MEMBERS_TYPE_ \
	Members<kMembersCurrentVersion>

#define KM_SERIALIZATION_VERSIONED_MEMBERS_SERIALIZE_(T_VERSIONED_CLASS, T_VERSION, T_ARCHIVE_PARAM_NAME, T_MEMBERS_PARAM_NAME) \
	template<> \
	void KM_UNPACK T_VERSIONED_CLASS ::SerializeMembers<(T_VERSION)>(::km::serialization::IArchive& T_ARCHIVE_PARAM_NAME, Members<(T_VERSION)>& T_MEMBERS_PARAM_NAME) \

#define KM_SERIALIZATION_VERSIONED_MEMBERS_UPGRADE_(T_VERSIONED_CLASS, T_NEW_VERSION, T_NEW_VERSION_MEMBERS_PARAM_NAME, T_PREVIOUS_VERSION_MEMBERS_PARAM_NAME) \
	template<> \
	void KM_UNPACK T_VERSIONED_CLASS ::UpgradeMembers<(T_NEW_VERSION)>(Members<(T_NEW_VERSION)>& T_NEW_VERSION_MEMBERS_PARAM_NAME, Members<(T_NEW_VERSION) - 1>&& T_PREVIOUS_VERSION_MEMBERS_PARAM_NAME)

#define KM_SERIALIZATION_VERSIONED_DATA_(T_CURRENT_MEMBERS_NAME) \
	(::km::serialization::versionedData( \
		kMembersCurrentVersion, \
		[this](::km::serialization::IArchive& t_archive, ::std::size_t t_version) \
		{ \
			if (t_version > kMembersCurrentVersion) \
			{ \
				::km::ConstStringView const typeName = ::km::TypeId::Of<decltype(*this)>().ToString(); \
				throw ::km::serialization::RuntimeError{ \
					::km::formatString( \
						"The restored data's version (%zu) for the object of type '" KM_FMT_STRINGVIEW "' is greater than the current one (%zu); data cannot be restored.", \
						t_version, \
						KM_FMTARG_STRINGVIEW(typeName), \
						kMembersCurrentVersion \
					) \
				}; \
			} \
			SerializeMembersFromVersion(T_CURRENT_MEMBERS_NAME, t_version, t_archive); \
		} \
	))
