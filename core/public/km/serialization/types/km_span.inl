//!
//! @file   km/serialization/types/km_span.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for km::span.
//!

#pragma once

#include "km_span.h"

// km.common
#include <km/traits.h>

#include "../archive.h"
#include "../error_helpers.h"
#include "../interfaces/bit_set.h"
#include "../interfaces/block.h"
#include "../interfaces/container.h"

namespace km::serialization
{

namespace detail_km_span
{

//! @brief Serialization of km::span as bit set (bool only).
template<typename T>
class _bit_set_impl final : public bit_set
{
	static_assert(std::is_same_v<std::remove_const_t<T>, bool>, "_bit_set_impl must be used only with bool.");

public:
	using type = span<T>;
	using iterator = typename type::iterator;

public:
	_bit_set_impl(type& t_container, bool t_include_size) noexcept :
		bit_set{ bit_set_feature::include_size * t_include_size },
		m_container{ t_container },
		m_it{ t_container.begin() }
	{
	}

	// bit_set
	virtual std::size_t get_size() const noexcept override
	{
		return m_container.get_size();
	}

	virtual void resize(std::size_t t_new_size) override
	{
		throw error_helpers::cannot_resize<type>();
	}

	virtual bool get_next() override
	{
		if (m_it == m_container.end())
		{
			throw error_helpers::too_many_elements<type>(m_container.get_size());
		}

		return *(m_it++);
	}

	virtual void set_next(bool t_value) override
	{
		if constexpr (std::is_const_v<T>)
		{
			// This throws always at the first element.
			throw error_helpers::cannot_restore_const_object<bool>("<span element at index 0>");
		}
		else
		{
			if (m_it == m_container.end())
			{
				throw error_helpers::too_many_elements<type>(m_container.get_size());
			}

			*(m_it++) = t_value;
		}
	}
	// ~bit_set

private:
	type& m_container;
	iterator m_it;
};

template<typename T, bool IsConst>
class _no_size_bit_set_impl final
{
	static_assert(std::is_same_v<std::remove_const_t<T>, bool>, "_no_size_bit_set_impl must be used only with bool.");

	using _type = span<T>;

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
				throw error_helpers::cannot_restore_const_object<type>();
			}
		}

		t_archive(_bit_set_impl{ const_cast<_type&>(m_container), false });
	}

private:
	type& m_container;
};

//! @brief Serialization of km::span as blob (std::byte only).
template<typename T>
class _blob_impl final : public blob
{
	static_assert(std::is_same_v<std::remove_const_t<T>, std::byte>, "_blob_impl must be used only with std::byte.");

public:
	using type = span<T>;

public:
	_blob_impl(type& t_container, bool t_include_size) noexcept :
		blob{ block_feature::include_size * t_include_size },
		m_container{ t_container }
	{
	}

	// block
	virtual std::size_t get_size() const noexcept override
	{
		return m_container.get_size();
	}

	virtual void resize(std::size_t t_new_size) override
	{
		throw error_helpers::cannot_resize<type>();
	}

	virtual std::byte* get_data() noexcept override
	{
		if constexpr (std::is_const_v<T>)
		{
			return nullptr;
		}
		else
		{
			return m_container.get_data();
		}
	}

	virtual std::byte const* get_const_data() const noexcept override
	{
		return m_container.get_data();
	}
	// ~block

private:
	type& m_container;
};

template<typename T, bool IsConst>
class _no_size_blob_impl final
{
	static_assert(std::is_same_v<std::remove_const_t<T>, std::byte>, "_no_size_blob_impl must be used only with std::byte.");

	using _type = span<T>;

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
				throw error_helpers::cannot_restore_const_object<type>();
			}
		}

		t_archive(_blob_impl{ const_cast<_type&>(m_container), false });
	}

private:
	type& m_container;
};

//! @brief Serialization of km::span as generic container.
template<typename T>
class _container_impl final : public container
{
public:
	using type = span<T>;
	using iterator = typename type::iterator;

public:
	explicit _container_impl(type& t_container, bool t_include_size) noexcept :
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
		if constexpr (std::is_const_v<T>)
		{
			// Provide a better error message compared to archive::operator() (more scope information).
			if (t_archive.is_input())
			{
				// This will always trigger on the first element of the span.
				throw error_helpers::cannot_restore_const_object<std::remove_const_t<T>>("<span element at index 0>");
			}
		}

		if (m_it == m_container.end())
		{
			throw error_helpers::too_many_elements<type>(m_container.get_size());
		}

		t_archive(const_cast<std::remove_const_t<T>&>(*(m_it++)));
	}
	// ~container

private:
	type& m_container;
	iterator m_it;
};

template<typename T, bool IsConst>
class _no_size_container_impl final
{
	using _type = span<T>;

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
			// Prevent input serialization of const span.
			if (t_archive.is_input())
			{
				throw error_helpers::cannot_restore_const_object<type>();
			}
		}

		t_archive(_container_impl{ const_cast<_type&>(m_container), false });
	}

private:
	type& m_container;
};

}

template<typename T>
void serialize(archive& t_archive, span<T>& t_object)
{
	if constexpr (std::is_same_v<std::remove_const_t<T>, bool>)
	{
		t_archive(detail_km_span::_bit_set_impl{ t_object, true });
	}
	else if constexpr (std::is_same_v<std::remove_const_t<T>, std::byte>)
	{
		t_archive(detail_km_span::_blob_impl{ t_object, true });
	}
	else
	{
		t_archive(detail_km_span::_container_impl{ t_object, true });
	}
}

template<typename T>
auto without_size(span<T>& t_object) noexcept
{
	if constexpr (std::is_same_v<std::remove_const_t<T>, bool>)
	{
		return detail_km_span::_no_size_bit_set_impl<T, false>{ t_object };
	}
	else if constexpr (std::is_same_v<std::remove_const_t<T>, std::byte>)
	{
		return detail_km_span::_no_size_blob_impl<T, false>{ t_object };
	}
	else
	{
		return detail_km_span::_no_size_container_impl<T, false>{ t_object };
	}
}

template<typename T>
auto without_size(span<T> const& t_object) noexcept
{
	if constexpr (std::is_same_v<std::remove_const_t<T>, bool>)
	{
		return detail_km_span::_no_size_bit_set_impl<T, true>{ t_object };
	}
	else if constexpr (std::is_same_v<std::remove_const_t<T>, std::byte>)
	{
		return detail_km_span::_no_size_blob_impl<T, true>{ t_object };
	}
	else
	{
		return detail_km_span::_no_size_container_impl<T, true>{ t_object };
	}
}

template<typename T>
auto without_size(span<T>&& t_object) noexcept
{
	return without_size(t_object);
}

}

template<typename T>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_km_span::_bit_set_impl<T>), (km::serialization::bit_set))

template<typename T>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_km_span::_blob_impl<T>), (km::serialization::blob))

template<typename T>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_km_span::_container_impl<T>), (km::serialization::container))
