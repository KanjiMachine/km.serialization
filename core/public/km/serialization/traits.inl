//!
//! @file   km/serialization/traits.inl
//! @author KanjiMachine
//! @brief  Type traits for serializable types.
//!

#pragma once

#include "traits.h"

// km.common
#include <km/macro_utils.h>

#define KM_SERIALIZATION_DISABLE_CONST_(T_TYPE) \
	template<> KM_SERIALIZATION_DISABLE_CONST_TEMPLATE_(T_TYPE)

#define KM_SERIALIZATION_DISABLE_CONST_TEMPLATE_(T_TYPE) \
	struct km::serialization::_traits::allow_const<KM_UNPACK T_TYPE> : std::false_type {};

#define KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_(T_IMPLEMENTATION_TYPE, T_INTERFACE_TYPE) \
	template<> KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE_(T_IMPLEMENTATION_TYPE, T_INTERFACE_TYPE)

#define KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE_(T_IMPLEMENTATION_TYPE, T_INTERFACE_TYPE) \
	struct km::serialization::_traits::archive_process_type<KM_UNPACK T_IMPLEMENTATION_TYPE> : km::traits::type_identity<KM_UNPACK T_INTERFACE_TYPE> {};

#define KM_SERIALIZATION_TRANSPARENT_DECORATOR_(T_DECORATOR_TYPE) \
	template<> KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE_(T_DECORATOR_TYPE)

#define KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE_(T_DECORATOR_TYPE) \
	struct km::serialization::_traits::archive_process_type<KM_UNPACK T_DECORATOR_TYPE> : km::traits::type_identity<void> {};

#if !KM_SERIALIZATION_DISABLE_COMPILE_TIME_TESTS

//! @brief Compile-time tests for serialization traits.
namespace km::serialization::detail_traits::static_tests
{

using namespace serialization::traits;

//! @brief Test type that is serializable via member serialize function.
struct serializable1
{
	void serialize(archive&);
};

static_assert(has_member_serialize_v<serializable1>);
static_assert(!has_non_member_serialize_v<serializable1>);
static_assert(is_serializable_v<serializable1>);

//! @brief Test type that is serializable via non-member serialize function.
struct serializable2
{
};

void serialize(archive&, serializable2&);

static_assert(!has_member_serialize_v<serializable2>);
static_assert(has_non_member_serialize_v<serializable2>);
static_assert(is_serializable_v<serializable2>);

//! @brief Test type that is not serializable because it provides both member and non-member serialize functions (ambiguous).
struct non_serializable1
{
	void serialize(archive&);
};

void serialize(archive&, non_serializable1&);

static_assert(has_member_serialize_v<non_serializable1>);
static_assert(has_non_member_serialize_v<non_serializable1>);
static_assert(!is_serializable_v<non_serializable1>);

//! @brief Test type that doesn't provide a serialize function with the correct signature.
struct non_serializable2
{
	bool serialize(archive&);
	void serialize(archive const&);
	void serialize(archive&&);
	void serialize(archive const&&);
};

bool serialize(archive&, non_serializable2&);
void serialize(archive const&, non_serializable2&);
void serialize(archive&, non_serializable2 const&);
void serialize(archive&&, non_serializable2&);
void serialize(archive&, non_serializable2&&);
void serialize(archive const&&, non_serializable2&);
void serialize(archive&, non_serializable2 const&&);

static_assert(!has_member_serialize_v<non_serializable2>);
static_assert(!has_non_member_serialize_v<non_serializable2>);
static_assert(!is_serializable_v<non_serializable2>);

//! @brief Test type that doesn't provide a serialize function with the correct signature.
struct non_serializable3
{
	void serialize(archive);

	// MSVC requires the type to be non-copyable, otherwise it tries to pick the overload with non_serializable3 by value.
	non_serializable3(non_serializable3 const&) = delete;
};

void serialize(archive, non_serializable3&);
void serialize(archive&, non_serializable3);

static_assert(!has_member_serialize_v<non_serializable3>);
static_assert(!has_non_member_serialize_v<non_serializable3>);
static_assert(!is_serializable_v<non_serializable3>);

}

#endif
