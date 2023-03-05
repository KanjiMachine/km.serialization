//!
//! @file   KM/Serialization/Traits.inl
//! @author KanjiMachine
//! @brief  Type traits for serializable types.
//!

#pragma once

#include "Traits.h"

//! @brief Compile-time tests for serialization traits.
namespace km::serialization::detail_serialization::static_tests
{
//! @brief Test type that is serializable via member serialize function.
struct Serializable1
{
	bool Serialize(km::serialization::IArchive&);
};
static_assert(km::serialization::traits::kHasMemberSerialize<Serializable1>);
static_assert(!km::serialization::traits::kHasFunctionSerialize<Serializable1>);
static_assert(km::serialization::traits::kIsSerializable<Serializable1>);

//! @brief Test type that is serializable via non-member serialize function.
struct Serializable2
{
};
bool serialize(km::serialization::IArchive&, Serializable2&);
static_assert(!km::serialization::traits::kHasMemberSerialize<Serializable2>);
static_assert(km::serialization::traits::kHasFunctionSerialize<Serializable2>);
static_assert(km::serialization::traits::kIsSerializable<Serializable2>);

//! @brief Test type that is not serializable because it provides both member and non-member serialize functions (ambiguous).
struct NonSerializable1
{
	bool Serialize(km::serialization::IArchive&);
};
bool serialize(km::serialization::IArchive&, NonSerializable1&);
static_assert(km::serialization::traits::kHasMemberSerialize<NonSerializable1>);
static_assert(km::serialization::traits::kHasFunctionSerialize<NonSerializable1>);
static_assert(!km::serialization::traits::kIsSerializable<NonSerializable1>);

//! @brief Test type that doesn't provide a serialize function with the correct signature.
struct NonSerializable2
{
	void Serialize(km::serialization::IArchive&);
	bool Serialize(km::serialization::IArchive const&);
	bool Serialize(km::serialization::IArchive&&);
	bool Serialize(km::serialization::IArchive const&&);
};
void serialize(km::serialization::IArchive&, NonSerializable2&);
bool serialize(km::serialization::IArchive const&, NonSerializable2&);
bool serialize(km::serialization::IArchive&, NonSerializable2 const&);
bool serialize(km::serialization::IArchive&&, NonSerializable2&);
bool serialize(km::serialization::IArchive&, NonSerializable2&&);
bool serialize(km::serialization::IArchive const&&, NonSerializable2&);
bool serialize(km::serialization::IArchive&, NonSerializable2 const&&);
static_assert(!km::serialization::traits::kHasMemberSerialize<NonSerializable2>);
static_assert(!km::serialization::traits::kHasFunctionSerialize<NonSerializable2>);
static_assert(!km::serialization::traits::kIsSerializable<NonSerializable2>);

//! @brief Test type that doesn't provide a serialize function with the correct signature.
struct NonSerializable3
{
	bool Serialize(km::serialization::IArchive);
};
bool serialize(km::serialization::IArchive, NonSerializable3&);
bool serialize(km::serialization::IArchive&, NonSerializable3);
static_assert(!km::serialization::traits::kHasMemberSerialize<NonSerializable3>);
static_assert(!km::serialization::traits::kHasFunctionSerialize<NonSerializable3>);
static_assert(!km::serialization::traits::kIsSerializable<NonSerializable3>);
}
