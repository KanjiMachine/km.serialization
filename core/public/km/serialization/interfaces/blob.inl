//!
//! @file   km/serialization/interfaces/blob.inl
//! @author KanjiMachine
//! @brief  Opaque byte blocks serialization.
//!

#pragma once

#include "blob.h"

// C++
#include <type_traits>

#include "../error_helpers.h"
#include "../primitive_types.h"

namespace km::serialization
{

namespace detail_blob
{

template<typename Allocator, bool IsConst>
class _vector_impl : public blob
{
public:
	using type = std::conditional_t<IsConst, std::vector<std::byte, Allocator> const, std::vector<std::byte, Allocator>>;

public:
	_vector_impl(type& t_vector) noexcept :
		blob{ blob_feature::include_size },
		m_vector{ t_vector }
	{
	}

	// blob
	virtual std::size_t get_size() const noexcept override
	{
		return m_vector.size();
	}

	virtual void resize(std::size_t t_new_size) override
	{
		if constexpr (IsConst)
		{
			throw error_helpers::instance_cannot_be_resized<type>();
		}
		else
		{
			m_vector.resize(t_new_size);
		}
	}

	virtual std::byte* get_data() noexcept override
	{
		if constexpr (IsConst)
		{
			return nullptr;
		}
		else
		{
			return m_vector.data();
		}
	}

	virtual std::byte const* get_const_data() const noexcept override
	{
		return m_vector.data();
	}
	// ~blob

private:
	type& m_vector;
};

template<bool IsConst>
class _span_impl : public blob
{
public:
	using type = std::conditional_t<IsConst, span<std::byte const>, span<std::byte>>;

public:
	_span_impl(type t_span) noexcept :
		blob{ blob_feature::none },
		m_span{ t_span }
	{
	}

	// blob
	virtual std::size_t get_size() const noexcept override
	{
		return m_span.get_size();
	}

	virtual void resize(std::size_t t_new_size) override
	{
		throw error_helpers::cannot_resize<type>();
	}

	virtual std::byte* get_data() noexcept override
	{
		if constexpr (IsConst)
		{
			return nullptr;
		}
		else
		{
			return m_span.get_data();
		}
	}

	virtual std::byte const* get_const_data() const noexcept override
	{
		return m_span.get_data();
	}
	// ~blob

private:
	type m_span;
};

}

inline blob::blob(blob_features t_features) noexcept :
	block{ t_features }
{
}

template<typename Allocator>
auto as_blob(std::vector<std::byte, Allocator>& t_blob) noexcept
{
	return detail_blob::_vector_impl<Allocator, false>{ t_blob };
}

template<typename Allocator>
auto as_blob(std::vector<std::byte, Allocator>&& t_blob) noexcept
{
	return as_blob(t_blob);
}

template<typename Allocator>
auto as_const_blob(std::vector<std::byte, Allocator> const& t_blob) noexcept
{
	return detail_blob::_vector_impl<Allocator, true>{ t_blob };
}

inline auto as_fixed_size_blob(span<std::byte> t_blob) noexcept
{
	return detail_blob::_span_impl<false>{ t_blob };
}

inline auto as_fixed_size_const_blob(span<std::byte const> t_blob) noexcept
{
	return detail_blob::_span_impl<true>{ t_blob };
}

}

template<typename Allocator, bool IsConst>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_blob::_vector_impl<Allocator, IsConst>), (km::serialization::blob))

template<bool IsConst>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_blob::_span_impl<IsConst>), (km::serialization::blob))
