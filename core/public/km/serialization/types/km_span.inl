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
#include "../interfaces/blob.h"
#include "../interfaces/container.h"

namespace km::serialization
{

namespace detail_km_span
{

//! @brief Serialization of km::span as bit set (bool only).
template<typename T>
class _bit_set_impl final : public bit_set
{
	static_assert(traits::static_error_v<T>, "_bit_set_impl must be used only with bool (const).");
};

template<>
class _bit_set_impl<bool> final : public bit_set
{
public:
	using type = span<bool>;
	using iterator = typename type::iterator;
	using const_iterator = typename type::const_iterator;

public:
	_bit_set_impl(type t_container, archive& t_archive, bool t_include_size = true) noexcept :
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
		return m_container.get_size();
	}

	virtual void resize(std::size_t t_new_size) override
	{
		throw error_helpers::cannot_resize<type>(m_source_archive, t_new_size, m_container.get_size());
	}

	virtual bool get_next_bit() override
	{
		if (m_it_get == m_container.end())
		{
			throw error_helpers::too_many_elements<type>(m_source_archive, m_container.get_size());
		}

		return *(m_it_get++);
	}

	virtual void set_next_bit(bool t_value) override
	{
		if (m_it_set == m_container.end())
		{
			throw error_helpers::too_many_elements<type>(m_source_archive, m_container.get_size());
		}

		*(m_it_set++) = t_value;
	}
	// ~bit_set

private:
	archive& m_source_archive;
	type m_container;
	const_iterator m_it_get;
	iterator m_it_set;
};

template<>
class _bit_set_impl<bool const> final : public bit_set
{
public:
	using type = span<bool const>;
	using const_iterator = typename type::const_iterator;

public:
	_bit_set_impl(type t_container, archive& t_archive, bool t_include_size = true) noexcept :
		bit_set{ bit_set_feature::include_size * t_include_size },
		m_source_archive{ t_archive },
		m_container{ t_container },
		m_it{ t_container.cbegin() }
	{
	}

	// bit_set
	virtual std::size_t get_size() const noexcept override
	{
		return m_container.get_size();
	}

	virtual void resize(std::size_t t_new_size) override
	{
		throw error_helpers::cannot_resize<type>(m_source_archive, t_new_size, m_container.get_size());
	}

	virtual bool get_next_bit() override
	{
		if (m_it == m_container.end())
		{
			throw error_helpers::too_many_elements<type>(m_source_archive, m_container.get_size());
		}

		return *(m_it++);
	}

	virtual void set_next_bit(bool t_value) override
	{
		// This throws always at the first element.
		throw error_helpers::cannot_restore_const_object<bool>(m_source_archive);
	}
	// ~bit_set

private:
	archive& m_source_archive;
	type m_container;
	const_iterator m_it;
};

template<typename T>
class _no_size_bit_set_impl final
{
	static_assert(std::is_same_v<std::remove_const_t<T>, bool>, "_no_size_bit_set_impl must be used only with bool.");

public:
	using type = span<T>;

public:
	explicit _no_size_bit_set_impl(type t_container) noexcept :
		m_container{ t_container }
	{
	}

	void serialize(archive& t_archive)
	{
		t_archive(_bit_set_impl{ m_container, t_archive, false });
	}

private:
	type m_container;
};

//! @brief Serialization of km::span as blob (std::byte only).
template<typename T>
class _blob_impl final : public blob
{
	static_assert(std::is_same_v<std::remove_const_t<T>, std::byte>, "_blob_impl must be used only with std::byte.");

public:
	using type = span<T>;

public:
	_blob_impl(type t_container, archive& t_archive, bool t_include_size = true) noexcept :
		blob{ blob_feature::include_size * t_include_size },
		m_source_archive{ t_archive },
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
		throw error_helpers::cannot_resize<type>(m_source_archive, t_new_size, m_container.get_size());
	}

	virtual std::byte* get_data() noexcept override
	{
		if constexpr (std::is_const_v<T>)
		{
			throw error_helpers::cannot_restore_const_object<type>(m_source_archive);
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
	archive& m_source_archive;
	type m_container;
};

template<typename T>
class _no_size_blob_impl final
{
	static_assert(std::is_same_v<std::remove_const_t<T>, std::byte>, "_no_size_blob_impl must be used only with std::byte.");

public:
	using type = span<T>;

public:
	explicit _no_size_blob_impl(type t_container) noexcept :
		m_container{ t_container }
	{
	}

	void serialize(archive& t_archive)
	{
		t_archive(_blob_impl{ m_container, t_archive, false });
	}

private:
	type m_container;
};

//! @brief Serialization of km::span as generic container.
template<typename T>
class _container_impl final : public container
{
public:
	using type = span<T>;
	using iterator = typename type::iterator;

public:
	explicit _container_impl(type t_container, archive& t_archive, bool t_include_size = true) noexcept :
		container{ container_feature::include_size * t_include_size },
		m_source_archive{ t_archive },
		m_container{ t_container },
		m_it{ t_container.begin() }
	{
	}

	// container
	virtual std::size_t get_size() const noexcept override
	{
		return m_container.get_size();
	}

	virtual void resize(std::size_t t_new_size) override
	{
		throw error_helpers::cannot_resize<type>(m_source_archive, t_new_size, m_container.get_size());
	}

	virtual void serialize_next_element(archive& t_archive) override
	{
		if constexpr (std::is_const_v<T>)
		{
			// Provide a better error message compared to archive::operator() (more scope information).
			if (t_archive.is_input())
			{
				// This will always trigger on the first element of the span.
				throw error_helpers::cannot_restore_const_object<std::remove_const_t<T>>(m_source_archive);
			}
		}

		if (m_it == m_container.end())
		{
			throw error_helpers::too_many_elements<type>(m_source_archive, m_container.get_size());
		}

		t_archive(const_cast<std::remove_const_t<T>&>(*(m_it++)));
	}
	// ~container

private:
	archive& m_source_archive;
	type m_container;
	iterator m_it;
};

template<typename T>
class _no_size_container_impl final
{
public:
	using type = span<T>;

public:
	explicit _no_size_container_impl(type t_container) noexcept :
		m_container{ t_container }
	{
	}

	void serialize(archive& t_archive)
	{
		t_archive(_container_impl{ m_container, t_archive, false });
	}

private:
	type m_container;
};

}

template<typename T>
void serialize(archive& t_archive, span<T>& t_object)
{
	if constexpr (std::is_same_v<std::remove_const_t<T>, bool>)
	{
		t_archive(detail_km_span::_bit_set_impl{ t_object, t_archive });
	}
	else if constexpr (std::is_same_v<std::remove_const_t<T>, std::byte>)
	{
		t_archive(detail_km_span::_blob_impl{ t_object, t_archive });
	}
	else
	{
		t_archive(detail_km_span::_container_impl{ t_object, t_archive });
	}
}

template<typename T>
auto without_size(span<T> t_object) noexcept
{
	if constexpr (std::is_same_v<std::remove_const_t<T>, bool>)
	{
		return detail_km_span::_no_size_bit_set_impl{ t_object };
	}
	else if constexpr (std::is_same_v<std::remove_const_t<T>, std::byte>)
	{
		return detail_km_span::_no_size_blob_impl{ t_object };
	}
	else
	{
		return detail_km_span::_no_size_container_impl{ t_object };
	}
}

}

template<typename T>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_km_span::_bit_set_impl<T>), (km::serialization::bit_set))

template<typename T>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_km_span::_blob_impl<T>), (km::serialization::blob))

template<typename T>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_km_span::_container_impl<T>), (km::serialization::container))

template<typename T>
KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE((km::serialization::detail_km_span::_no_size_bit_set_impl<T>))

template<typename T>
KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE((km::serialization::detail_km_span::_no_size_blob_impl<T>))

template<typename T>
KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE((km::serialization::detail_km_span::_no_size_container_impl<T>))
