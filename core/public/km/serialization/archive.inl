//!
//! @file   km/serialization/archive.inl
//! @author KanjiMachine
//! @brief  Serialization archive interface.
//!

#pragma once

#include "archive.h"

#include "context.h"
#include "error.h"
#include "error_helpers.h"
#include "section.h"

// KM.Common
#include <KM/Traits.h>

namespace km::serialization
{
inline IArchive::IArchive(Capabilities t_capabilities) noexcept :
	m_capabilities{ t_capabilities },
	m_pFirstContext{}
{
}

inline IArchive::~IArchive() noexcept(false)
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
void IArchive::operator()(T&& t_object, char const* t_szKey)
{
	using ObjectType = std::remove_reference_t<T>;
	if constexpr (std::is_const_v<ObjectType>)
	{
		if (IsInput())
		{
			throw error_helpers::cannotRestoreConstObject<T>(t_szKey);
		}
	}

	Section const section{ *this, t_szKey };
	ProcessObject(const_cast<std::remove_const_t<ObjectType>&>(t_object));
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

inline void IArchive::EnterSection(char const* /*t_szName*/)
{
	throw LogicError{ "EnterSection() not implemented by the archive." };
}

inline void IArchive::ExitSection()
{
	throw LogicError{ "ExitSection() not implemented by the archive." };
}

template<typename T>
void IArchive::ProcessObject(T& t_object)
{
	static_assert(!std::is_const_v<T> && !std::is_reference_v<T>, "IArchive::operator() must strip reference and constness from the type.");

	using ProcessType = traits::ArchiveProcessType<std::remove_volatile_t<T>>;
	if (!Process(&static_cast<ProcessType&>(t_object), TypeId::Of<ProcessType>()))
	{
		// The archive didn't process the object. Invoke its serialize function.
		if constexpr (traits::kHasMemberSerialize<T>)
		{
			t_object.Serialize(*this);
		}
		else if constexpr (traits::kHasFunctionSerialize<T>)
		{
			serialize(*this, t_object);
		}
		else
		{
			// Use save/restore functions pair.
			if (IsInput())
			{
				if constexpr (traits::kHasMemberRestore<T>)
				{
					t_object.Restore(*this);
				}
				else if constexpr (traits::kHasFunctionRestore<T>)
				{
					restore(*this, t_object);
				}
			}
			else
			{
				if constexpr (traits::kHasMemberSave<T>)
				{
					static_cast<T const&>(t_object).Save(*this);
				}
				else if constexpr (traits::kHasFunctionSave<T>)
				{
					save(*this, static_cast<T const&>(t_object));
				}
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
}
