//!
//! @file   km/serialization/types/km_span.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::span.
//!

#pragma once

#include "km_span.h"

#include "../archive.h"
#include "../error_helpers.h"
#include "../interfaces/container.h"

namespace km::serialization
{

namespace detail_km_span
{

template<typename T>
class _impl : public container
{
public:
	using type = span<T>;
	using iterator = typename type::iterator;

public:
	explicit _impl(type& t_container, bool t_include_size) noexcept :
		container{ container_feature::include_size * t_include_size },
		m_container{ t_container },
		m_it{ t_container.begin() }
	{
	}

	// container
	virtual std::size_t get_size() const noexcept override
	{
		return m_container.get_size();
	}

	virtual void resize(std::size_t /*t_new_size*/) override
	{
		throw error_helpers::cannot_resize<type>();
	}

	virtual void serialize_next_element(archive& t_archive) override
	{
		if (m_it == m_container.end())
		{
			throw error_helpers::too_many_elements<type>(m_container.get_size());
		}

		t_archive(*(m_it++));
	}
	// ~container

private:
	type& m_container;
	iterator m_it;
};

template<typename T, bool IsConst>
class _no_size_impl
{
	using _type = span<T>;

public:
	using type = std::conditional_t<IsConst, _type const, _type>;

public:
	explicit _no_size_impl(type& t_container) noexcept :
		m_container{ t_container }
	{
	}

	void serialize(archive& t_archive)
	{
		if constexpr (IsConst)
		{
			// Prevent input serialization of const span.
			if (t_archive.is_input())
			{
				throw error_helpers::cannot_restore_const_object<type>();
			}
		}

		t_archive(_impl{ const_cast<_type&>(m_container), false });
	}

private:
	type& m_container;
};

}

template<typename T>
void serialize(archive& t_archive, span<T>& t_object)
{
	t_archive(detail_km_span::_impl{ t_object, true });
}

template<typename T>
auto without_size(span<T>& t_object) noexcept
{
	return detail_km_span::_no_size_impl<T, false>{ t_object };
}

template<typename T>
auto without_size(span<T> const& t_object) noexcept
{
	return detail_km_span::_no_size_impl<T, true>{ t_object };
}

template<typename T>
auto without_size(span<T>&& t_object) noexcept
{
	return without_size(t_object);
}

}

template<typename T>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_km_span::_impl<T>), (km::serialization::container))
