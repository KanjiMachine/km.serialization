//!
//! @file   km/serialization/types/std_bitset.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::bitset.
//!

#pragma once

#include "std_bitset.h"

#include "../archive.h"
#include "../error_helpers.h"
#include "../interfaces/bit_set.h"

namespace km::serialization
{

namespace detail_std_bitset
{

//! @brief Serialization of std::bitset as bit set.
template<std::size_t Size>
class _impl final : public bit_set
{
public:
	using type = std::bitset<Size>;

public:
	_impl(type& t_container, archive& t_archive, bool t_include_size = true) noexcept :
		bit_set{ bit_set_feature::include_size * t_include_size },
		m_source_archive{ t_archive },
		m_container{ t_container },
		m_index_get{},
		m_index_set{}
	{
	}

	// bit_set
	virtual std::size_t get_size() const noexcept override
	{
		return Size;
	}

	virtual void resize(std::size_t t_new_size) override
	{
		throw error_helpers::cannot_resize<type>(m_source_archive, t_new_size, Size);
	}

	virtual bool get_next_bit() override
	{
		if (m_index_get == Size)
		{
			throw error_helpers::too_many_elements<type>(m_source_archive, Size);
		}

		return m_container[m_index_get++];
	}

	virtual void set_next_bit(bool t_value) override
	{
		if (m_index_set == Size)
		{
			throw error_helpers::too_many_elements<type>(m_source_archive, Size);
		}

		m_container[m_index_set++] = t_value;
	}
	// ~bit_set

private:
	archive& m_source_archive;
	type& m_container;
	std::size_t m_index_get;
	std::size_t m_index_set;
};

template<std::size_t Size, bool IsConst>
class _no_size_impl final
{
	using _type = std::bitset<Size>;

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
				throw error_helpers::cannot_restore_const_object<type>(t_archive);
			}
		}

		t_archive(_impl{ const_cast<_type&>(m_container), t_archive, false });
	}

private:
	type& m_container;
};

}

template<std::size_t Size>
void serialize(archive& t_archive, std::bitset<Size>& t_object)
{
	t_archive(detail_std_bitset::_impl{ t_object, t_archive });
}

template<std::size_t Size>
auto without_size(std::bitset<Size>& t_object) noexcept
{
	return detail_std_bitset::_no_size_impl<Size, false>{ t_object };
}

template<std::size_t Size>
auto without_size(std::bitset<Size> const& t_object) noexcept
{
	return detail_std_bitset::_no_size_impl<Size, true>{ t_object };
}

template<std::size_t Size>
auto without_size(std::bitset<Size>&& t_object) noexcept
{
	return without_size(t_object);
}

}

template<std::size_t Size>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_std_bitset::_impl<Size>), (km::serialization::bit_set))

template<std::size_t Size, bool IsConst>
KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE((km::serialization::detail_std_bitset::_no_size_impl<Size, IsConst>))
