//!
//! @file   KM/Serialization/Archive.inl
//! @author KanjiMachine
//! @brief  Serialization archive interface.
//!

#pragma once

#include "Archive.h"

#include "Context.h"

// KM.Common
#include <KM/Traits.h>

#define KM_SERIALIZE_OR_FAIL_(T_ARCHIVE, ...) \
	do \
	{ \
		if (!(T_ARCHIVE)(__VA_ARGS__)) \
		{ \
			return false; \
		} \
	} while (false)

namespace km::serialization
{
inline IArchive::IArchive(Capabilities t_capabilities) noexcept :
	m_capabilities{ t_capabilities },
	m_pFirstContext{}
{
}

inline bool IArchive::IsOutput() const noexcept
{
	return !IsInput();
}

inline bool IArchive::IsInput() const noexcept
{
	return m_capabilities & ECapability::Input;
}

inline bool IArchive::IsStream() const noexcept
{
	// Raw archives are implicitly stream archives.
	return m_capabilities.HasAny(ECapability::Stream | ECapability::Raw);
}

inline bool IArchive::IsRaw() const noexcept
{
	return m_capabilities & ECapability::Raw;
}

template<typename T, typename>
bool IArchive::operator()(T&& t_object, char const* t_szKey)
{
	using ObjectType = std::remove_reference_t<T>;
	if constexpr (std::is_const_v<ObjectType>)
	{
		if (IsInput())
		{
			// Input archives are not allowed to process const values.
			return false;
		}
	}

	bool const hasValidKey = t_szKey && t_szKey[0];
	if (hasValidKey && !TryEnterSection(t_szKey))
	{
		// The section was not created.
		return false;
	}

	bool const isSuccessful = ProcessObject(const_cast<std::remove_const_t<ObjectType>&>(t_object));

	if (hasValidKey)
	{
		TryExitSection();
	}

	return isSuccessful;
}

template<typename T, typename>
T* IArchive::GetContext() const noexcept
{
	Context* const pContext = FindContext(CvrTypeId::Of<T>());
	if (pContext)
	{
		return static_cast<T*>(pContext->m_pObject);
	}

	// No compatible context found.
	return nullptr;
}

template<typename T>
bool IArchive::ProcessObject(T& t_object)
{
	TypeId const objectTypeId = TypeId::Of<T>();
	switch (Process(&t_object, objectTypeId))
	{
	case EProcessResult::Unhandled:
		// Try with the serialize function.
		break;

	case EProcessResult::Success:
		return true;

	case EProcessResult::Failure:
		[[fallthrough]];

	default:
		return false;
	}

	// The archive didn't process the object. Invoke its serialize function.
	if constexpr (traits::kHasMemberSerialize<T>)
	{
		return t_object.Serialize(*this);
	}
	else if constexpr (traits::kHasFunctionSerialize<T>)
	{
		return serialize(*this, t_object);
	}
	else
	{
		// Use save/restore functions pair.
		if (IsInput())
		{
			if constexpr (traits::kHasMemberRestore<T>)
			{
				return t_object.Restore(*this);
			}
			else if constexpr (traits::kHasFunctionRestore<T>)
			{
				return restore(*this, t_object);
			}
		}
		else
		{
			if constexpr (traits::kHasMemberSave<T>)
			{
				return static_cast<T const&>(t_object).Save(*this);
			}
			else if constexpr (traits::kHasFunctionSave<T>)
			{
				return save(*this, static_cast<T const&>(t_object));
			}
		}
	}
}

inline Context* IArchive::FindContext(CvrTypeId t_typeId) const noexcept
{
	for (Context* pContext = m_pFirstContext; pContext != nullptr; pContext = pContext->m_pNextContext)
	{
		if (pContext->m_objectTypeId.IsCvConvertibleTo(t_typeId))
		{
			return pContext;
		}
	}

	// No compatible context found.
	return nullptr;
}

inline bool IArchive::TryEnterSection(char const* t_szName)
{
	if (IsRaw())
	{
		// No section calls for raw archives.
		return true;
	}

	return EnterSection(t_szName);
}

inline void IArchive::TryExitSection()
{
	if (IsRaw())
	{
		// No section calls for raw archives.
		return;
	}

	ExitSection();
}
}
