//!
//! \file   km/serialization/context.h
//! \author KanjiMachine
//! \brief  Serialization context.
//!

#pragma once

// km.type_id
#include <km/type_id.h>

// C++
#include <type_traits>

namespace km::serialization
{
template<typename T>
class exclusive_context_access;
class archive;
}

namespace km::serialization
{

//! \brief RAII class that manages context objects attached to an archive.
//! \details Contexts are organized into a linked list, with the beginning pointing to the most recent context object.
//! When a context is destroyed, the corresponding object is removed from the list.
class context
{
	template<typename T>
	friend class exclusive_context_access;
	friend class archive;

public:
	//! \brief Attach a context object onto the archive, at the beginning of the context list.
	//! \param t_archive The archive where to attach the context object.
	//! \param t_object The context object to attach; it cannot be a temporary object.
	template<typename T, std::enable_if_t<std::is_lvalue_reference_v<T>>* = nullptr>
	context(archive& t_archive, T&& t_object) noexcept;

	context(context const&) = delete;
	context(context&&) noexcept;
	~context() noexcept;

	context& operator=(context) noexcept;

private:
	void init_from(context&& t_other) noexcept;
	void release() noexcept;

private:
	archive* m_archive;
	context* m_previous_context;
	context* m_next_context;
	cvr_type_id m_object_type_id;
	void* m_object;
};

//! \brief RAII class that allows exclusive access to a context object.
//! \details The accessed context becomes inaccessible (hence "exclusive" access) calls until the acquiring object gets destroyed.
//! \tparam T The type of the context object to acquire.
template<typename T>
class exclusive_context_access
{
	static_assert(!std::is_reference_v<T>, "T must be a non-reference type.");

public:
	exclusive_context_access(archive& t_archive) noexcept;

	exclusive_context_access(exclusive_context_access const&) = delete;
	exclusive_context_access(exclusive_context_access&&) noexcept;
	~exclusive_context_access() noexcept;

	T* get_context() const noexcept;

	exclusive_context_access& operator=(exclusive_context_access) noexcept;
	T* operator->() const noexcept;
	T& operator*() const noexcept;
	explicit operator bool() const noexcept;

private:
	context* m_acquired_context;
	cvr_type_id m_object_type_id;
};

}

#include "context.inl"
