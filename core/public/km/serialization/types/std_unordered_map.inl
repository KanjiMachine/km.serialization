//!
//! \file   km/serialization/types/std_unordered_map.inl
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for std::unordered_map.
//!

#pragma once

#include "std_unordered_map.h"

// C++
#include <type_traits>

// km.common
#include <km/traits.h>

#include "../archive.h"
#include "../context.h"
#include "../contexts/factory.h"
#include "../error_helpers.h"
#include "../interfaces/container.h"
#include "../interfaces/key_value_pair.h"

namespace km::serialization
{

namespace detail_std_unordered_map
{

template<typename UnorderedMap, bool IsKeyType>
using _key_or_value_type = std::conditional_t<
	IsKeyType,
	typename UnorderedMap::key_type,
	typename UnorderedMap::mapped_type
>;

//! \brief Class that manages factory contexts for the unordered map's key or value type.
//! \details The factory context is stored and used only if the type is non-default-constructible.
//! \tparam UnorderedMap The unordered map type.
//! \tparam IsKeyType If true, then the managed type is the unordered map's key type; if false, then it's the value type.
template<typename UnorderedMap, bool IsKeyType, typename = void>
class _context_holder
{
public:
	using type = _key_or_value_type<UnorderedMap, IsKeyType>;

public:
	_context_holder(archive& t_archive)
	{
	}

	type create() const
	{
		return type{};
	}
};

template<typename UnorderedMap, bool IsKeyType>
class _context_holder<UnorderedMap, IsKeyType, std::enable_if_t<!std::is_default_constructible_v<_key_or_value_type<UnorderedMap, IsKeyType>>>>
{
public:
	using type = _key_or_value_type<UnorderedMap, IsKeyType>;

public:
	_context_holder(archive& t_archive) :
		m_context{ t_archive },
		m_factory{ m_context.get_context() }
	{
		// Ensure that we got a valid factory context. We won't check this again.
		if ((m_factory == nullptr) || !m_factory->is_valid())
		{
			if constexpr (IsKeyType)
			{
				throw error_helpers::no_container_key_factory_context<UnorderedMap, type>(t_archive);
			}
			else
			{
				throw error_helpers::no_container_value_factory_context<UnorderedMap, type>(t_archive);
			}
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

template<typename UnorderedMap>
using _key_context_holder = _context_holder<UnorderedMap, true>;

template<typename UnorderedMap>
using _value_context_holder = _context_holder<UnorderedMap, false>;

template<typename Key, typename Value, typename Hash, typename KeyEqual, typename Allocator>
class _save_impl final :
	public container,
	private _key_context_holder<std::unordered_map<Key, Value, Hash, KeyEqual, Allocator>>,
	private _value_context_holder<std::unordered_map<Key, Value, Hash, KeyEqual, Allocator>>
{
public:
	using type = std::unordered_map<Key, Value, Hash, KeyEqual, Allocator>;
	using const_iterator = typename type::const_iterator;

private:
	using _key_context_holder = _key_context_holder<type>;
	using _value_context_holder = _value_context_holder<type>;

public:
	explicit _save_impl(type const& t_container, archive& t_archive, bool t_include_size = true) noexcept :
		container{ (container_feature::include_size * t_include_size) | container_feature::key_based },
		_key_context_holder{ t_archive },
		_value_context_holder{ t_archive },
		m_archive{ t_archive },
		m_container{ t_container },
		m_it{ t_container.cbegin() }
	{
	}

	// container
	virtual std::size_t get_size() const noexcept override
	{
		return m_container.size();
	}

	virtual void resize(std::size_t t_new_size) override
	{
		throw error_helpers::cannot_resize<type>(m_archive, t_new_size, m_container.size());
	}

	virtual void serialize_next_element(archive& t_archive) override
	{
		if (m_it == m_container.end())
		{
			throw error_helpers::too_many_elements<type>(t_archive, m_container.size());
		}

		t_archive(as_key_value_pair(m_it->first, m_it->second));
		++m_it;
	}
	// ~container

private:
	archive& m_archive;
	type const& m_container;
	const_iterator m_it;
};

template<typename Key, typename Value, typename Hash, typename KeyEqual, typename Allocator>
class _restore_impl final :
	public container,
	private _key_context_holder<std::unordered_map<Key, Value, Hash, KeyEqual, Allocator>>,
	private _value_context_holder<std::unordered_map<Key, Value, Hash, KeyEqual, Allocator>>
{
public:
	using type = std::unordered_map<Key, Value, Hash, KeyEqual, Allocator>;
	using iterator = typename type::iterator;

private:
	using _key_context_holder = _key_context_holder<type>;
	using _value_context_holder = _value_context_holder<type>;

public:
	explicit _restore_impl(type& t_container, std::size_t t_size, archive& t_archive, bool t_include_size = true) :
		container{ (container_feature::include_size * t_include_size) | container_feature::key_based },
		_key_context_holder{ t_archive },
		_value_context_holder{ t_archive },
		m_archive{ t_archive },
		m_container{ t_container },
		m_size{},
		m_current_index{},
		m_can_resize{ t_include_size },
		m_it{}
	{
		set_size(t_size);
	}

	//! \brief Set the size of the container.
	//! \details It also resets the internal state.
	//! \param t_new_size The new size.
	void set_size(std::size_t t_new_size)
	{
		m_size = t_new_size;
		m_current_index = 0;
		// The container is cleared. The elements will be created on the fly and then placed in the container.
		m_container.clear();
		// Reserving the buckets improves performance on insertion by avoiding rehashing.
		m_container.reserve(m_size);
		m_it = m_container.begin();
	}

	// container
	virtual std::size_t get_size() const noexcept override
	{
		return m_size;
	}

	virtual void resize(std::size_t t_new_size) override
	{
		if (!m_can_resize)
		{
			throw error_helpers::instance_cannot_be_resized<type>(m_archive, t_new_size, m_size);
		}

		set_size(t_new_size);
	}

	virtual void serialize_next_element(archive& t_archive) override
	{
		if (m_current_index >= m_size)
		{
			throw error_helpers::too_many_elements<type>(t_archive, m_size);
		}
		++m_current_index;

		// Restore the key and value.
		Key new_key = static_cast<_key_context_holder*>(this)->create();
		Value new_value = static_cast<_value_context_holder*>(this)->create();
		t_archive(as_key_value_pair(new_key, new_value));

		// Add it to the map.
		std::size_t const size_before_insert = m_container.size();
		if constexpr (std::is_move_constructible_v<Key> && std::is_move_constructible_v<Value>)
		{
			m_it = m_container.emplace_hint(m_it, std::move(new_key), std::move(new_value));
		}
		else if constexpr (std::is_copy_constructible_v<Key> && std::is_move_constructible_v<Value>)
		{
			m_it = m_container.emplace_hint(m_it, new_key, std::move(new_value));
		}
		else if constexpr (std::is_move_constructible_v<Key> && std::is_copy_constructible_v<Value>)
		{
			m_it = m_container.emplace_hint(m_it, std::move(new_key), new_value);
		}
		else if constexpr (std::is_copy_constructible_v<Key> && std::is_copy_constructible_v<Value>)
		{
			m_it = m_container.emplace_hint(m_it, new_key, new_value);
		}
		else
		{
			static_assert(traits::static_error_v<Key>, "Restoring std::unordered_map<Key, Value, ...> requires both Key and Value to be move- or copy-constructible.");
		}
		std::size_t const size_after_insert = m_container.size();
		if (size_after_insert != (size_before_insert + 1))
		{
			// Insertion failed.
			throw error_helpers::duplicate_key<type>(t_archive);
		}
	}
	// ~container

private:
	archive& m_archive;
	type& m_container;
	std::size_t m_size;
	std::size_t m_current_index;
	bool m_can_resize;
	iterator m_it;
};

template<typename Key, typename Value, typename Hash, typename KeyEqual, typename Allocator, bool IsConst>
class _no_size_impl final
{
	using _type = std::unordered_map<Key, Value, Hash, KeyEqual, Allocator>;

public:
	using type = std::conditional_t<IsConst, _type const, _type>;

public:
	explicit _no_size_impl(type& t_container, std::size_t t_size) noexcept :
		m_container{ t_container },
		m_size{ t_size }
	{
	}

	void save(archive& t_archive) const
	{
		if (m_size != m_container.size())
		{
			throw error_helpers::wrong_size_on_save<type>(t_archive, m_container.size(), m_size);
		}

		t_archive(detail_std_unordered_map::_save_impl{ m_container, t_archive, false });
	}

	void restore(archive& t_archive)
	{
		if constexpr (IsConst)
		{
			// Prevent input serialization of const map.
			throw error_helpers::cannot_restore_const_object<type>(t_archive);
		}
		else
		{
			t_archive(detail_std_unordered_map::_restore_impl{ m_container, m_size, t_archive, false });
		}
	}

private:
	type& m_container;
	std::size_t m_size;
};

}

template<typename Key, typename Value, typename Hash, typename KeyEqual, typename Allocator>
void save(archive& t_archive, std::unordered_map<Key, Value, Hash, KeyEqual, Allocator> const& t_object)
{
	t_archive(detail_std_unordered_map::_save_impl{ t_object, t_archive });
}

template<typename Key, typename Value, typename Hash, typename KeyEqual, typename Allocator>
void restore(archive& t_archive, std::unordered_map<Key, Value, Hash, KeyEqual, Allocator>& t_object)
{
	t_archive(detail_std_unordered_map::_restore_impl{ t_object, t_object.size(), t_archive });
}

template<typename Key, typename Value, typename Hash, typename KeyEqual, typename Allocator>
auto without_size(std::unordered_map<Key, Value, Hash, KeyEqual, Allocator>& t_object, std::size_t t_size) noexcept
{
	return detail_std_unordered_map::_no_size_impl<Key, Value, Hash, KeyEqual, Allocator, false>{ t_object, t_size };
}

template<typename Key, typename Value, typename Hash, typename KeyEqual, typename Allocator>
auto without_size(std::unordered_map<Key, Value, Hash, KeyEqual, Allocator> const& t_object, std::size_t t_size) noexcept
{
	return detail_std_unordered_map::_no_size_impl<Key, Value, Hash, KeyEqual, Allocator, true>{ t_object, t_size };
}

template<typename Key, typename Value, typename Hash, typename KeyEqual, typename Allocator>
auto without_size(std::unordered_map<Key, Value, Hash, KeyEqual, Allocator>&& t_object, std::size_t t_size) noexcept
{
	return without_size(t_object, t_size);
}

}

template<typename Key, typename Value, typename Hash, typename KeyEqual, typename Allocator>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_std_unordered_map::_save_impl<Key, Value, Hash, KeyEqual, Allocator>), (km::serialization::container))

template<typename Key, typename Value, typename Hash, typename KeyEqual, typename Allocator>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_std_unordered_map::_restore_impl<Key, Value, Hash, KeyEqual, Allocator>), (km::serialization::container))

template<typename Key, typename Value, typename Hash, typename KeyEqual, typename Allocator, bool IsConst>
KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE((km::serialization::detail_std_unordered_map::_no_size_impl<Key, Value, Hash, KeyEqual, Allocator, IsConst>))
