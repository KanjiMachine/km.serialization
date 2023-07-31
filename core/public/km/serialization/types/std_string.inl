//!
//! @file   km/serialization/types/std_string.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::basic_string.
//!

#pragma once

#include "std_string.h"

#include "../archive.h"
#include "../error_helpers.h"
#include "../interfaces/string.h"

namespace km::serialization
{

namespace detail_std_string
{

template<typename T, typename Traits, typename Allocator>
class _impl : public basic_string<T, Traits>
{
	using base = basic_string<T, Traits>;

public:
	using type = std::basic_string<T, Traits, Allocator>;
	using char_type = typename base::char_type;

public:
	explicit _impl(type& t_object, archive& t_archive, bool t_include_size) noexcept :
		base{ string_feature::include_size * t_include_size },
		m_object{ t_object },
		m_can_resize{ t_include_size && t_archive.is_input() }
	{
	}

	// basic_string
	virtual std::size_t get_length() const noexcept override
	{
		return m_object.length();
	}

	virtual void resize(std::size_t t_new_size) override
	{
		if (!m_can_resize)
		{
			throw error_helpers::instance_cannot_be_resized<type>();
		}

		m_object.resize(t_new_size);
	}

	virtual char_type* get_data() noexcept override
	{
		return m_object.data();
	}

	virtual char_type const* get_const_data() const noexcept override
	{
		return m_object.data();
	}
	// ~basic_string

private:
	type& m_object;
	bool m_can_resize;
};

}

template<typename T, typename Traits, typename Allocator>
void serialize(archive& t_archive, std::basic_string<T, Traits, Allocator>& t_object)
{
	t_archive(detail_std_string::_impl{ t_object, t_archive, true });
}

}

template<typename T, typename Traits, typename Allocator>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_std_string::_impl<T, Traits, Allocator>), (km::serialization::basic_string<T, Traits>))
