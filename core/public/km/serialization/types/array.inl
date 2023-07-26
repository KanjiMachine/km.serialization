//!
//! @file   km/serialization/types/array.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for C-style arrays.
//!

#pragma once

#include "array.h"

#include "../archive.h"
#include "../error_helpers.h"
#include "../interfaces/container.h"

namespace km::serialization
{

namespace detail_array
{

template<typename T, std::size_t Size>
class _impl : public container
{
public:
	explicit _impl(T (&t_container)[Size], bool t_include_size) noexcept :
		container{ container_feature::include_size * t_include_size },
		m_data{ t_container },
		m_end{ t_container + Size }
	{
	}

	explicit _impl(T* t_container, std::integral_constant<std::size_t, Size>, bool t_include_size) noexcept :
		container{ container_feature::include_size * t_include_size },
		m_data{ t_container },
		m_end{ t_container + Size }
	{
	}

	// container
	virtual std::size_t get_size() const noexcept override
	{
		return Size;
	}

	virtual void resize(std::size_t /*t_new_size*/) override
	{
		throw error_helpers::cannot_resize<T[Size]>();
	}

	virtual void serialize_next_element(archive& t_archive) override
	{
		if (m_data == m_end)
		{
			throw error_helpers::too_many_elements<T[Size]>(Size);
		}

		t_archive(*(m_data++));
	}
	// ~container

private:
	T* m_data;
	T* m_end;
};

template<typename T, std::size_t Size>
class _no_size_impl
{
public:
	explicit _no_size_impl(T (&t_container)[Size]) noexcept :
		m_data{ t_container }
	{
	}

	void serialize(archive& t_archive)
	{
		if constexpr (std::is_const_v<T>)
		{
			// Prevent input serialization of const array.
			if (t_archive.is_input())
			{
				throw error_helpers::cannot_restore_const_object<T[Size]>();
			}
		}

		t_archive(_impl{ const_cast<std::remove_const_t<T>*>(m_data), std::integral_constant<std::size_t, Size>{}, false });
	}

private:
	T* m_data;
};

}

template<typename T, std::size_t Size>
void serialize(archive& t_archive, T (&t_object)[Size])
{
	t_archive(detail_array::_impl{ t_object, true });
}

template<typename T, std::size_t Size>
auto without_size(T (&t_object)[Size]) noexcept
{
	return detail_array::_no_size_impl{ t_object };
}

}

template<typename T, std::size_t Size>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_array::_impl<T, Size>), (km::serialization::container))
