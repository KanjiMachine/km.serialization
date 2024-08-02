//!
//! \file   km/serialization/archive.inl
//! \author KanjiMachine
//! \brief  Serialization archive interface.
//!

#pragma once

#include "archive.h"

// C++
#include <cstddef>

// km.common
#include <km/traits.h>

#include "context.h"
#include "error.h"
#include "error_helpers.h"
#include "primitive_types.h"
#include "section.h"
#include "stack_frame.h"

namespace km::serialization
{

inline archive::archive(archive_capabilities t_capabilities) :
	m_capabilities{ t_capabilities },
	m_context_list_head{},
	m_stack_frame_list_head{}
{
	if (m_capabilities.has_all(archive_capability::input | archive_capability::output))
	{
		throw logic_error{ *this, "The archive was created with invalid capabilities." };
	}
}

inline archive::~archive() noexcept(false)
{
	if (m_stack_frame_list_head)
	{
		// Something went wrong.
		throw logic_error{ *this, "The archive was destroyed with a non-empty serialization stack." };
	}
}

inline bool archive::is_output() const noexcept
{
	return m_capabilities.has(archive_capability::output);
}

inline bool archive::is_input() const noexcept
{
	return m_capabilities.has(archive_capability::input);
}

inline bool archive::is_stream() const noexcept
{
	return m_capabilities.has(archive_capability::stream);
}

inline bool archive::is_flat() const noexcept
{
	return m_capabilities.has(archive_capability::flat);
}

inline bool archive::is_binary() const noexcept
{
	return m_capabilities.has(archive_capability::binary);
}

template<typename T, std::enable_if_t<traits::is_serializable_v<T>>*>
void archive::operator()(T&& t_object)
{
	using object_type = std::remove_reference_t<T>;
	if constexpr (std::is_const_v<object_type>)
	{
		if (is_input())
		{
			throw error_helpers::cannot_restore_const_object<T>(*this);
		}
	}

	process_object(const_cast<std::remove_const_t<object_type>&>(t_object));
}

template<typename T, std::enable_if_t<traits::is_serializable_v<T>>*>
void archive::operator()(T&& t_object, char const* t_key)
{
	using object_type = std::remove_reference_t<T>;
	if constexpr (std::is_const_v<object_type>)
	{
		if (is_input())
		{
			throw error_helpers::cannot_restore_const_object<T>(*this, t_key);
		}
	}

	section const named_section{ *this, t_key };
	process_object(const_cast<std::remove_const_t<object_type>&>(t_object));
}

template<typename T, std::enable_if_t<!std::is_reference_v<T>>*>
T* archive::find_context() const noexcept
{
	context* const found_context = find_context(cvr_type_id::of<T>());
	if (found_context)
	{
		return static_cast<T*>(found_context->m_object);
	}

	// No compatible context found.
	return nullptr;
}

inline void archive::enter_section(char const* /*t_name*/)
{
	throw logic_error{ *this, "enter_section() not implemented by the archive." };
}

inline void archive::exit_section()
{
	throw logic_error{ *this, "exit_section() not implemented by the archive." };
}

template<typename T>
void archive::process_object(T& t_object)
{
	static_assert(!std::is_const_v<T> && !std::is_reference_v<T>, "archive::operator() must strip reference and constness from the type.");

	using object_process_type = traits::archive_process_type_t<traits::remove_cvref_t<T>>;
	if constexpr (!std::is_void_v<object_process_type>)
	{
		// Let the archive attempt to process the object first.
		if (process(&static_cast<object_process_type&>(t_object), type_id::of<object_process_type>()))
		{
			return;
		}
		// The archive didn't process the object.
	}

	// Invoke the type's serialization function.
	if constexpr (traits::has_member_serialize_v<T>)
	{
		t_object.serialize(*this);
	}
	else if constexpr (traits::has_non_member_serialize_v<T>)
	{
		serialize(*this, t_object);
	}
	else
	{
		// Use save/restore functions pair.
		if (is_input())
		{
			if constexpr (traits::has_member_restore_v<T>)
			{
				t_object.restore(*this);
			}
			else if constexpr (traits::has_non_member_restore_v<T>)
			{
				restore(*this, t_object);
			}
			else
			{
				static_assert(traits::static_error_v<T>, "Type T should have either a serialize() or a restore() function.");
			}
		}
		else
		{
			if constexpr (traits::has_member_save_v<T>)
			{
				static_cast<T const&>(t_object).save(*this);
			}
			else if constexpr (traits::has_non_member_save_v<T>)
			{
				save(*this, static_cast<T const&>(t_object));
			}
			else
			{
				static_assert(traits::static_error_v<T>, "Type T should have either a serialize() or a save() function.");
			}
		}
	}
}

inline context* archive::find_context(cvr_type_id t_type_id) const noexcept
{
	for (context* current_context = m_context_list_head; current_context != nullptr; current_context = current_context->m_next_context)
	{
		if (current_context->m_object_type_id.is_cv_convertible_to(t_type_id))
		{
			return current_context;
		}
	}

	// No compatible context found.
	return nullptr;
}

}
