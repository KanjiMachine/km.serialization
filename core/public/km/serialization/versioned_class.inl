//!
//! @file   km/serialization/versioned_class.inl
//! @author KanjiMachine
//! @brief  Helper macros to define classes with versioned state and upgrade logic.
//!

#pragma once

#include "versioned_class.h"

// km.common
#include <km/format_string.h>
#include <km/macro_utils.h>
#include <km/string_view.h>

// km.type_id
#include <km/type_id.h>

#include "error.h"

#define KM_SERIALIZATION_VERSIONED_CLASS_(T_VERSION_CURRENT, T_VERSION_OLDEST) \
	public: \
		static constexpr ::std::size_t _members_oldest_version = (T_VERSION_OLDEST); \
		static constexpr ::std::size_t _members_current_version = (T_VERSION_CURRENT); \
		static_assert(_members_oldest_version <= _members_current_version, "KM_SERIALIZATION_VERSIONED_CLASS: Current version must be greater or equal than the oldest supported version."); \
 \
	private: \
		template<::std::size_t Version, typename = void> \
		struct _members; \
 \
		template<::std::size_t Version> \
		void _serialize_members(::km::serialization::archive&, _members<Version>&); \
 \
		template<::std::size_t Version> \
		void _upgrade_members(_members<Version>&, _members<Version - 1>&&); \
 \
		template<::std::size_t Version> \
		void _serialize_members_from_version(_members<Version>& t_members, ::std::size_t t_version, ::km::serialization::archive& t_archive) \
		{ \
			if (Version == t_version) \
			{ \
				this->_serialize_members(t_archive, t_members); \
			} \
			else \
			{ \
				if constexpr (Version > _members_oldest_version) \
				{ \
					_members<Version - 1> old_members; \
					this->_serialize_members_from_version(old_members, t_version, t_archive); \
					this->_upgrade_members(t_members, ::std::move(old_members)); \
				} \
				else \
				{ \
					::km::const_string_view const versioned_class_name = ::km::type_id::of<decltype(*this)>().to_string(); \
					throw ::km::serialization::runtime_error{ \
						::km::format_string( \
							"The restored data's version (%zu) for the object of type '" KM_FMT_STRING_VIEW "' is too old (< %zu) ; data cannot be restored.", \
							t_version, \
							KM_FMTARG_STRING_VIEW(versioned_class_name), \
							_members_oldest_version \
						) \
					}; \
				} \
			} \
		}

// As of GCC 12, there's a bug (https://gcc.gnu.org/bugzilla/show_bug.cgi?id=85282) that doesn't allow full template specialization in non-namespace scope for C++17 code.
// As a workaround, we use SFINAE and partial specialization to define the different members versions.
#define KM_SERIALIZATION_VERSIONED_MEMBERS_(T_VERSION) \
	private: \
		static_assert(((T_VERSION) >= _members_oldest_version) && ((T_VERSION) <= _members_current_version), "KM_SERIALIZATION_VERSIONED_MEMBERS: Version number is out of range."); \
		template<::std::size_t Version> \
		struct _members<Version, ::std::enable_if_t<Version == (T_VERSION)>> \

#define KM_SERIALIZATION_CURRENT_MEMBERS_TYPE_ \
	_members<_members_current_version>

#define KM_SERIALIZATION_VERSIONED_MEMBERS_SERIALIZE_(T_VERSIONED_CLASS, T_VERSION, T_ARCHIVE_PARAM_NAME, T_MEMBERS_PARAM_NAME) \
	template<> \
	void KM_UNPACK T_VERSIONED_CLASS ::_serialize_members<(T_VERSION)>(::km::serialization::archive& T_ARCHIVE_PARAM_NAME, _members<(T_VERSION)>& T_MEMBERS_PARAM_NAME) \

#define KM_SERIALIZATION_VERSIONED_MEMBERS_UPGRADE_(T_VERSIONED_CLASS, T_NEW_VERSION, T_NEW_VERSION_MEMBERS_PARAM_NAME, T_PREVIOUS_VERSION_MEMBERS_PARAM_NAME) \
	template<> \
	void KM_UNPACK T_VERSIONED_CLASS ::_upgrade_members<(T_NEW_VERSION)>(_members<(T_NEW_VERSION)>& T_NEW_VERSION_MEMBERS_PARAM_NAME, _members<(T_NEW_VERSION) - 1>&& T_PREVIOUS_VERSION_MEMBERS_PARAM_NAME)

#define KM_SERIALIZATION_VERSIONED_DATA_(T_CURRENT_MEMBERS_NAME) \
	(::km::serialization::as_versioned_data( \
		_members_current_version, \
		[this](::km::serialization::archive& t_archive, ::std::size_t t_version) \
		{ \
			if (t_version > _members_current_version) \
			{ \
				::km::const_string_view const versioned_class_name = ::km::type_id::of<decltype(*this)>().to_string(); \
				throw ::km::serialization::runtime_error{ \
					::km::format_string( \
						"The restored data's version (%zu) for the object of type '" KM_FMT_STRING_VIEW "' is greater than the current one (%zu); data cannot be restored.", \
						t_version, \
						KM_FMTARG_STRING_VIEW(versioned_class_name), \
						_members_current_version \
					) \
				}; \
			} \
			this->_serialize_members_from_version(T_CURRENT_MEMBERS_NAME, t_version, t_archive); \
		} \
	))
