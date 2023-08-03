//!
//! @file   km/serialization/types/array.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for C-style arrays.
//!

#pragma once

#include "array.h"

// km.common
#include <km/traits.h>

#include "../archive.h"
#include "../error_helpers.h"
#include "../interfaces/bit_set.h"
#include "../interfaces/blob.h"
#include "../interfaces/container.h"

namespace km::serialization
{

namespace detail_array
{

//! @brief Serialization of C-style array as bit set (bool only).
template<typename T, std::size_t Size>
class _bit_set_impl final : public bit_set
{
	static_assert(traits::static_error_v<T>, "_bit_set_impl must be used only with bool (const).");
};

template<std::size_t Size>
class _bit_set_impl<bool, Size> final : public bit_set
{
public:
	explicit _bit_set_impl(bool* t_container, std::integral_constant<std::size_t, Size>, archive& t_archive, bool t_include_size = true) noexcept :
		bit_set{ bit_set_feature::include_size * t_include_size },
		m_source_archive{ t_archive },
		m_data_get{ t_container },
		m_data_set{ t_container },
		m_end{ t_container + Size }
	{
	}

	// bit_set
	virtual std::size_t get_size() const noexcept override
	{
		return Size;
	}

	virtual void resize(std::size_t t_new_size) override
	{
		throw error_helpers::cannot_resize<bool[Size]>(m_source_archive, t_new_size, Size);
	}

	virtual bool get_next_bit() override
	{
		if (m_data_get == m_end)
		{
			throw error_helpers::too_many_elements<bool[Size]>(m_source_archive, Size);
		}

		return *(m_data_get++);
	}

	virtual void set_next_bit(bool t_value) override
	{
		if (m_data_set == m_end)
		{
			throw error_helpers::too_many_elements<bool[Size]>(m_source_archive, Size);
		}

		*(m_data_set++) = t_value;
	}
	// ~bit_set

private:
	archive& m_source_archive;
	bool const* m_data_get;
	bool* m_data_set;
	bool const* m_end;
};

template<std::size_t Size>
class _bit_set_impl<bool const, Size> final : public bit_set
{
public:
	explicit _bit_set_impl(bool const* t_container, std::integral_constant<std::size_t, Size>, archive& t_archive, bool t_include_size = true) noexcept :
		bit_set{ bit_set_feature::include_size * t_include_size },
		m_source_archive{ t_archive },
		m_data{ t_container },
		m_end{ t_container + Size }
	{
	}

	// bit_set
	virtual std::size_t get_size() const noexcept override
	{
		return Size;
	}

	virtual void resize(std::size_t t_new_size) override
	{
		throw error_helpers::cannot_resize<bool const[Size]>(m_source_archive, t_new_size, Size);
	}

	virtual bool get_next_bit() override
	{
		if (m_data == m_end)
		{
			throw error_helpers::too_many_elements<bool const[Size]>(m_source_archive, Size);
		}

		return *(m_data++);
	}

	virtual void set_next_bit(bool t_value) override
	{
		// This throws always at the first element.
		throw error_helpers::cannot_restore_const_object<bool>(m_source_archive);
	}
	// ~bit_set

private:
	archive& m_source_archive;
	bool const* m_data;
	bool const* m_end;
};

template<typename T, std::size_t Size>
class _no_size_bit_set_impl final
{
	static_assert(std::is_same_v<std::remove_const_t<T>, bool>, "_no_size_bit_set_impl must be used only with bool.");

public:
	explicit _no_size_bit_set_impl(T (&t_container)[Size]) noexcept :
		m_data{ t_container }
	{
	}

	void serialize(archive& t_archive)
	{
		if constexpr (std::is_const_v<T>)
		{
			// Prevent input serialization of const array.
			if (t_archive.is_input())
			{
				throw error_helpers::cannot_restore_const_object<T[Size]>(t_archive);
			}
		}

		t_archive(_bit_set_impl{ const_cast<std::remove_const_t<T>*>(m_data), std::integral_constant<std::size_t, Size>{}, t_archive, false });
	}

private:
	T* m_data;
};

//! @brief Serialization of C-style array as blob (std::byte only).
template<typename T, std::size_t Size>
class _blob_impl final : public blob
{
	static_assert(std::is_same_v<std::remove_const_t<T>, bool>, "_blob_impl must be used only with std::byte.");

public:
	explicit _blob_impl(T* t_container, std::integral_constant<std::size_t, Size>, archive& t_archive, bool t_include_size = true) noexcept :
		m_source_archive{ t_archive },
		blob{ blob_feature::include_size * t_include_size },
		m_data{ t_container }
	{
	}

	// blob
	virtual std::size_t get_size() const noexcept override
	{
		return Size;
	}

	virtual void resize(std::size_t t_new_size) override
	{
		throw error_helpers::cannot_resize<T[Size]>(m_source_archive, t_new_size, Size);
	}

	virtual std::byte* get_data() const noexcept override
	{
		if constexpr (std::is_const_v<T>)
		{
			throw error_helpers::cannot_restore_const_object<T[Size]>(m_source_archive);
		}
		else
		{
			return m_data;
		}
	}

	virtual std::byte const* get_const_data() const noexcept override
	{
		return m_data;
	}
	// ~blob

private:
	archive& m_source_archive;
	T* m_data;
};

template<typename T, std::size_t Size>
class _no_size_blob_impl final
{
public:
	explicit _no_size_blob_impl(T(&t_container)[Size]) noexcept :
		m_data{ t_container }
	{
	}

	void serialize(archive& t_archive)
	{
		if constexpr (std::is_const_v<T>)
		{
			// Prevent input serialization of const array.
			if (t_archive.is_input())
			{
				throw error_helpers::cannot_restore_const_object<T[Size]>(t_archive);
			}
		}

		t_archive(_blob_impl{ const_cast<std::remove_const_t<T>*>(m_data), std::integral_constant<std::size_t, Size>{}, t_archive, false });
	}

private:
	T* m_data;
};

//! @brief Serialization of C-style array as generic container.
template<typename T, std::size_t Size>
class _container_impl final : public container
{
public:
	explicit _container_impl(T* t_container, std::integral_constant<std::size_t, Size>, archive& t_archive, bool t_include_size = true) noexcept :
		container{ container_feature::include_size * t_include_size },
		m_source_archive{ t_archive },
		m_data{ t_container },
		m_end{ t_container + Size }
	{
	}

	// container
	virtual std::size_t get_size() const noexcept override
	{
		return Size;
	}

	virtual void resize(std::size_t t_new_size) override
	{
		throw error_helpers::cannot_resize<T[Size]>(m_source_archive, t_new_size, Size);
	}

	virtual void serialize_next_element(archive& t_archive) override
	{
		if (m_data == m_end)
		{
			throw error_helpers::too_many_elements<T[Size]>(m_source_archive, Size);
		}

		t_archive(*(m_data++));
	}
	// ~container

private:
	archive& m_source_archive;
	T* m_data;
	T* m_end;
};

template<typename T, std::size_t Size>
class _no_size_container_impl final
{
public:
	explicit _no_size_container_impl(T(&t_container)[Size]) noexcept :
		m_data{ t_container }
	{
	}

	void serialize(archive& t_archive)
	{
		if constexpr (std::is_const_v<T>)
		{
			// Prevent input serialization of const array.
			if (t_archive.is_input())
			{
				throw error_helpers::cannot_restore_const_object<T[Size]>(t_archive);
			}
		}

		t_archive(_container_impl{ const_cast<std::remove_const_t<T>*>(m_data), std::integral_constant<std::size_t, Size>{}, t_archive, false });
	}

private:
	T* m_data;
};

}

template<typename T, std::size_t Size>
void serialize(archive& t_archive, T (&t_object)[Size])
{
	if constexpr (std::is_same_v<T, bool>)
	{
		t_archive(detail_array::_bit_set_impl{ t_object, std::integral_constant<std::size_t, Size>{}, t_archive });
	}
	else if constexpr (std::is_same_v<T, std::byte>)
	{
		t_archive(detail_array::_blob_impl{ t_object, std::integral_constant<std::size_t, Size>{}, t_archive });
	}
	else
	{
		t_archive(detail_array::_container_impl{ t_object, std::integral_constant<std::size_t, Size>{}, t_archive });
	}
}

template<typename T, std::size_t Size>
auto without_size(T (&t_object)[Size]) noexcept
{
	if constexpr (std::is_same_v<T, bool>)
	{
		return detail_array::_no_size_bit_set_impl{ t_object };
	}
	else if constexpr (std::is_same_v<T, std::byte>)
	{
		return detail_array::_no_size_blob_impl{ t_object };
	}
	else
	{
		return detail_array::_no_size_container_impl{ t_object };
	}
}

}

template<typename T, std::size_t Size>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_array::_bit_set_impl<T, Size>), (km::serialization::bit_set))

template<typename T, std::size_t Size>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_array::_blob_impl<T, Size>), (km::serialization::blob))

template<typename T, std::size_t Size>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_array::_container_impl<T, Size>), (km::serialization::container))

template<typename T, std::size_t Size>
KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE((km::serialization::detail_array::_no_size_bit_set_impl<T, Size>))

template<typename T, std::size_t Size>
KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE((km::serialization::detail_array::_no_size_blob_impl<T, Size>))

template<typename T, std::size_t Size>
KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE((km::serialization::detail_array::_no_size_container_impl<T, Size>))
