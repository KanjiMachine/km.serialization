//!
//! @file   km/serialization/types/std_array.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::array.
//!

#pragma once

#include "std_array.h"

#include "../archive.h"
#include "../error_helpers.h"
#include "../interfaces/container.h"

namespace km::serialization
{

namespace detail_std_array
{

template<typename T, std::size_t Size>
class _impl : public container
{
public:
	using type = std::array<T, Size>;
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
		return m_container.size();
	}

	virtual void resize(std::size_t /*t_new_size*/) override
	{
		throw error_helpers::cannot_resize<type>();
	}

	virtual void serialize_next_element(archive& t_archive) override
	{
		if (m_it == m_container.end())
		{
			throw error_helpers::too_many_elements<type>(m_container.size());
		}

		return t_archive(*(m_it++));
	}
	// ~container

private:
	type& m_container;
	iterator m_it;
};

template<typename T, std::size_t Size, bool IsConst>
class _no_size_impl
{
	using _type = std::array<T, Size>;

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
			// Prevent input serialization of const array.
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

template<typename T, std::size_t Size>
void serialize(archive& t_archive, std::array<T, Size>& t_object)
{
	t_archive(detail_std_array::_impl{ t_object, true });
}

template<typename T, std::size_t Size>
auto without_size(std::array<T, Size>& t_object) noexcept
{
	return detail_std_array::_no_size_impl<T, Size, false>{ t_object };
}

template<typename T, std::size_t Size>
auto without_size(std::array<T, Size> const& t_object) noexcept
{
	return detail_std_array::_no_size_impl<T, Size, true>{ t_object };
}

template<typename T, std::size_t Size>
auto without_size(std::array<T, Size>&& t_object) noexcept
{
	return without_size(t_object);
}

}

template<typename T, std::size_t Size>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_std_array::_impl<T, Size>), (km::serialization::container))
