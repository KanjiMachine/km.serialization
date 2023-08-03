//!
//! @file   km/serialization/types/km_string_view.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::basic_string_view.
//!

#pragma once

#include "km_string_view.h"

#include "../archive.h"
#include "../error_helpers.h"
#include "../interfaces/string.h"

namespace km::serialization
{

namespace detail_km_string_view
{

//! @brief Serialize km::basic_string_view as string.
template<typename T, typename Traits>
class _impl final : public basic_string<std::remove_const_t<T>, Traits>
{
	using base = basic_string<std::remove_const_t<T>, Traits>;

public:
	using type = basic_string_view<T, Traits>;
	using char_type = typename base::char_type;

public:
	explicit _impl(type t_object, archive& t_archive, bool t_include_size = true) noexcept :
		base{ string_feature::include_size * t_include_size },
		m_source_archive{ t_archive },
		m_object{ t_object }
	{
	}

	// basic_string
	virtual std::size_t get_length() const noexcept override
	{
		return m_object.get_length();
	}

	virtual void resize(std::size_t t_new_size) override
	{
		throw error_helpers::cannot_resize<type>(m_source_archive, t_new_size, m_object.get_length());
	}

	virtual char_type* get_data() override
	{
		if constexpr (std::is_const_v<T>)
		{
			throw error_helpers::cannot_restore_const_object<T>(m_source_archive);
		}
		else
		{
			return m_object.get_data();
		}
	}

	virtual char_type const* get_const_data() const noexcept override
	{
		return m_object.get_data();
	}
	// ~basic_string

private:
	archive& m_source_archive;
	type m_object;
};

template<typename T, typename Traits>
class _no_size_impl final
{
public:
	using type = basic_string_view<T, Traits>;

public:
	explicit _no_size_impl(type t_string_view) noexcept :
		m_string_view{ t_string_view }
	{
	}

	void serialize(archive& t_archive)
	{
		t_archive(_impl{ m_string_view, t_archive, false });
	}

private:
	type m_string_view;
};

}

template<typename T, typename Traits>
void serialize(archive& t_archive, basic_string_view<T, Traits>& t_object)
{
	t_archive(detail_km_string_view::_impl{ t_object, t_archive });
}

template<typename T, typename Traits>
auto without_size(basic_string_view<T, Traits> t_object) noexcept
{
	return detail_km_string_view::_no_size_impl{ t_object };
}

}

template<typename T, typename Traits>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_km_string_view::_impl<T, Traits>), (km::serialization::basic_string<std::remove_const_t<T>, Traits>))

template<typename T, typename Traits>
KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE((km::serialization::detail_km_string_view::_no_size_impl<T, Traits>))
