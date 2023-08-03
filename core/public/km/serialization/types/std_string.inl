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

//! @brief Serialize std::basic_string as string.
template<typename T, typename Traits, typename Allocator>
class _impl final : public basic_string<T, Traits>
{
	using base = basic_string<T, Traits>;

public:
	using type = std::basic_string<T, Traits, Allocator>;
	using char_type = typename base::char_type;

public:
	explicit _impl(type& t_object, std::size_t t_length, archive& t_archive, bool t_include_size = true) noexcept :
		base{ string_feature::include_size * t_include_size },
		m_source_archive{ t_archive },
		m_object{ t_object },
		m_can_resize{ t_include_size && t_archive.is_input() }
	{
		if (t_archive.is_input())
		{
			// Apply the requested length.
			m_object.resize(t_length);
		}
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
			throw error_helpers::instance_cannot_be_resized<type>(m_source_archive, t_new_size, m_object.length());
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
	archive& m_source_archive;
	type& m_object;
	bool m_can_resize;
};

template<typename T, typename Traits, typename Allocator, bool IsConst>
class _no_size_impl final
{
	using _type = std::basic_string<T, Traits, Allocator>;

public:
	using type = std::conditional_t<IsConst, _type const, _type>;

public:
	explicit _no_size_impl(type& t_string, std::size_t t_expected_length) noexcept :
		m_string{ t_string },
		m_expected_length{ t_expected_length }
	{
	}

	void serialize(archive& t_archive)
	{
		if constexpr (IsConst)
		{
			// Prevent input serialization of const string.
			if (t_archive.is_input())
			{
				throw error_helpers::cannot_restore_const_object<type>(t_archive);
			}
		}

		t_archive(_impl{ const_cast<_type&>(m_string), m_expected_length, t_archive, false });
	}

private:
	type& m_string;
	std::size_t m_expected_length;
};

}

template<typename T, typename Traits, typename Allocator>
void serialize(archive& t_archive, std::basic_string<T, Traits, Allocator>& t_object)
{
	t_archive(detail_std_string::_impl{ t_object, t_object.length(), t_archive });
}

template<typename T, typename Traits, typename Allocator>
auto without_size(std::basic_string<T, Traits, Allocator>& t_object, std::size_t t_length) noexcept
{
	return detail_std_string::_no_size_impl<T, Traits, Allocator, false>{ t_object, t_length };
}

template<typename T, typename Traits, typename Allocator>
auto without_size(std::basic_string<T, Traits, Allocator> const& t_object, std::size_t t_length) noexcept
{
	return detail_std_string::_no_size_impl<T, Traits, Allocator, true>{ t_object, t_length };
}

template<typename T, typename Traits, typename Allocator>
auto without_size(std::basic_string<T, Traits, Allocator>&& t_object, std::size_t t_length) noexcept
{
	return without_size(t_object, t_length);
}

}

template<typename T, typename Traits, typename Allocator>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_std_string::_impl<T, Traits, Allocator>), (km::serialization::basic_string<T, Traits>))

template<typename T, typename Traits, typename Allocator, bool IsConst>
KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE((km::serialization::detail_std_string::_no_size_impl<T, Traits, Allocator, IsConst>))
