//!
//! @file   km/serialization/interfaces/block.inl
//! @author KanjiMachine
//! @brief  Serialization of contiguous blocks of data.
//!

#pragma once

#include "block.h"

// C++
#include <type_traits>

// km.common
#include <km/format_string.h>
#include <km/string_view.h>

// km.type_id
#include <km/type_id.h>

#include "container.h"
#include "../archive.h"
#include "../error_helpers.h"

namespace km::serialization
{

namespace detail_block
{

template<typename T, bool IsConst>
class _container_impl : public container
{
public:
	using type = block<T>;
	using element = std::conditional_t<IsConst, T const, T>;

public:
	explicit _container_impl(type& t_block, std::bool_constant<IsConst>) noexcept :
		container{ container_feature::include_size * t_block.include_size() },
		m_block{ t_block },
		m_data{ get_data(t_block) },
		m_size{ t_block.get_size() },
		m_index{ 0 }
	{
	}

	// container
	virtual std::size_t get_size() const noexcept override
	{
		return m_size;
	}

	virtual void resize(std::size_t t_new_size) override
	{
		m_block.resize(t_new_size);
		// The data block might have been reallocated; refresh the cached pointer.
		m_data = get_data(m_block);
		m_size = t_new_size;
	}

	virtual void serialize_next_element(archive& t_archive) override
	{
		if (m_index >= m_size)
		{
			throw error_helpers::too_many_elements<type>(m_size);
		}

		t_archive(m_data[m_index++]);
	}
	// ~container

private:
	static element* get_data(type& t_block) noexcept
	{
		if constexpr (IsConst)
		{
			return t_block.get_const_data();
		}
		else
		{
			return t_block.get_data();
		}
	}

private:
	type& m_block;
	element* m_data;
	std::size_t m_size;
	std::size_t m_index;
};

}

template<typename T>
block<T>::block(block_features t_features) noexcept :
	m_features{ t_features }
{
}

template<typename T>
block<T>::~block() noexcept
{
}

template<typename T>
bool block<T>::include_size() const noexcept
{
	return m_features.has(block_feature::include_size);
}

template<typename T>
T const* block<T>::get_data() const noexcept
{
	return get_const_data();
}

template<typename T>
void serialize(archive& t_archive, block<T>& t_object)
{
	if (t_object.get_data())
	{
		t_archive(detail_block::_container_impl{ t_object, std::false_type{} });
	}
	else
	{
		// This data block is read-only.
		t_archive(detail_block::_container_impl{ t_object, std::true_type{} });
	}
}

}

template<typename T, bool IsConst>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_block::_container_impl<T, IsConst>), (km::serialization::container))
