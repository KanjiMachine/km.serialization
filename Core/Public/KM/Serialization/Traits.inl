//!
//! @file   KM/Serialization/Traits.inl
//! @author KanjiMachine
//! @brief  Type traits for serializable types.
//!

#pragma once

#include "Traits.h"

#define KM_SERIALIZATION_DISABLE_CONST_(T_TYPE) \
	template<> constexpr bool ::km::serialization::Traits::kAllowConst<T_TYPE> = false;

#define KM_SERIALIZATION_DISABLE_CONST_TEMPLATE_(T_TYPE, ...) \
	constexpr bool ::km::serialization::Traits::kAllowConst<T_TYPE<__VA_ARGS__>> = false;

//! @brief Compile-time tests for serialization traits.
namespace km::serialization::detail_serialization::static_tests
{
//! @brief Test type that is serializable via member serialize function.
struct Serializable1
{
	bool Serialize(IArchive&);
};
static_assert(traits::kHasMemberSerialize<Serializable1>);
static_assert(!traits::kHasFunctionSerialize<Serializable1>);
static_assert(traits::kIsSerializable<Serializable1>);

//! @brief Test type that is serializable via non-member serialize function.
struct Serializable2
{
};
bool serialize(IArchive&, Serializable2&);
static_assert(!traits::kHasMemberSerialize<Serializable2>);
static_assert(traits::kHasFunctionSerialize<Serializable2>);
static_assert(traits::kIsSerializable<Serializable2>);

//! @brief Test type that is not serializable because it provides both member and non-member serialize functions (ambiguous).
struct NonSerializable1
{
	bool Serialize(IArchive&);
};
bool serialize(IArchive&, NonSerializable1&);
static_assert(traits::kHasMemberSerialize<NonSerializable1>);
static_assert(traits::kHasFunctionSerialize<NonSerializable1>);
static_assert(!traits::kIsSerializable<NonSerializable1>);

//! @brief Test type that doesn't provide a serialize function with the correct signature.
struct NonSerializable2
{
	void Serialize(IArchive&);
	bool Serialize(IArchive const&);
	bool Serialize(IArchive&&);
	bool Serialize(IArchive const&&);
};
void serialize(IArchive&, NonSerializable2&);
bool serialize(IArchive const&, NonSerializable2&);
bool serialize(IArchive&, NonSerializable2 const&);
bool serialize(IArchive&&, NonSerializable2&);
bool serialize(IArchive&, NonSerializable2&&);
bool serialize(IArchive const&&, NonSerializable2&);
bool serialize(IArchive&, NonSerializable2 const&&);
static_assert(!traits::kHasMemberSerialize<NonSerializable2>);
static_assert(!traits::kHasFunctionSerialize<NonSerializable2>);
static_assert(!traits::kIsSerializable<NonSerializable2>);

//! @brief Test type that doesn't provide a serialize function with the correct signature.
struct NonSerializable3
{
	bool Serialize(IArchive);
	// MSVC requires the type to be non-copyable, otherwise it tries to pick the overload with NonSerializable3 by value.
	NonSerializable3(NonSerializable3 const&) = delete;
};
bool serialize(IArchive, NonSerializable3&);
bool serialize(IArchive&, NonSerializable3);
static_assert(!traits::kHasMemberSerialize<NonSerializable3>);
static_assert(!traits::kHasFunctionSerialize<NonSerializable3>);
static_assert(!traits::kIsSerializable<NonSerializable3>);
}
