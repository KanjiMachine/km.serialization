//!
//! @file   km/serialization/traits.inl
//! @author KanjiMachine
//! @brief  Type traits for serializable types.
//!

#pragma once

#include "traits.h"

// KM.Common
#include <KM/MacroUtils.h>

#define KM_SERIALIZATION_DISABLE_CONST_(T_TYPE) \
	template<> KM_SERIALIZATION_DISABLE_CONST_TEMPLATE_(T_TYPE)

#define KM_SERIALIZATION_DISABLE_CONST_TEMPLATE_(T_TYPE) \
	constexpr bool ::km::serialization::Traits::kAllowConst<KM_UNPACK T_TYPE> = false;

#define KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_(T_IMPLEMENTATION_TYPE, T_INTERFACE_TYPE) \
	template<> KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE_(T_IMPLEMENTATION_TYPE, T_INTERFACE_TYPE)

#define KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE_(T_IMPLEMENTATION_TYPE, T_INTERFACE_TYPE) \
	struct km::serialization::Traits::ArchiveProcessType<KM_UNPACK T_IMPLEMENTATION_TYPE> : km::traits::type_identity<KM_UNPACK T_INTERFACE_TYPE> {};

//! @brief Compile-time tests for serialization traits.
namespace km::serialization::detail_serialization::static_tests
{
//! @brief Test type that is serializable via member serialize function.
struct Serializable1
{
	void Serialize(IArchive&);
};
static_assert(traits::kHasMemberSerialize<Serializable1>);
static_assert(!traits::kHasFunctionSerialize<Serializable1>);
static_assert(traits::kIsSerializable<Serializable1>);

//! @brief Test type that is serializable via non-member serialize function.
struct Serializable2
{
};
void serialize(IArchive&, Serializable2&);
static_assert(!traits::kHasMemberSerialize<Serializable2>);
static_assert(traits::kHasFunctionSerialize<Serializable2>);
static_assert(traits::kIsSerializable<Serializable2>);

//! @brief Test type that is not serializable because it provides both member and non-member serialize functions (ambiguous).
struct NonSerializable1
{
	void Serialize(IArchive&);
};
void serialize(IArchive&, NonSerializable1&);
static_assert(traits::kHasMemberSerialize<NonSerializable1>);
static_assert(traits::kHasFunctionSerialize<NonSerializable1>);
static_assert(!traits::kIsSerializable<NonSerializable1>);

//! @brief Test type that doesn't provide a serialize function with the correct signature.
struct NonSerializable2
{
	bool Serialize(IArchive&);
	void Serialize(IArchive const&);
	void Serialize(IArchive&&);
	void Serialize(IArchive const&&);
};
bool serialize(IArchive&, NonSerializable2&);
void serialize(IArchive const&, NonSerializable2&);
void serialize(IArchive&, NonSerializable2 const&);
void serialize(IArchive&&, NonSerializable2&);
void serialize(IArchive&, NonSerializable2&&);
void serialize(IArchive const&&, NonSerializable2&);
void serialize(IArchive&, NonSerializable2 const&&);
static_assert(!traits::kHasMemberSerialize<NonSerializable2>);
static_assert(!traits::kHasFunctionSerialize<NonSerializable2>);
static_assert(!traits::kIsSerializable<NonSerializable2>);

//! @brief Test type that doesn't provide a serialize function with the correct signature.
struct NonSerializable3
{
	void Serialize(IArchive);
	// MSVC requires the type to be non-copyable, otherwise it tries to pick the overload with NonSerializable3 by value.
	NonSerializable3(NonSerializable3 const&) = delete;
};
void serialize(IArchive, NonSerializable3&);
void serialize(IArchive&, NonSerializable3);
static_assert(!traits::kHasMemberSerialize<NonSerializable3>);
static_assert(!traits::kHasFunctionSerialize<NonSerializable3>);
static_assert(!traits::kIsSerializable<NonSerializable3>);
}
