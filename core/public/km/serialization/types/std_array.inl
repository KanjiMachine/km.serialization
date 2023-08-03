//!
//! @file   km/serialization/types/std_array.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::array.
//!

#pragma once

#include "std_array.h"

#include "../archive.h"
#include "../error_helpers.h"
#include "../interfaces/bit_set.h"
#include "../interfaces/blob.h"
#include "../interfaces/container.h"

namespace km::serialization
{

namespace detail_std_array
{

//! @brief Serialization of std::array as bit set (bool only).
template<std::size_t Size>
class _bit_set_impl final : public bit_set
{
public:
	using type = std::array<bool, Size>;
	using iterator = typename type::iterator;
	using const_iterator = typename type::const_iterator;

public:
	_bit_set_impl(type& t_container, archive& t_archive, bool t_include_size = true) noexcept :
		bit_set{ bit_set_feature::include_size * t_include_size },
		m_source_archive{ t_archive },
		m_container{ t_container },
		m_it_get{ t_container.cbegin() },
		m_it_set{ t_container.begin() }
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
		if (m_it_get == m_container.end())
		{
			throw error_helpers::too_many_elements<type>(m_source_archive, Size);
		}

		return *(m_it_get++);
	}

	virtual void set_next_bit(bool t_value) override
	{
		if (m_it_set == m_container.end())
		{
			throw error_helpers::too_many_elements<type>(m_source_archive, Size);
		}

		*(m_it_set++) = t_value;
	}
	// ~bit_set

private:
	archive& m_source_archive;
	type& m_container;
	const_iterator m_it_get;
	iterator m_it_set;
};

template<std::size_t Size, bool IsConst>
class _no_size_bit_set_impl final
{
	using _type = std::array<bool, Size>;

public:
	using type = std::conditional_t<IsConst, _type const, _type>;

public:
	explicit _no_size_bit_set_impl(type& t_container) noexcept :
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

		t_archive(_bit_set_impl{ const_cast<_type&>(m_container), t_archive, false });
	}

private:
	type& m_container;
};

//! @brief Serialization of std::array as blob (std::byte only).
template<std::size_t Size>
class _blob_impl final : public blob
{
public:
	using type = std::array<std::byte, Size>;

public:
	_blob_impl(type& t_container, archive& t_archive, bool t_include_size = true) noexcept :
		blob{ blob_feature::include_size * t_include_size },
		m_source_archive{ t_archive },
		m_container{ t_container }
	{
	}

	// blob
	virtual std::size_t get_size() const noexcept override
	{
		return Size;
	}

	virtual void resize(std::size_t t_new_size) override
	{
		throw error_helpers::cannot_resize<type>(m_source_archive, t_new_size, Size);
	}

	virtual std::byte* get_data() noexcept override
	{
		return m_container.data();
	}

	virtual std::byte const* get_const_data() const noexcept override
	{
		return m_container.data();
	}
	// ~blob

private:
	archive& m_source_archive;
	type& m_container;
};

template<std::size_t Size, bool IsConst>
class _no_size_blob_impl final
{
	using _type = std::array<std::byte, Size>;

public:
	using type = std::conditional_t<IsConst, _type const, _type>;

public:
	explicit _no_size_blob_impl(type& t_container) noexcept :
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

		t_archive(_blob_impl{ const_cast<_type&>(m_container), t_archive, false });
	}

private:
	type& m_container;
};

//! @brief Serialization of std::array as generic container.
template<typename T, std::size_t Size>
class _container_impl final : public container
{
public:
	using type = std::array<T, Size>;
	using iterator = typename type::iterator;

public:
	explicit _container_impl(type& t_container, archive& t_archive, bool t_include_size = true) noexcept :
		container{ container_feature::include_size * t_include_size },
		m_source_archive{ t_archive },
		m_container{ t_container },
		m_it{ t_container.begin() }
	{
	}

	// container
	virtual std::size_t get_size() const noexcept override
	{
		return Size;
	}

	virtual void resize(std::size_t t_new_size) override
	{
		throw error_helpers::cannot_resize<type>(m_source_archive, t_new_size, Size);
	}

	virtual void serialize_next_element(archive& t_archive) override
	{
		if (m_it == m_container.end())
		{
			throw error_helpers::too_many_elements<type>(m_source_archive, Size);
		}

		return t_archive(*(m_it++));
	}
	// ~container

private:
	archive& m_source_archive;
	type& m_container;
	iterator m_it;
};

template<typename T, std::size_t Size, bool IsConst>
class _no_size_container_impl final
{
	using _type = std::array<T, Size>;

public:
	using type = std::conditional_t<IsConst, _type const, _type>;

public:
	explicit _no_size_container_impl(type& t_container) noexcept :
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
				throw error_helpers::cannot_restore_const_object<type>(t_archive);
			}
		}

		t_archive(_container_impl{ const_cast<_type&>(m_container), t_archive, false });
	}

private:
	type& m_container;
};

}

template<typename T, std::size_t Size>
void serialize(archive& t_archive, std::array<T, Size>& t_object)
{
	if constexpr (std::is_same_v<T, bool>)
	{
		t_archive(detail_std_array::_bit_set_impl{ t_object, t_archive });
	}
	else if constexpr (std::is_same_v<T, std::byte>)
	{
		t_archive(detail_std_array::_blob_impl{ t_object, t_archive });
	}
	else
	{
		t_archive(detail_std_array::_container_impl{ t_object, t_archive });
	}
}

template<typename T, std::size_t Size>
auto without_size(std::array<T, Size>& t_object) noexcept
{
	if constexpr (std::is_same_v<T, bool>)
	{
		return detail_std_array::_no_size_bit_set_impl<Size, false>{ t_object };
	}
	else if constexpr (std::is_same_v<T, std::byte>)
	{
		return detail_std_array::_no_size_blob_impl<Size, false>{ t_object };
	}
	else
	{
		return detail_std_array::_no_size_container_impl<T, Size, false>{ t_object };
	}
}

template<typename T, std::size_t Size>
auto without_size(std::array<T, Size> const& t_object) noexcept
{
	if constexpr (std::is_same_v<T, bool>)
	{
		return detail_std_array::_no_size_bit_set_impl<Size, true>{ t_object };
	}
	else if constexpr (std::is_same_v<T, std::byte>)
	{
		return detail_std_array::_no_size_blob_impl<Size, true>{ t_object };
	}
	else
	{
		return detail_std_array::_no_size_container_impl<T, Size, true>{ t_object };
	}
}

template<typename T, std::size_t Size>
auto without_size(std::array<T, Size>&& t_object) noexcept
{
	return without_size(t_object);
}

}

template<std::size_t Size>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_std_array::_bit_set_impl<Size>), (km::serialization::bit_set))

template<std::size_t Size>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_std_array::_blob_impl<Size>), (km::serialization::blob))

template<typename T, std::size_t Size>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_std_array::_container_impl<T, Size>), (km::serialization::container))

template<std::size_t Size, bool IsConst>
KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE((km::serialization::detail_std_array::_no_size_bit_set_impl<Size, IsConst>))

template<std::size_t Size, bool IsConst>
KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE((km::serialization::detail_std_array::_no_size_blob_impl<Size, IsConst>))

template<typename T, std::size_t Size, bool IsConst>
KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE((km::serialization::detail_std_array::_no_size_container_impl<T, Size, IsConst>))
