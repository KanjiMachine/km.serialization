//!
//! @file   km/serialization/error_helpers.inl
//! @author KanjiMachine
//! @brief  Helper methods to generate predefined error objects for common serialization errors.
//!

#pragma once

#include "error_helpers.h"

// km.common
#include <km/format_string.h>

// km.type_id
#include <km/type_id.h>

namespace km::serialization::error_helpers
{

template<typename T>
runtime_error too_many_elements(archive const& t_archive, std::size_t t_available_size)
{
	const_string_view const type_name = type_id::of<T>().to_string();
	return runtime_error{
		t_archive,
		"Attempting to serialize more elements than available (%zu) in the container of type '" KM_FMT_STRING_VIEW "'.",
		t_available_size,
		KM_FMTARG_STRING_VIEW(type_name)
	};
}

template<typename T>
runtime_error duplicate_element(archive const& t_archive)
{
	const_string_view const type_name = type_id::of<T>().to_string();
	return runtime_error{
		t_archive,
		"Cannot insert duplicate element in a container of type '" KM_FMT_STRING_VIEW "'.",
		KM_FMTARG_STRING_VIEW(type_name)
	};
}

template<typename T>
runtime_error duplicate_key(archive const& t_archive)
{
	const_string_view const type_name = type_id::of<T>().to_string();
	return runtime_error{
		t_archive,
		"Cannot insert duplicate key in a container of type '" KM_FMT_STRING_VIEW "'.",
		KM_FMTARG_STRING_VIEW(type_name)
	};
}

template<typename T>
logic_error cannot_restore_const_object(archive const& t_archive, char const* t_key)
{
	const_string_view const type_name = type_id::of<T>().to_string();
	if (t_key && t_key[0])
	{
		return logic_error{
			t_archive,
			"Object '%s' of type '" KM_FMT_STRING_VIEW "' cannot be restored because it's const.",
			t_key,
			KM_FMTARG_STRING_VIEW(type_name)
		};
	}
	else
	{
		return logic_error{
			t_archive,
			"Object of type '" KM_FMT_STRING_VIEW "' cannot be restored because it's const.",
			KM_FMTARG_STRING_VIEW(type_name)
		};
	}
}

template<typename T>
logic_error cannot_resize(archive const& t_archive, std::size_t t_new_size, std::size_t t_current_size)
{
	const_string_view const type_name = type_id::of<T>().to_string();
	return logic_error{
		t_archive,
		"Object of type '" KM_FMT_STRING_VIEW "' cannot be resized (requested size: %zu, current size: %zu).",
		KM_FMTARG_STRING_VIEW(type_name),
		t_new_size,
		t_current_size
	};
}

template<typename T>
logic_error instance_cannot_be_resized(archive const& t_archive, std::size_t t_new_size, std::size_t t_current_size)
{
	const_string_view const type_name = type_id::of<T>().to_string();
	return logic_error{
		t_archive,
		"There's a specific instance of resizable type '" KM_FMT_STRING_VIEW "' that cannot be resized (requested size: %zu, current size: %zu).",
		KM_FMTARG_STRING_VIEW(type_name),
		t_new_size,
		t_current_size
	};
}

template<typename T>
logic_error missing_factory_context(archive const& t_archive)
{
	const_string_view const type_name = type_id::of<T>().to_string();
	return logic_error{
		t_archive,
		"Missing factory context for type '" KM_FMT_STRING_VIEW "'.",
		KM_FMTARG_STRING_VIEW(type_name)
	};
}

template<typename T>
logic_error invalid_factory_context(archive const& t_archive)
{
	const_string_view const type_name = type_id::of<T>().to_string();
	return logic_error{
		t_archive,
		"Invalid factory context for type '" KM_FMT_STRING_VIEW "'.",
		KM_FMTARG_STRING_VIEW(type_name)
	};
}

template<typename Container, typename Element>
logic_error missing_container_element_factory_context(archive const& t_archive)
{
	const_string_view const container_type_name = type_id::of<Container>().to_string();
	const_string_view const element_type_name = type_id::of<Element>().to_string();
	return logic_error{
		t_archive,
		"Cannot restore a container of type '" KM_FMT_STRING_VIEW "' without a factory context for element type '" KM_FMT_STRING_VIEW "'.",
		KM_FMTARG_STRING_VIEW(container_type_name),
		KM_FMTARG_STRING_VIEW(element_type_name)
	};
}

template<typename Container, typename Element>
logic_error invalid_container_element_factory_context(archive const& t_archive)
{
	const_string_view const container_type_name = type_id::of<Container>().to_string();
	const_string_view const element_type_name = type_id::of<Element>().to_string();
	return logic_error{
		t_archive,
		"A container of type '" KM_FMT_STRING_VIEW "' requires a valid factory context for element type '" KM_FMT_STRING_VIEW "', but the provided one is invalid.",
		KM_FMTARG_STRING_VIEW(container_type_name),
		KM_FMTARG_STRING_VIEW(element_type_name)
	};
}

template<typename Container, typename Key>
logic_error missing_container_key_factory_context(archive const& t_archive)
{
	const_string_view const container_type_name = type_id::of<Container>().to_string();
	const_string_view const key_type_name = type_id::of<Key>().to_string();
	return logic_error{
		t_archive,
		"Cannot restore a container of type '" KM_FMT_STRING_VIEW "' without a factory context for key type '" KM_FMT_STRING_VIEW "'.",
		KM_FMTARG_STRING_VIEW(container_type_name),
		KM_FMTARG_STRING_VIEW(key_type_name)
	};
}

template<typename Container, typename Key>
logic_error invalid_container_key_factory_context(archive const& t_archive)
{
	const_string_view const container_type_name = type_id::of<Container>().to_string();
	const_string_view const key_type_name = type_id::of<Key>().to_string();
	return logic_error{
		t_archive,
		"A container of type '" KM_FMT_STRING_VIEW "' requires a valid factory context for key type '" KM_FMT_STRING_VIEW "', but the provided one is invalid.",
		KM_FMTARG_STRING_VIEW(container_type_name),
		KM_FMTARG_STRING_VIEW(key_type_name)
	};
}

template<typename Container, typename Value>
logic_error missing_container_value_factory_context(archive const& t_archive)
{
	const_string_view const container_type_name = type_id::of<Container>().to_string();
	const_string_view const value_type_name = type_id::of<Value>().to_string();
	return logic_error{
		t_archive,
		"Cannot restore a container of type '" KM_FMT_STRING_VIEW "' without a factory context for value type '" KM_FMT_STRING_VIEW "'.",
		KM_FMTARG_STRING_VIEW(container_type_name),
		KM_FMTARG_STRING_VIEW(value_type_name)
	};
}

template<typename Container, typename Value>
logic_error invalid_container_value_factory_context(archive const& t_archive)
{
	const_string_view const container_type_name = type_id::of<Container>().to_string();
	const_string_view const value_type_name = type_id::of<Value>().to_string();
	return logic_error{
		t_archive,
		"A container of type '" KM_FMT_STRING_VIEW "' requires a valid factory context for value type '" KM_FMT_STRING_VIEW "', but the provided one is invalid.",
		KM_FMTARG_STRING_VIEW(container_type_name),
		KM_FMTARG_STRING_VIEW(value_type_name)
	};
}

template<typename T>
logic_error wrong_size_on_save(archive const& t_archive, std::size_t t_actual_size, std::size_t t_expected_size)
{
	const_string_view const type_name = type_id::of<T>().to_string();
	return logic_error{
		t_archive,
		"The actual size (%zu) of container of type '" KM_FMT_STRING_VIEW "' doesn't match the expected size (%zu) on save.",
		t_actual_size,
		KM_FMTARG_STRING_VIEW(type_name),
		t_expected_size
	};
}

}
