//!
//! \file   km/serialization/context.inl
//! \author KanjiMachine
//! \brief  Serialization context.
//!

#pragma once

#include "context.h"

// km.common
#include <km/constexpr_utils.h>

#include "archive.h"

namespace km::serialization
{

template<typename T, std::enable_if_t<std::is_lvalue_reference_v<T>>*>
context::context(archive& t_archive, T&& t_object) noexcept :
	m_archive{ &t_archive },
	m_next_context{ km::exchange(t_archive.m_context_list_head, this) },
	m_previous_context{ nullptr },
	m_object_type_id{ cvr_type_id::of<std::remove_reference_t<T>>() },
	m_object{ const_cast<std::remove_cv_t<std::remove_reference_t<T>>*>(&t_object) }
{
	if (m_next_context)
	{
		m_next_context->m_previous_context = this;
	}
}

inline context::context(context&& t_other) noexcept :
	m_archive{},
	m_next_context{},
	m_previous_context{},
	m_object_type_id{},
	m_object{}
{
	init_from(std::move(t_other));
}

inline context::~context() noexcept
{
	release();
}

inline void context::init_from(context&& t_other) noexcept
{
	m_archive = km::exchange(t_other.m_archive, nullptr);
	m_next_context = km::exchange(t_other.m_next_context, nullptr);
	m_previous_context = km::exchange(t_other.m_previous_context, nullptr);
	m_object_type_id = std::move(t_other.m_object_type_id);
	m_object = km::exchange(t_other.m_object, nullptr);

	if (m_archive)
	{
		// Fix the pointers in the rest of the context list.
		if (m_previous_context)
		{
			m_previous_context->m_next_context = this;
		}
		else if (m_archive->m_context_list_head == &t_other)
		{
			// Other was the head of the context list.
			m_archive->m_context_list_head = this;
		}

		if (m_next_context)
		{
			m_next_context->m_previous_context = this;
		}
	}
}

inline void context::release() noexcept
{
	if (m_archive)
	{
		// Remove the context from the list.
		if (m_previous_context)
		{
			m_previous_context->m_next_context = m_next_context;
		}
		else if (m_archive->m_context_list_head == this)
		{
			// This is the head of the context list.
			m_archive->m_context_list_head = m_next_context;
		}

		if (m_next_context)
		{
			m_next_context->m_previous_context = m_previous_context;
		}

		m_archive = nullptr;
	}
}

inline context& context::operator=(context t_other) noexcept
{
	release();
	init_from(std::move(t_other));

	return *this;
}

template<typename T>
exclusive_context_access<T>::exclusive_context_access(archive& t_archive) noexcept :
	m_acquired_context{ t_archive.find_context(cvr_type_id::of<T>()) },
	m_object_type_id{}
{
	if (m_acquired_context)
	{
		// Disable the context by "stealing" its object type identifier.
		m_object_type_id = std::move(m_acquired_context->m_object_type_id);
	}
}

template<typename T>
exclusive_context_access<T>::exclusive_context_access(exclusive_context_access&& t_other) noexcept :
	m_acquired_context{ km::exchange(t_other.m_acquired_context, nullptr) },
	m_object_type_id{ std::move(t_other.m_object_type_id) }
{
}

template<typename T>
exclusive_context_access<T>::~exclusive_context_access() noexcept
{
	if (m_acquired_context)
	{
		// Re-enable the acquired context.
		m_acquired_context->m_object_type_id = std::move(m_object_type_id);
	}
}

template<typename T>
T* exclusive_context_access<T>::get_context() const noexcept
{
	if (m_acquired_context)
	{
		return static_cast<T*>(m_acquired_context->m_object);
	}

	// No context was acquired.
	return nullptr;
}

template<typename T>
exclusive_context_access<T>& exclusive_context_access<T>::operator=(exclusive_context_access t_other) noexcept
{
	using std::swap;
	swap(m_acquired_context, t_other.m_acquired_context);
	swap(m_object_type_id, t_other.m_object_type_id);

	return *this;
}

template<typename T>
T* exclusive_context_access<T>::operator->() const noexcept
{
	return get_context();
}

template<typename T>
T& exclusive_context_access<T>::operator*() const noexcept
{
	return *get_context();
}

template<typename T>
exclusive_context_access<T>::operator bool() const noexcept
{
	return (get_context() != nullptr);
}

}
