//!
//! \file   km/serialization/types/std_optional.inl
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for std::optional.
//!

#pragma once

#include "std_optional.h"

// km.common
#include <km/format_string.h>

// km.type_id
#include <km/type_id.h>

#include "../archive.h"
#include "../contexts/factory.h"
#include "../error_helpers.h"
#include "../interfaces/optional.h"

namespace km::serialization
{

namespace detail_std_optional
{

//! \brief Class that manages factory contexts for the optional's value type.
//! \details The factory context is stored and used only if the type is non-default-constructible.
//! \tparam T The optional's value type.
template<typename T, typename = void>
class _context_holder
{
public:
	_context_holder(archive& t_archive)
	{
	}

	void emplace(std::optional<T>& t_value)
	{
		t_value.emplace();
	}
};

template<typename T>
class _context_holder<T, std::enable_if_t<!std::is_default_constructible_v<T>>>
{
public:
	_context_holder(archive& t_archive) :
		m_context{ t_archive },
		m_factory{ m_context.get_context() }
	{
		// Ensure that we got a valid factory context. We won't check this again.
		if ((m_factory == nullptr) || !m_factory->is_valid())
		{
			throw error_helpers::no_factory_context<T>(t_archive);
		}
	}

	void emplace(std::optional<T>& t_value)
	{
		t_value.emplace(m_factory->create());
	}

private:
	exclusive_context_access<factory<T> const> m_context;
	factory<T> const* m_factory;
};

//! \brief Serialization of std::optional as optional.
template<typename T>
class _impl final : public optional, private _context_holder<T>
{
public:
	using type = std::optional<T>;

private:
	using _base_context_holder = _context_holder<T>;

public:
	_impl(type& t_object, archive& t_archive) noexcept :
		optional{},
		_base_context_holder{ t_archive },
		m_object{ t_object }
	{
	}

	// optional
	virtual bool has_value() const noexcept override
	{
		return m_object.has_value();
	}

	virtual void clear_value() override
	{
		m_object.reset();
	}

	virtual void serialize_value(archive& t_archive) override
	{
		if (!m_object.has_value())
		{
			if (t_archive.is_input())
			{
				static_cast<_base_context_holder*>(this)->emplace(m_object);
			}
			else
			{
				const_string_view const type_name = type_id::of<type>().to_string();
				throw logic_error{
					t_archive,
					"Cannot output serialize value of an empty optional of type '" KM_FMT_STRING_VIEW "'.",
					KM_FMTARG_STRING_VIEW(type_name)
				};
			}
		}

		t_archive(*m_object);
	}
	// ~optional

private:
	type& m_object;
};

}

template<typename T>
void serialize(archive& t_archive, std::optional<T>& t_object)
{
	t_archive(detail_std_optional::_impl{ t_object, t_archive });
}

}

template<typename T>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_std_optional::_impl<T>), (km::serialization::optional))
