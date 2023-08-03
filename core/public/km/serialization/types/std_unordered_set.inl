//!
//! @file   km/serialization/types/std_unordered_set.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::unordered_set.
//!

#pragma once

#include "std_unordered_set.h"

// C++
#include <optional>
#include <type_traits>

// km.common
#include <km/format_string.h>
#include <km/traits.h>

// km.type_id
#include <km/type_id.h>

#include "../archive.h"
#include "../context.h"
#include "../contexts/factory.h"
#include "../error_helpers.h"
#include "../interfaces/container.h"

namespace km::serialization
{

namespace detail_std_unordered_set
{

template<typename T, typename Hash, typename KeyEqual, typename Allocator>
class _save_impl final : public container
{
public:
	using type = std::unordered_set<T, Hash, KeyEqual, Allocator>;
	using const_iterator = typename type::const_iterator;

public:
	explicit _save_impl(type const& t_container, archive& t_archive, bool t_include_size = true) noexcept :
		container{ container_feature::include_size * t_include_size },
		m_source_archive{ t_archive },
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
		throw error_helpers::cannot_resize<type>(m_source_archive, t_new_size, m_container.size());
	}

	virtual void serialize_next_element(archive& t_archive) override
	{
		if (m_it == m_container.end())
		{
			throw error_helpers::too_many_elements<type>(m_source_archive, m_container.size());
		}

		t_archive(*(m_it++));
	}
	// ~container

private:
	archive& m_source_archive;
	type const& m_container;
	const_iterator m_it;
};

template<typename T, typename Hash, typename KeyEqual, typename Allocator>
class _restore_impl final : public container
{
public:
	using type = std::unordered_set<T, Hash, KeyEqual, Allocator>;
	using iterator = typename type::iterator;

public:
	explicit _restore_impl(type& t_container, std::size_t t_size, archive& t_archive, bool t_include_size = true) :
		container{ container_feature::include_size * t_include_size },
		m_source_archive{ t_archive },
		m_container{ t_container },
		m_size{},
		m_current_index{},
		m_can_resize{ t_include_size },
		m_it{},
		m_factory_context{},
		m_factory{}
	{
		set_size(t_size);
		if constexpr (!std::is_default_constructible_v<T>)
		{
			// We need a factory context in order to construct the new elements upon resize.
			m_factory_context.emplace(t_archive);
			if (!m_factory_context.has_value())
			{
				throw error_helpers::missing_container_element_factory_context<type, T>(m_source_archive);
			}

			// Ensure that we got a valid factory context. We won't check this again.
			m_factory = (*m_factory_context).get_context();
			if ((m_factory == nullptr) || !m_factory->is_valid())
			{
				throw error_helpers::invalid_container_element_factory_context<type, T>(m_source_archive);
			}
		}
	}

	//! @brief Set the size of the container.
	//! It also resets the internal state.
	//! @param t_new_size The new size.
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

	//! @brief Create a new element to be serialized and placed in the set.
	//! @return A new element.
	T create_element()
	{
		if constexpr (std::is_default_constructible_v<T>)
		{
			return T{};
		}
		else
		{
			return m_factory->create();
		}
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
			throw error_helpers::instance_cannot_be_resized<type>(m_source_archive, t_new_size, m_size);
		}

		set_size(t_new_size);
	}

	virtual void serialize_next_element(archive& t_archive) override
	{
		if (m_current_index >= m_size)
		{
			throw error_helpers::too_many_elements<type>(m_source_archive, m_size);
		}
		++m_current_index;

		// Restore the element.
		T new_element = create_element();
		t_archive(new_element);

		// Add it to the set.
		std::size_t const size_before_insert = m_container.size();
		if constexpr (std::is_move_constructible_v<T>)
		{
			m_it = m_container.insert(m_it, std::move(new_element));
		}
		else if constexpr (std::is_copy_constructible_v<T>)
		{
			m_it = m_container.insert(m_it, new_element);
		}
		else
		{
			static_assert(traits::static_error_v<T>, "Restoring std::unordered_set<T, ...> requires T to be move- or copy-constructible.");
		}
		std::size_t const size_after_insert = m_container.size();
		if (size_after_insert != (size_before_insert + 1))
		{
			// Insertion failed.
			throw error_helpers::duplicate_element<type>(m_source_archive);
		}
	}
	// ~container

private:
	archive& m_source_archive;
	type& m_container;
	std::size_t m_size;
	std::size_t m_current_index;
	bool m_can_resize;
	iterator m_it;
	std::optional<exclusive_context_access<factory<T> const>> m_factory_context;
	factory<T> const* m_factory;
};

template<typename T, typename Hash, typename KeyEqual, typename Allocator, bool IsConst>
class _no_size_impl final
{
	using _type = std::unordered_set<T, Hash, KeyEqual, Allocator>;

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

		t_archive(detail_std_unordered_set::_save_impl{ m_container, t_archive, false });
	}

	void restore(archive& t_archive)
	{
		if constexpr (IsConst)
		{
			// Prevent input serialization of const set.
			throw error_helpers::cannot_restore_const_object<type>(t_archive);
		}
		else
		{
			t_archive(detail_std_unordered_set::_restore_impl{ m_container, m_size, t_archive, false });
		}
	}

private:
	type& m_container;
	std::size_t m_size;
};

}

template<typename T, typename Hash, typename KeyEqual, typename Allocator>
void save(archive& t_archive, std::unordered_set<T, Hash, KeyEqual, Allocator> const& t_object)
{
	t_archive(detail_std_unordered_set::_save_impl{ t_object, t_archive });
}

template<typename T, typename Hash, typename KeyEqual, typename Allocator>
void restore(archive& t_archive, std::unordered_set<T, Hash, KeyEqual, Allocator>& t_object)
{
	t_archive(detail_std_unordered_set::_restore_impl{ t_object, t_object.size(), t_archive });
}

template<typename T, typename Hash, typename KeyEqual, typename Allocator>
auto without_size(std::unordered_set<T, Hash, KeyEqual, Allocator>& t_object, std::size_t t_size) noexcept
{
	return detail_std_unordered_set::_no_size_impl<T, Hash, KeyEqual, Allocator, false>{ t_object, t_size };
}

template<typename T, typename Hash, typename KeyEqual, typename Allocator>
auto without_size(std::unordered_set<T, Hash, KeyEqual, Allocator> const& t_object, std::size_t t_size) noexcept
{
	return detail_std_unordered_set::_no_size_impl<T, Hash, KeyEqual, Allocator, true>{ t_object, t_size };
}

template<typename T, typename Hash, typename KeyEqual, typename Allocator>
auto without_size(std::unordered_set<T, Hash, KeyEqual, Allocator>&& t_object, std::size_t t_size) noexcept
{
	return without_size(t_object, t_size);
}

}

template<typename T, typename Hash, typename KeyEqual, typename Allocator>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_std_unordered_set::_save_impl<T, Hash, KeyEqual, Allocator>), (km::serialization::container))

template<typename T, typename Hash, typename KeyEqual, typename Allocator>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_std_unordered_set::_restore_impl<T, Hash, KeyEqual, Allocator>), (km::serialization::container))

template<typename T, typename Hash, typename KeyEqual, typename Allocator, bool IsConst>
KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE((km::serialization::detail_std_unordered_set::_no_size_impl<T, Hash, KeyEqual, Allocator, IsConst>))
