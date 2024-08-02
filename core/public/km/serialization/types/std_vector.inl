//!
//! \file   km/serialization/types/std_vector.inl
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for std::vector.
//!

#pragma once

#include "std_vector.h"

// C++
#include <type_traits>

#include "../archive.h"
#include "../context.h"
#include "../contexts/factory.h"
#include "../error_helpers.h"
#include "../interfaces/bit_set.h"
#include "../interfaces/blob.h"
#include "../interfaces/container.h"

namespace km::serialization
{

namespace detail_std_vector
{

//! \brief Class that manages factory contexts for the vector's element type.
//! \details The factory context is stored and used only if the type is non-default-constructible.
//! \tparam Vector The vector type.
template<typename Vector, typename = void>
class _context_holder
{
public:
	using type = typename Vector::value_type;

public:
	_context_holder(archive& t_archive)
	{
	}

	type create() const
	{
		return type{};
	}
};

template<typename Vector>
class _context_holder<Vector, std::enable_if_t<!std::is_default_constructible_v<typename Vector::value_type>>>
{
public:
	using type = typename Vector::value_type;

public:
	_context_holder(archive& t_archive) :
		m_context{ t_archive },
		m_factory{ m_context.get_context() }
	{
		// Ensure that we got a valid factory context. We won't check this again.
		if ((m_factory == nullptr) || !m_factory->is_valid())
		{
			throw error_helpers::no_container_element_factory_context<Vector, type>(t_archive);
		}
	}

	type create() const
	{
		return m_factory->create();
	}

private:
	exclusive_context_access<factory<type> const> m_context;
	factory<type> const* m_factory;
};

//! \brief Serialization of std::vector as bit set (bool only).
template<typename Allocator>
class _bit_set_impl final : public bit_set
{
public:
	using type = std::vector<bool, Allocator>;
	using iterator = typename type::iterator;
	using const_iterator = typename type::const_iterator;

public:
	_bit_set_impl(type& t_container, std::size_t t_size, archive& t_archive, bool t_include_size = true) noexcept :
		bit_set{ bit_set_feature::include_size * t_include_size },
		m_archive{ t_archive },
		m_container{ t_container },
		m_can_resize{ t_include_size && t_archive.is_input() },
		m_it_get{ t_container.cbegin() },
		m_it_set{ t_container.begin() }
	{
		if (t_archive.is_input())
		{
			// Apply the requested size.
			set_size(t_size);
		}
	}

	// bit_set
	virtual std::size_t get_size() const noexcept override
	{
		return m_container.size();
	}

	virtual void resize(std::size_t t_new_size) override
	{
		if (!m_can_resize)
		{
			throw error_helpers::instance_cannot_be_resized<type>(m_archive, t_new_size, m_container.size());
		}

		set_size(t_new_size);
	}

	virtual bool get_next_bit() override
	{
		if (m_it_get == m_container.end())
		{
			throw error_helpers::too_many_elements<type>(m_archive, m_container.size());
		}

		return *(m_it_get++);
	}

	virtual void set_next_bit(bool t_value) override
	{
		if (m_it_set == m_container.end())
		{
			throw error_helpers::too_many_elements<type>(m_archive, m_container.size());
		}

		*(m_it_set++) = t_value;
	}
	// ~blob

private:
	void set_size(std::size_t t_new_size)
	{
		// Skip if the vector has the correct size.
		if (m_container.size() != t_new_size)
		{
			m_container.resize(t_new_size);
			m_it_get = m_container.cbegin();
			m_it_set = m_container.begin();
		}
	}

private:
	archive& m_archive;
	type& m_container;
	bool m_can_resize;
	const_iterator m_it_get;
	iterator m_it_set;
};

template<typename Allocator, bool IsConst>
class _no_size_bit_set_impl final
{
	using _type = std::vector<bool, Allocator>;

public:
	using type = std::conditional_t<IsConst, _type const, _type>;

public:
	explicit _no_size_bit_set_impl(type& t_container, std::size_t t_expected_size) noexcept :
		m_container{ t_container },
		m_expected_size{ t_expected_size }
	{
	}

	void serialize(archive& t_archive)
	{
		if constexpr (IsConst)
		{
			// Prevent input serialization of const vector.
			if (t_archive.is_input())
			{
				throw error_helpers::cannot_restore_const_object<type>(t_archive);
			}
		}

		t_archive(_bit_set_impl{ const_cast<_type&>(m_container), m_expected_size, t_archive, false });
	}

private:
	type& m_container;
	std::size_t m_expected_size;
};

//! \brief Serialization of std::vector as blob (std::byte only).
template<typename Allocator>
class _blob_impl final : public blob
{
public:
	using type = std::vector<std::byte, Allocator>;

public:
	_blob_impl(type& t_container, std::size_t t_size, archive& t_archive, bool t_include_size = true) noexcept :
		blob{ blob_feature::include_size * t_include_size },
		m_archive{ t_archive },
		m_container{ t_container },
		m_can_resize{ t_include_size && t_archive.is_input() }
	{
		if (t_archive.is_input())
		{
			// Apply the requested size.
			set_size(t_size);
		}
	}

	// blob
	virtual std::size_t get_size() const noexcept override
	{
		return m_container.size();
	}

	virtual void resize(std::size_t t_new_size) override
	{
		if (!m_can_resize)
		{
			throw error_helpers::instance_cannot_be_resized<type>(m_archive, t_new_size, m_container.size());
		}

		set_size(t_new_size);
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
	void set_size(std::size_t t_new_size)
	{
		// Skip if the vector has the correct size.
		if (m_container.size() != t_new_size)
		{
			m_container.resize(t_new_size);
		}
	}

private:
	archive& m_archive;
	type& m_container;
	bool m_can_resize;
};

template<typename Allocator, bool IsConst>
class _no_size_blob_impl final
{
	using _type = std::vector<std::byte, Allocator>;

public:
	using type = std::conditional_t<IsConst, _type const, _type>;

public:
	explicit _no_size_blob_impl(type& t_container, std::size_t t_expected_size) noexcept :
		m_container{ t_container },
		m_expected_size{ t_expected_size }
	{
	}

	void serialize(archive& t_archive)
	{
		if constexpr (IsConst)
		{
			// Prevent input serialization of const vector.
			if (t_archive.is_input())
			{
				throw error_helpers::cannot_restore_const_object<type>(t_archive);
			}
		}

		t_archive(_blob_impl{ const_cast<_type&>(m_container), m_expected_size, t_archive, false });
	}

private:
	type& m_container;
	std::size_t m_expected_size;
};

//! \brief Serialization of std::vector as generic container.
template<typename T, typename Allocator>
class _container_impl final : public container, private _context_holder<std::vector<T, Allocator>>
{
public:
	using type = std::vector<T, Allocator>;
	using iterator = typename type::iterator;

private:
	using _context_holder = _context_holder<type>;

public:
	explicit _container_impl(type& t_container, std::size_t t_size, archive& t_archive, bool t_include_size = true) :
		container{ container_feature::include_size * t_include_size },
		_context_holder{ t_archive },
		m_archive{ t_archive },
		m_container{ t_container },
		m_can_resize{ t_include_size && t_archive.is_input() },
		m_it{ t_container.begin() }
	{
		if (t_archive.is_input())
		{
			// Apply the requested size.
			set_size(t_size);
		}
	}

	// container
	virtual std::size_t get_size() const noexcept override
	{
		return m_container.size();
	}

	virtual void resize(std::size_t t_new_size) override
	{
		if (!m_can_resize)
		{
			throw error_helpers::instance_cannot_be_resized<type>(m_archive, t_new_size, m_container.size());
		}

		set_size(t_new_size);
	}

	virtual void serialize_next_element(archive& t_archive) override
	{
		if (m_it == m_container.end())
		{
			throw error_helpers::too_many_elements<type>(t_archive, m_container.size());
		}

		t_archive(*(m_it++));
	}
	// ~container

private:
	void set_size(std::size_t t_new_size)
	{
		// Skip if the vector has the correct size.
		if (m_container.size() != t_new_size)
		{
			m_container.resize(t_new_size, static_cast<_context_holder*>(this)->create());
			// The iterator might have been invalidated, so get a fresh one.
			m_it = m_container.begin();
		}
	}

private:
	archive& m_archive;
	type& m_container;
	bool m_can_resize;
	iterator m_it;
};

template<typename T, typename Allocator, bool IsConst>
class _no_size_container_impl final
{
	using _type = std::vector<T, Allocator>;

public:
	using type = std::conditional_t<IsConst, _type const, _type>;

public:
	explicit _no_size_container_impl(type& t_container, std::size_t t_expected_size) noexcept :
		m_container{ t_container },
		m_expected_size{ t_expected_size }
	{
	}

	void serialize(archive& t_archive)
	{
		if constexpr (IsConst)
		{
			// Prevent input serialization of const vector.
			if (t_archive.is_input())
			{
				throw error_helpers::cannot_restore_const_object<type>(t_archive);
			}
		}

		t_archive(_container_impl{ const_cast<_type&>(m_container), m_expected_size, t_archive, false });
	}

private:
	type& m_container;
	std::size_t m_expected_size;
};

}

template<typename T, typename Allocator>
void serialize(archive& t_archive, std::vector<T, Allocator>& t_object)
{
	if constexpr (std::is_same_v<T, bool>)
	{
		t_archive(detail_std_vector::_bit_set_impl{ t_object, t_object.size(), t_archive });
	}
	else if constexpr (std::is_same_v<T, std::byte>)
	{
		t_archive(detail_std_vector::_blob_impl{ t_object, t_object.size(), t_archive });
	}
	else
	{
		t_archive(detail_std_vector::_container_impl{ t_object, t_object.size(), t_archive });
	}
}

template<typename T, typename Allocator>
auto without_size(std::vector<T, Allocator>& t_object, std::size_t t_size) noexcept
{
	if constexpr (std::is_same_v<T, bool>)
	{
		t_archive(detail_std_vector::_no_size_bit_set_impl<Allocator, false>{ t_object, t_size });
	}
	else if constexpr (std::is_same_v<T, std::byte>)
	{
		return detail_std_vector::_no_size_blob_impl<Allocator, false>{ t_object, t_size };
	}
	else
	{
		return detail_std_vector::_no_size_container_impl<T, Allocator, false>{ t_object, t_size };
	}
}

template<typename T, typename Allocator>
auto without_size(std::vector<T, Allocator> const& t_object, std::size_t t_size) noexcept
{
	if constexpr (std::is_same_v<T, bool>)
	{
		t_archive(detail_std_vector::_no_size_bit_set_impl<Allocator, true>{ t_object, t_size });
	}
	else if constexpr (std::is_same_v<T, std::byte>)
	{
		return detail_std_vector::_no_size_blob_impl<Allocator, true>{ t_object, t_size };
	}
	else
	{
		return detail_std_vector::_no_size_container_impl<T, Allocator, true>{ t_object, t_size };
	}
}

template<typename T, typename Allocator>
auto without_size(std::vector<T, Allocator>&& t_object, std::size_t t_size) noexcept
{
	return without_size(t_object, t_size);
}

}

template<typename Allocator>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_std_vector::_bit_set_impl<Allocator>), (km::serialization::bit_set))

template<typename Allocator>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_std_vector::_blob_impl<Allocator>), (km::serialization::blob))

template<typename T, typename Allocator>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_std_vector::_container_impl<T, Allocator>), (km::serialization::container))

template<typename Allocator, bool IsConst>
KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE((km::serialization::detail_std_vector::_no_size_bit_set_impl<Allocator, IsConst>))

template<typename Allocator, bool IsConst>
KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE((km::serialization::detail_std_vector::_no_size_blob_impl<Allocator, IsConst>))

template<typename T, typename Allocator, bool IsConst>
KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE((km::serialization::detail_std_vector::_no_size_container_impl<T, Allocator, IsConst>))
