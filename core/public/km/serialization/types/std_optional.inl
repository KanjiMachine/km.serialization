//!
//! @file   km/serialization/types/std_optional.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::optional.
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

//! @brief Serialization of std::optional as optional.
template<typename T>
class _impl final : public optional
{
public:
	using type = std::optional<T>;

public:
	_impl(type& t_object, archive& t_archive) noexcept :
		optional{},
		m_source_archive{ t_archive },
		m_object{ t_object },
		m_factory_context{},
		m_factory{}
	{
		if (t_archive.is_input())
		{
			if constexpr (!std::is_default_constructible_v<T>)
			{
				// We need a factory context in order to construct the new elements upon resize.
				m_factory_context.emplace(t_archive);
				if (!m_factory_context.has_value())
				{
					throw error_helpers::missing_factory_context<T>(m_source_archive);
				}

				// Ensure that we got a valid factory context. We won't check this again.
				m_factory = (*m_factory_context).get_context();
				if ((m_factory == nullptr) || !m_factory->is_valid())
				{
					throw error_helpers::invalid_factory_context<T>(m_source_archive);
				}
			}
		}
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
				if constexpr (std::is_default_constructible_v<T>)
				{
					m_object.emplace();
				}
				else
				{
					m_object.emplace(m_factory->create());
				}
			}
			else
			{
				const_string_view const type_name = type_id::of<type>().to_string();
				throw logic_error{
					m_source_archive,
					"Cannot output serialize value of an empty optional of type '" KM_FMT_STRING_VIEW "'.",
					KM_FMTARG_STRING_VIEW(type_name)
				};
			}
		}

		t_archive(*m_object);
	}
	// ~optional

private:
	archive& m_source_archive;
	type& m_object;
	std::optional<exclusive_context_access<factory<T> const>> m_factory_context;
	factory<T> const* m_factory;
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
