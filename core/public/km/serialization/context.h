//!
//! @file   km/serialization/context.h
//! @author KanjiMachine
//! @brief  Serialization context.
//!

#pragma once

// KM.Common
#include <KM/TypeId.h>

// C++
#include <type_traits>

namespace km::serialization
{
template<typename T>
class ExclusiveContextAccess;
struct IArchive;
}

namespace km::serialization
{
//! @brief RAII class that manages context objects attached to an archive.
//! Contexts are organized into a linked list, with the beginning pointing to the most recent context object.
//! When a Context is destroyed, the corresponding object is removed from the list.
class Context
{
	template<typename T>
	friend class ExclusiveContextAccess;
	friend struct IArchive;

public:
	//! @brief Attach a context object onto the archive, at the beginning of the context list.
	//! @param t_archive The archive where to attach the context object.
	//! @param t_object The context object to attach; it cannot be a temporary object.
	template<typename T, typename = std::enable_if_t<std::is_lvalue_reference_v<T>>>
	Context(IArchive& t_archive, T&& t_object) noexcept;

	Context(Context const&) = delete;
	Context(Context&&) noexcept;
	~Context() noexcept;

	Context& operator=(Context) noexcept;

private:
	void InitFrom(Context&& t_other) noexcept;
	void Release() noexcept;

private:
	IArchive* m_pArchive;
	Context* m_pPreviousContext;
	Context* m_pNextContext;
	CvrTypeId m_objectTypeId;
	void* m_pObject;
};

//! @brief RAII class that allows exclusive access to a context object.
//! The accessed context becomes inaccessible (hence "exclusive" access) calls until the acquiring object gets destroyed.
//! @tparam T The type of the context object to acquire.
template<typename T>
class ExclusiveContextAccess
{
	static_assert(!std::is_reference_v<T>, "T must be a non-reference type.");

public:
	ExclusiveContextAccess(IArchive& t_archive) noexcept;

	ExclusiveContextAccess(ExclusiveContextAccess const&) = delete;
	ExclusiveContextAccess(ExclusiveContextAccess&&) noexcept;
	~ExclusiveContextAccess() noexcept;

	T* GetContext() const noexcept;

	ExclusiveContextAccess& operator=(ExclusiveContextAccess) noexcept;

private:
	Context* m_pAcquiredContext;
	CvrTypeId m_objectTypeId;
};
}

#include "context.inl"
