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

namespace km::serialization
{
//! @brief Namespace class that contains all the serialization traits tests.
//! If you declare this class as friend of your class, then the traits will be able to detect even protected and private member functions.
class Traits
{
	//! @brief Helper class used to detect functions that should accept an argument only as non-const reference, thus ignoring potential overloads with const reference.
	//! @tparam T The type of the argument that should be accepted only as a non-const reference.
	template<typename T>
	struct ForceNonConstReference
	{
		operator T const&() = delete;
		operator T& ();
	};

public:
	//! @brief Trait class that tells whether a type provides a visible member serialize function or not.
	//! @tparam T The type to check.
	template<typename T, typename = void>
	struct HasMemberSerialize : std::false_type
	{
	};

	template<typename T>
	struct HasMemberSerialize<T, std::enable_if_t<std::is_same_v<decltype(std::declval<std::remove_const_t<std::remove_reference_t<T>>&>().Serialize(ForceNonConstReference<IArchive>{})), bool>>> : std::true_type
	{
	};

	//! @brief Trait class that tells whether a type has a non-member serialize function or not.
	//! @tparam T The type to check.
	template<typename T, typename = void>
	struct HasFunctionSerialize : std::false_type
	{
	};

	template<typename T>
	struct HasFunctionSerialize<T, std::enable_if_t<std::is_same_v<decltype(serialize(ForceNonConstReference<IArchive>{}, ForceNonConstReference<std::remove_const_t<std::remove_reference_t<T>>>{})), bool>>> : std::true_type
	{
	};

	//! @brief Trait class that tells whether a type is serializable or not.
	//! @tparam T The type to check.
	template<typename T>
	struct IsSerializable : km::traits::Xor<HasMemberSerialize<T>, HasFunctionSerialize<T>>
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

//! @brief Boolean trait that tells whether a type is serializable or not.
//! @tparam T The type to check.
template<typename T>
constexpr bool kIsSerializable = Traits::IsSerializable<T>::value;
}
}

#include "Traits.inl"
