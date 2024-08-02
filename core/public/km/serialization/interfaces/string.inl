//!
//! \file   km/serialization/interfaces/string.inl
//! \author KanjiMachine
//! \brief  String serialization.
//!

#pragma once

#include "string.h"

#include "container.h"
#include "../archive.h"
#include "../error_helpers.h"

namespace km::serialization
{

namespace detail_basic_string
{

//! \brief Serialize basic_string as generic container.
template<typename T, typename Traits>
class _container_impl : public container
{
public:
	using type = basic_string<T, Traits>;

public:
	_container_impl(type& t_string) noexcept :
		container{ container_feature::include_size * t_string.include_size() },
		m_string{ t_string },
		m_size{ t_string.get_length() },
		m_index{}
	{
	}

	// container
	virtual std::size_t get_size() const noexcept override
	{
		return m_size;
	}

	virtual void resize(std::size_t t_new_size) override
	{
		m_string.resize(t_new_size);
		m_size = t_new_size;
		m_index = 0;
	}

	virtual void serialize_next_element(archive& t_archive) override
	{
		if (m_index == m_size)
		{
			throw error_helpers::too_many_elements<type>(t_archive, m_size);
		}

		if (t_archive.is_input())
		{
			t_archive(m_string.get_data()[m_index]);
		}
		else
		{
			t_archive(m_string.get_const_data()[m_index]);
		}

		++m_index;
	}
	// ~container

private:
	type& m_string;
	std::size_t m_size;
	std::size_t m_index;
};

}

template<typename T, typename Traits>
basic_string<T, Traits>::basic_string(string_features t_features) noexcept :
	m_features{ t_features }
{
}

template<typename T, typename Traits>
basic_string<T, Traits>::~basic_string()
{
}

template<typename T, typename Traits>
bool basic_string<T, Traits>::include_size() const noexcept
{
	return m_features.has(string_feature::include_size);
}

template<typename T, typename Traits>
std::size_t basic_string<T, Traits>::get_size() const noexcept
{
	return get_length();
}

template<typename T, typename Traits>
typename basic_string<T, Traits>::char_type const* basic_string<T, Traits>::get_data() const
{
	return get_const_data();
}

template<typename T, typename Traits>
void serialize(archive& t_archive, basic_string<T, Traits>& t_object)
{
	t_archive(detail_basic_string::_container_impl{ t_object });
}

}

template<typename T, typename Traits>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_basic_string::_container_impl<T, Traits>), (km::serialization::container))
